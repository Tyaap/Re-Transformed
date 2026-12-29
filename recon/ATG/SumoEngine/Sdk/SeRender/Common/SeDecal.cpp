#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeMaterial.h"
#include "SeTexture.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlCore/Common/SlMutex.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlSceneManager/Common/SlSceneDecalModel.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeWindow.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneDecal.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeDecalGeometry.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SeDecal.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeTextureManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeEntity.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SeDecalShaders.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <new>
#include <math.h>
#include <string.h>

class SeMenu;

// The streams of a decal: positions (a float3), colour, texture coordinates and normal per vertex.

namespace
{
	struct SeDecalVertex
	{
		float x, y, z;
		unsigned int colour;
		SeDecalUv uv;
		float nx, ny, nz;
	};

	struct SeDecalCubeVertex
	{
		float x, y, z;
	};
}

unsigned int g_UpdateAllDecalsHash = FnvHashString("UpdateAllDecals");  // 0x00BC4088
unsigned int g_ToggleDebugGeomHash = FnvHashString("ToggleDebugGeom");  // 0x00BC408C
unsigned int g_GenerateDecalGeomHash = FnvHashString("GenerateDecalGeom");  // 0x00BC4090
unsigned int g_DeleteDecalGeomHash = FnvHashString("DeleteDecalGeom");  // 0x00BC4094
unsigned int g_RebuildMaterialHash = FnvHashString("RebuildMaterial");  // 0x00BC4098
// the dynamic decal material's hash
unsigned int g_SedecalmaterialDynamicMaterialHash = SlStringIdHash<33>::Calc("sedecalmaterial_dynamic.material", kFnvOffsetBasis);  // 0x00BC409C
SlMutex SeInstanceDecalNode::ms_ClassMutex;  // 0x00BC40A0  guards the instances' decal geometry

unsigned int g_SlSceneDecalModel_ClassId;  // 0x00BC4080 (ClassId's static)
unsigned int g_SlSceneDecalModel_ClassIdGuard;  // 0x00BC4084
unsigned int g_SlSceneDecal_ClassId;  // 0x00BC4078 (ClassId's static)
unsigned int g_SlSceneDecal_ClassIdGuard;  // 0x00BC407C

int SeDefinitionDecalNode::OnPostLoadResolve()
{
	return SeGraphNode::OnPostLoadResolve();
}

void SeInstanceDecalNode::OnUpdatedWorldMatrix()
{
	m_projectionDirty = 1;           // the decal's projection is rebuilt
}

// A decal entity sorts in its layer after the opaque ones (0xE0 up), with no depth.
void SlSceneDecal::GatherRenderables(SlRenderContext&, unsigned int, unsigned int, SlSceneSortList* list)
{
	SlSceneSortEntry* const entry = list->Add();
	if (entry == 0)
	{
		return;
	}
	entry->m_sortKey = static_cast<unsigned __int64>(m_sortLayer + 224) << 32;
	entry->m_pEntity = this;
	entry->m_data = 0;
}

int SeInstanceDecalNode::OnCommitCurrentStateToInitialState()
{
	const unsigned int flags = m_nodeFlags;
	m_editFlags = flags & ~SeNodeBaseFlag_EnableRenderDebug;
	if ((flags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const SeDefinitionDecalNode* const definition = static_cast<const SeDefinitionDecalNode*>(m_pDefinition.Get());
		if (definition != 0)
		{
			m_normalCull = definition->m_normalCull;
		}
	}
	return 1;
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeInstanceDecalNode::OnCreatedObjectFromFile()
{
	return 1;
}

// A decal model sorts after the opaque models: in the depth pass (2) by its sort layer and model,
// otherwise at a fixed depth (a little nearer in pass 0) behind everything of a lower layer.
void SlSceneDecalModel::GatherRenderables(SlRenderContext&, unsigned int, unsigned int pass, SlSceneSortList* list)
{
	SlSceneSortEntry* const entry = list->Add();
	if (entry == 0)
	{
		return;
	}
	unsigned __int64 key;
	if (pass == 2)
	{
		key = (static_cast<__int64>(m_sortLayer + 224) << 32) | static_cast<unsigned int>(reinterpret_cast<size_t>(m_model.Get()));
	}
	else
	{
		union
		{
			float depth;
			unsigned int bits;
		} low;
		low.depth = static_cast<float>(pass == 0 ? 1000010.0 : 999990.0);
		key = (static_cast<__int64>(34 - m_sortLayer) << 32) | low.bits;
	}
	entry->m_sortKey = key;
	entry->m_pEntity = this;
	entry->m_data = 0xFFFFFFFF;
}

// A new decal geometry (under the geometry lock): the triangle count follows it; the geometry it
// replaces is handed back.
SlResPtr<SeDecalGeometry> SeInstanceDecalNode::SetDecalGeometryPtr(SlResPtr<SeDecalGeometry> geometry)
{
	SlMutexLock lock(ms_ClassMutex);
	SlResPtr<SeDecalGeometry> previous(m_geometry);
	m_geometry = geometry;
	if (m_geometry.Get() != 0)
	{
		m_numTriangles = m_geometry->m_indexCount / 3;
	}
	return previous;
}

// On the render thread: the decal leaves the scene and lets go of its material.
void SeInstanceDecalNode::AddToSceneTask(SlRenderContext&, void*)
{
	SlSimdMath::SlVec(_mm_set_ps(0.5f, 0.0f, 0.0f, 0.0f)).Store(m_pSceneEntity->m_boundingSphere);
	m_pSceneEntity->UpdateCullSphere();
	{
		const SlSceneRef<SlSceneEntity> entity(m_pSceneEntity.Get());
		SeWindowManager::ms_pSceneManager->AddEntity(entity);
	}
	SetGraphFlags(SeInstanceNode::kGraphFlag_InScene);
}

// A plain decal is drawn once. A projected one gets the view-projection, its inverse and the half
// pixel offset as constants, then the material's pass and two stencil passes over its cube.
void SlSceneDecal::Process(SlRenderContext& context, unsigned int pass, unsigned int, unsigned int)
{
	if (m_primitive.Get() == 0 || m_material.Get() == 0)
	{
		return;
	}
	if (m_plain == 1)
	{
		SlModelLibrary::SetWorldMatrix(context, m_matrix);
		m_material->Set(context, pass, 0);
		m_primitive->Draw(context);
	}
	else
	{
		SlModelLibrary::SetWorldMatrix(context, m_matrix);
		const SlViewport* const viewport = SlRenderer::GetCurrentViewport(context);
		const float offsetU = 0.5f / viewport->m_width + 0.5f;
		const float offsetV = 0.5f / viewport->m_height + 0.5f;
		const SlSimdMath::SlVector4 screenOffset = SlSimdMath::SlVec(0.5f, -0.5f, offsetU, offsetV);
		SlSimdMath::SlMatrix4 inverse;
		SlSimdMath::Inverse(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(inverse);

		float* const constants = m_material->LockConstants(context, 0);
		SlMatrix4_StoreTransposed(constants, context.m_worldViewProjection);
		SlMatrix4_StoreTransposed(constants + 16, inverse);
		constants[32] = screenOffset.X();
		constants[33] = screenOffset.Y();
		constants[34] = screenOffset.Z();
		constants[35] = screenOffset.W();
		m_material->UnlockConstants(0);
		m_material->Set(context, pass, 0);
		m_primitive->Draw(context);

		SlRenderState state;
		state.m_values2[3] &= ~7u;
		state.m_bits.m_cullCounterClockwise = 0;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_bits.m_stencilDepthFail = SlStencilOp_Decr;
		state.m_masks[0] = SlRenderStateMask0_CullCounterClockwise;
		state.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
		SlRenderStateManager::PushState(context, state, 1);
		m_primitive->Draw(context);

		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[3] |= SlRenderStateMask3_StencilDepthFail;
		state.m_values2[3] &= ~7u;
		state.m_bits2.m_depthEnable = 0;
		state.m_bits.m_colourWriteMask = 0xF;
		state.m_bits2.m_colourWriteMask = 0;
		state.m_bits2.m_stencilFunc = 0;
		state.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
		state.m_bits.m_stencilPass = SlStencilOp_Zero;
		state.m_bits2.m_stencilPass = 0;
		state.m_masks[1] |= SlRenderStateMask1_ColourWriteMask;
		state.m_masks[2] |= SlRenderStateMask2_StencilFunc;
		state.m_masks[3] |= SlRenderStateMask3_StencilPass;
		state.m_values[0] = (state.m_values[0] | SlRenderStateMask0_CullCounterClockwise) & ~SlRenderStateMask0_DepthEnable;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable | SlRenderStateMask0_CullCounterClockwise;
		state.m_bits.m_stencilFunc = SlCompareFunc_NotEqual;
		SlRenderStateManager::PushState(context, state, 1);
		m_primitive->Draw(context);
		SlRenderStateManager::PopState(context, 0);
		SlRenderStateManager::PopState(context, 0);
	}
	m_material->Unset(context);
}

SeDefinitionDecalNode::SeDefinitionDecalNode()
	: m_uvSets(1), m_mode(1)
{
}

SE_RTTI* SeDefinitionDecalNode::GetSE_RTTI() const  // 0x005398F0
{
	return &SeDefinitionDecalNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionDecalNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionDecalNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionDecalNode::GetManager() const  // 0x00539900
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionDecalNode::GetManagerListVisible()  // 0x00539920
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionDecalNode::GetMetaFileSerialise() const  // 0x00539930
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionDecalNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00539940
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Deleting a decal definition drops its material node: on the render thread (ReleaseNodeTask) while its
// mode is 0, straight away otherwise; then the transform definition finishes.
void SeDefinitionDecalNode::ReleaseNodeTask(SlRenderContext&, void*)
{
	m_materialNode = 0;
}

void SeInstanceDecalNode::OnDelete()
{
	SeInstanceNode::OnDelete();
	m_pSceneEntity = SlSceneRef<SlSceneDecal>();
}

SeInstanceEntityDecalsNode::SeInstanceEntityDecalsNode()
{
	m_entityFlags.m_shadowCast = 0;
}

SE_RTTI* SeInstanceEntityDecalsNode::GetSE_RTTI() const  // 0x00539A20
{
	return &SeInstanceEntityDecalsNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceEntityDecalsNode::GetSE_RTTIPtr() const
{
	return &SeInstanceEntityDecalsNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceEntityDecalsNode::GetManager() const  // 0x00539A30
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceEntityDecalsNode::GetManagerListVisible()  // 0x00539A50
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceEntityDecalsNode::GetMetaFileSerialise() const  // 0x00539A60
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceEntityDecalsNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00539A70
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2; the class's own override)
void SeInstanceEntityDecalsNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeInstanceEntityDecalsNode::OnCreatedObjectFromFile()
{
	return 1;
}

// Only the members and the bases to let go of.
SeDefinitionDecalNode::~SeDefinitionDecalNode()
{
}

int SeDefinitionDecalNode::OnScheduledForDeletion()
{
	if (m_mode == 0)
	{
		SlRenderer::AddRenderTask(this, &SeDefinitionDecalNode::ReleaseNodeTask, 0, 0);
	}
	else
	{
		m_materialNode = 0;
	}
	return SeDefinitionTransformNode::OnScheduledForDeletion();
}

SeInstanceDecalNode::SeInstanceDecalNode()
{
	m_sortValue = 0;
	m_uvIndex = 0;
	m_numTriangles = 0;
	m_projectionDirty = 0;
	m_bindToParent = 0;
	m_hasCollision = 0;
}

SE_RTTI* SeInstanceDecalNode::GetSE_RTTI() const  // 0x00539EB0
{
	return &SeInstanceDecalNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceDecalNode::GetSE_RTTIPtr() const
{
	return &SeInstanceDecalNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceDecalNode::GetManager() const  // 0x00539EC0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceDecalNode::GetManagerListVisible()  // 0x00539EE0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceDecalNode::GetMetaFileSerialise() const  // 0x00539EF0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceDecalNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00539F00
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SlSceneRef<SlSceneObject> SeInstanceDecalNode::GetSlSceneObject()
{
	return m_pSceneEntity;
}

// Only the members and the bases to let go of.
SeInstanceDecalNode::~SeInstanceDecalNode()
{
}

// A decal with a scene entity joins the scene on the render thread when it enters the graph (once).
void SeInstanceDecalNode::OnAddedToGraph()
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InGraph) == 0 && m_pSceneEntity.Get() != 0)
	{
		SetGraphFlags(SeInstanceNode::kGraphFlag_InGraph);
		SlRenderer::AddRenderTask(this, &SeInstanceDecalNode::AddToSceneTask, 0, 0);
	}
}

int SlSceneDecal::Id() const
{
	return static_cast<int>(ClassId());
}

// its own class, then the scene entity's
int SlSceneDecal::Is(unsigned int id)
{
	return id == ClassId() || SlSceneEntity::Is(id) != 0;
}

void SlSceneDecal::SetPrimitive(SlResPtr<SlPrimitive> primitive)
{
	m_primitive = primitive;
}

void SlSceneDecal::SetMaterial(SlResPtr<SlMaterial2> material)
{
	m_material = material;
}

int SlSceneDecalModel::Id() const
{
	return static_cast<int>(ClassId());
}

// its own class, then the scene model's
int SlSceneDecalModel::Is(unsigned int id)
{
	return id == ClassId() || SlSceneModel::Is(id) != 0;
}

void SeDecalGeometry::CreatePrimData(SeDecalPrimData& data, const SeInstanceDecalNode*, SlRenderContext& context)
{
	data.m_declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = data.m_declaration->SetNumElements(context, 4);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 16, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	elements[3].Set(0, 24, SlVertexElementType_Float, 3, SlVertexElementUsage_Normal);
	data.m_declaration->Create(context);

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = m_vertexCount;
	vertexParams.stride = data.m_declaration->GetStreamStride(0);
	vertexParams.dynamic = 0;
	data.m_vertices = SlVertexStream_Create();
	data.m_vertices->Create(context, &vertexParams);
	SlVertexStreamLockResult vertexLock;
	vertexLock.stride = data.m_vertices->m_stride;
	data.m_vertices->m_platform.Lock(context, 0, 0, &vertexLock);
	::SeDecalVertex* const vertices = static_cast<::SeDecalVertex*>(vertexLock.data);
	for (unsigned int i = 0; i < m_vertexCount; ++i)
	{
		::SeDecalVertex& vertex = vertices[i];
		vertex.x = m_pPositions[i].X();
		vertex.y = m_pPositions[i].Y();
		vertex.z = m_pPositions[i].Z();
		vertex.colour = m_pColours[i];
		vertex.uv = m_pUvs[i];
		vertex.nx = m_pNormals[i].X();
		vertex.ny = m_pNormals[i].Y();
		vertex.nz = m_pNormals[i].Z();
	}
	data.m_vertices->m_platform.Unlock(context);

	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = m_indexCount;
	indexParams.dynamic = 0;
	data.m_indices = SlIndexStream_Create();
	data.m_indices->Create(context, &indexParams);
	SlIndexStreamLockResult indexLock;
	indexLock.indexSize = data.m_indices->m_indexSize;
	data.m_indices->m_platform.Lock(context, 0, m_indexCount * 2, &indexLock);
	memcpy(indexLock.data, m_pIndices, m_indexCount * 2);
	data.m_indices->m_platform.Unlock(context);
}

SeDecalManager::SeDecalManager()
{
}

SE_RTTI* SeDecalManager::GetSE_RTTI() const  // 0x0053AA30
{
	return &SeDecalManager::m_SE_RTTI;
}

SE_RTTI* SeDecalManager::GetSE_RTTIPtr() const
{
	return &SeDecalManager::m_SE_RTTI;
}

SeManagerBase* SeDecalManager::GetManager() const  // 0x0053AA40
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDecalManager::GetManagerListVisible()  // 0x0053AA60
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDecalManager::GetMetaFileSerialise() const  // 0x0053AA70
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDecalManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0053AA80
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62; the class's own override)
void SeDecalManager::OnDeleteObjects()
{
}

void SeDecalManager::RenderTaskOnCreateObjects(SlRenderContext& context, void*)
{
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeDecalMaterial_Data, g_SeDecalMaterial_Size,
		g_SeDecalMaterial_Data2, g_SeDecalMaterial_Size2);
	m_mesh.m_declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_mesh.m_declaration->SetNumElements(context, 1);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	m_mesh.m_declaration->Create(context);

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 8;
	vertexParams.stride = m_mesh.m_declaration->GetStreamStride(0);
	vertexParams.dynamic = 0;
	m_mesh.m_vertices = SlVertexStream_Create();
	m_mesh.m_vertices->Create(context, &vertexParams);
	SlVertexStreamLockResult vertexLock;
	vertexLock.stride = m_mesh.m_vertices->m_stride;
	m_mesh.m_vertices->m_platform.Lock(context, 0, 0, &vertexLock);
	::SeDecalCubeVertex* const vertices = static_cast<::SeDecalCubeVertex*>(vertexLock.data);
	for (int i = 0; i < 8; ++i)
	{
		vertices[i].x = static_cast<float>(i & 1) - 0.5f;
		vertices[i].y = static_cast<float>((i >> 1) & 1) - 0.5f;
		vertices[i].z = static_cast<float>((i >> 2) & 1) - 0.5f;
	}
	m_mesh.m_vertices->m_platform.Unlock(context);

	static const int kNumIndices = 36;
	const unsigned short indices[kNumIndices] =
	{
		0, 2, 1, 1, 2, 3,
		0, 1, 4, 1, 5, 4,
		0, 4, 2, 2, 4, 6,
		1, 3, 5, 3, 7, 5,
		2, 6, 3, 3, 6, 7,
		4, 5, 6, 5, 7, 6,
	};
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = kNumIndices;
	indexParams.dynamic = 0;
	m_mesh.m_indices = SlIndexStream_Create();
	m_mesh.m_indices->Create(context, &indexParams);
	SlIndexStreamLockResult indexLock;
	indexLock.indexSize = m_mesh.m_indices->m_indexSize;
	m_mesh.m_indices->m_platform.Lock(context, 0, kNumIndices * 2, &indexLock);
	memcpy(indexLock.data, indices, sizeof(indices));
	m_mesh.m_indices->m_platform.Unlock(context);
}

SePtr<SeInstanceNode> SeDefinitionDecalNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceDecalNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceDecalNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceDecalNode>(this, GetName(), m_uid);
	}
	SeInstanceDecalNode* const decal = instance.Get();
	InstanceDataAndHeirarchy(decal, parent, flags);
	InstanceData(decal);
	return SePtr<SeInstanceNode>(decal);
}

// On the render thread: mode 1 builds the instance's own geometry (once, then it is let go of),
// mode 0 draws the manager's cube.
void SeInstanceDecalNode::CreatePrimitiveTask(SlRenderContext& context, void*)
{
	const SeDefinitionDecalNode* const definition =
		GetDefinitionPtr<const SeDefinitionDecalNode*>();
	m_primitive = SlResPtr<SlPrimitive>();
	if (definition->m_mode == 1)
	{
		const SlResPtr<SeDecalGeometry> geometry = SetDecalGeometryPtr(SlResPtr<SeDecalGeometry>());
		if (geometry.Get() != 0)
		{
			SeDecalPrimData mesh;
			geometry->CreatePrimData(mesh, this, context);
			SlPrimitiveCreationParams params;
			params.m_type = SlPrimitiveType_TriangleList;
			params.m_material = SlResPtr<SlMaterial2>();
			params.m_vertexCount = mesh.m_vertices->m_vertexCount;
			params.m_indexCount = mesh.m_indices->m_indexCount;
			params.m_declaration = mesh.m_declaration;
			params.m_indices = mesh.m_indices;
			params.m_streams[0] = mesh.m_vertices;
			m_primitive = SlPrimitive_Create();
			m_primitive->Create(context, &params);
			m_pSceneEntity->m_boundingSphere = geometry->m_boundingSphere;
			m_pSceneEntity->UpdateCullSphere();
		}
	}
	else if (definition->m_mode == 0)
	{
		SeDecalManager* const manager = SeDecalManager::ms_pSE_RTTI_SINGLETON;
		SlPrimitiveCreationParams params;
		params.m_type = SlPrimitiveType_TriangleList;
		params.m_material = SlResPtr<SlMaterial2>();
		params.m_vertexCount = manager->m_mesh.m_vertices->m_vertexCount;
		params.m_indexCount = manager->m_mesh.m_indices->m_indexCount;
		params.m_declaration = manager->m_mesh.m_declaration;
		params.m_indices = manager->m_mesh.m_indices;
		params.m_streams[0] = manager->m_mesh.m_vertices;
		m_primitive = SlPrimitive_Create();
		m_primitive->Create(context, &params);
	}
	m_pSceneEntity->SetPrimitive(m_primitive);
}

// On the render thread: the node and its scene decal let go of the primitive.
void SeInstanceDecalNode::ClearPrimitiveTask(SlRenderContext&, void*)
{
	m_primitive = SlResPtr<SlPrimitive>();
	m_pSceneEntity->SetPrimitive(SlResPtr<SlPrimitive>());
}

void SeInstanceDecalNode::RemoveFromSceneTask(SlRenderContext&, void*)
{
	if (m_pSceneEntity.Get() != 0)
	{
		{
			const SlSceneRef<SlSceneEntity> entity(m_pSceneEntity.Get());
			SeWindowManager::ms_pSceneManager->RemoveEntity(entity);
		}
		m_pSceneEntity->SetMaterial(SlResPtr<SlMaterial2>());
	}
	ClearGraphFlags(SeInstanceNode::kGraphFlag_InScene);
}

// a new decal entity (from the scene allocator), referenced
SlSceneRef<SlSceneDecal> SlSceneDecal::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneDecal), 16);
	return SlSceneRef<SlSceneDecal>(new (memory) SlSceneDecal);
}

int SeDecalManager::OnCreateObjects()
{
	SlRenderer::AddRenderTask(this, &SeDecalManager::RenderTaskOnCreateObjects, 0, 0);
	return 1;
}

// Going away: the primitive is cleared on the render thread and the geometry let go.
int SeInstanceDecalNode::OnScheduledForDeletion()
{
	if (m_primitive.Get() != 0)
	{
		SlRenderer::AddRenderTask(this, &SeInstanceDecalNode::ClearPrimitiveTask, 0, 0);
	}
	m_geometry = SlResPtr<SeDecalGeometry>();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// A new definition: the scene entity is made on first use and takes on the definition's mode.
void SeInstanceDecalNode::SetDefinitionPtr(SeDefinitionNode* definition)
{
	SeInstanceNode::SetDefinitionPtr(definition);
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const SeDefinitionDecalNode* const decal = static_cast<const SeDefinitionDecalNode*>(m_pDefinition.Get());
	if (decal == 0)
	{
		return;
	}
	if (m_pSceneEntity.Get() == 0)
	{
		m_pSceneEntity = SlSceneDecal::Create();
		m_pSceneEntity->SetLayerMask(SlSceneLayer_Views | SlSceneLayer_Camera);
		m_pSceneEntity->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
		m_pSceneEntity->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	}
	m_pSceneEntity->m_plain = decal->m_mode;
	if (decal->m_mode == 0)
	{
		SlRenderer::AddRenderTask(this, &SeInstanceDecalNode::CreatePrimitiveTask, 0, 0);
	}
}

void SeInstanceDecalNode::OnRemovedFromGraph()
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InGraph) != 0)
	{
		SlRenderer::AddRenderTask(this, &SeInstanceDecalNode::RemoveFromSceneTask, 0, 0);
		ClearGraphFlags(1);
	}
	SeGraphNode::OnRemovedFromGraph();
}

// a new decal model (from the scene allocator), referenced
SlSceneRef<SlSceneDecalModel> SlSceneDecalModel::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneDecalModel), 16);
	return SlSceneRef<SlSceneDecalModel>(new (memory) SlSceneDecalModel);
}

// the decal model made as the entity's scene object, drawn on the decal layers in every window
// with no sort bias, and no shadow cast
int SeInstanceEntityDecalsNode::OnCreateObjects()
{
	m_pSceneEntity = SlSceneDecalModel::Create();
	m_pSceneEntity->SetLayerMask(SlSceneLayer_Views | SlSceneLayer_Camera);
	m_pSceneEntity->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_pSceneEntity->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	SlSceneEntity* const scene = m_pSceneEntity.Get();
	scene->SetRenderMask(0);
	m_entityFlags.m_shadowCast = 0;
	return 1;
}

// The projected decal's material: blended over the scene, depth tested but not written, the debug
// texture and the default depth target as its textures, clamped.
void SeDefinitionDecalNode::OnCreateRenderThreadObjects(SlRenderContext& context, void*)
{
	const SlResPtr<SlMaterial2> material = SlMaterial2_Allocate();
	material->Instance(context, g_SedecalmaterialDynamicMaterialHash);
	m_materialNode->SetMaterial(material);
	SeManagerBase* const manager = SeTextureManager::ms_pSE_RTTI_SINGLETON;
	const SePtr<SeDefinitionTextureNode> debugTexture =
		manager->FindDefinition(FnvHashString("SeDebugTexture"));
	{
		const SlResPtr<SlTexture> texture = debugTexture->GetTexture();
		material->SetTexture(context, 0, &texture);
	}
	material->SetTexture(context, 1, &g_SlDefaultDepthTarget);

	SlRenderState state;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_One;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_colourWriteMask = 0;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_destBlend = SlBlendFactor_Zero;
	state.m_bits2.m_destBlend = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Keep;
	state.m_bits2.m_stencilPass = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Incr;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Keep;
	state.m_bits2.m_stencilFail = 0;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	if (material->m_stateCount != 0)
	{
		material->m_pStates[0].Set(state);
	}

	SlSamplerState sampler;
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetMaxAnisotropy(0);
	material->SetSamplerState(context, 0, sampler);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_None);
	sampler.SetMaxAnisotropy(0);
	material->SetSamplerState(context, 1, sampler);
}

// Mode 0 owns a material node, set up on the render thread; mode 1 (geometry) has none.
int SeDefinitionDecalNode::OnCreateObjects()
{
	if (m_mode == 0)
	{
		m_materialNode = SeCreateNode<SeDefinitionMaterialNode>();
		m_materialNode->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
		SlRenderer::AddRenderTask(this, &SeDefinitionDecalNode::OnCreateRenderThreadObjects, 0, 0);
		return 1;
	}
	if (m_mode == 1)
	{
		m_materialNode = 0;
		m_materialName = "";
	}
	return 1;
}
