#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/DriftZone.h"
#include "SeSceneGraph/Common/SeTransform.h"

#include "SePhysics/Common/SePhysicsManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Libraries/Race/Source/World.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlCore/Common/SlDebug.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

namespace
{
	const unsigned int kZoneFlag_InScene = 2;
	const unsigned int kBatchPairs = 100;

	struct DriftZoneVertex
	{
		float x;
		float y;
		float z;
		unsigned int colour;
		float u;
		float v;
	};
}

unsigned char g_DriftZone_AlphaTest = 1;                              // 0x00B62E6A

SeDefinitionNodeDriftZone::SeDefinitionNodeDriftZone()
{
}

SE_RTTI* SeDefinitionNodeDriftZone::GetSE_RTTI() const
{
	return &SeDefinitionNodeDriftZone::m_SE_RTTI;
}

SE_RTTI* SeDefinitionNodeDriftZone::GetSE_RTTIPtr() const
{
	return &SeDefinitionNodeDriftZone::m_SE_RTTI;
}

int SeInstanceNodeDriftZone::OnCreatedObjectFromFile()
{
	return 1;
}

void SeInstanceNodeDriftZone::Render()
{
}

// 0x0069E110 folded on PC with ASNDefinitionScreenFadeNode::OnDelete
void SeDefinitionNodeDriftZone::OnDelete()
{
	this->::SeDefinitionNode::OnDelete();
}

// Shared by the nodes whose OnCreate only defers to the base: the base's "return 1" body.
int SeInstanceNodeDriftZone::OnCreate()
{
	return SeInstanceTransformNode::OnCreate();
}

int SeDefinitionNodeDriftZone::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionNodeDriftZone::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionNodeDriftZone::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeDefinitionNodeDriftZone::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}

void SeInstanceNodeDriftZone::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	m_SE_RTTI.m_managerListVisible = 0;
}

// render-thread task queued by OnPostUpdate: the buffer number arrives as the data pointer
void SeInstanceNodeDriftZone::SetRenderBuffer(SlRenderContext&, void* data)
{
	m_renderBuffer1 = reinterpret_cast<unsigned int>(data);
}

void SeInstanceNodeDriftZone::Start(float)
{
	if (m_started == 0)
	{
		m_started = 1;
	}
}

void SeInstanceNodeDriftZone::Stop()
{
	m_started = 0;
}

SeManagerBase* SeDefinitionNodeDriftZone::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeDefinitionNodeDriftZone::~SeDefinitionNodeDriftZone()
{
}

// The render thread's half of OnUpdatedWorldMatrix: the zone's scene task (when made) takes the new
// world matrix and updates its cull sphere.
void SeInstanceNodeDriftZone::OnUpdatedWorldMatrixTask(SlRenderContext&, void* data)
{
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task != 0)
	{
		const SlSimdMath::SlMatrix4* const matrix = static_cast<const SlSimdMath::SlMatrix4*>(data);
		task->m_matrix.row[0] = matrix->row[0];
		task->m_matrix.row[1] = matrix->row[1];
		task->m_matrix.row[2] = matrix->row[2];
		task->m_matrix.row[3] = matrix->row[3];
		task->UpdateCullSphere();
	}
}

// each pair of the batch (from the first pair to draw, at most 100) gives two vertices
void SeInstanceNodeDriftZone::GenerateVerts(SlRenderContext&, SlSimdMath::SlVector4*, unsigned int*, SlSimdMath::SlVector4*)
{
	unsigned int batch = m_pairsLeft;
	m_vertexCount = 0;
	if (batch > kBatchPairs)
	{
		batch = kBatchPairs;
	}
	if (batch >= 2)
	{
		const unsigned int first = m_firstPair;
		for (unsigned int pair = first; pair < first + batch; ++pair)
		{
			const DriftZoneVertPair& record = m_pairs[pair];
			const float v = record.m_v;
			for (unsigned int edge = 0; edge < 2; ++edge)
			{
				m_positions[m_vertexCount] = record.m_edges[edge];
				m_colours[m_vertexCount] = m_vertexColour;
				m_texCoords[m_vertexCount].Y() = v;
				m_texCoords[m_vertexCount].X() = 1.0f;
				++m_vertexCount;
			}
		}
	}
	m_pairsLeft -= batch;
	m_firstPair += batch;
}

void SeInstanceNodeDriftZone::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & kZoneFlag_InScene) != 0)
	{
		return;
	}
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	SlSimdMath::SlVec(_mm_set_ps(1000.0f, 0.0f, 0.0f, 0.0f)).Store(entity->m_boundingSphere);
	entity->UpdateCullSphere();
	SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity >(m_sceneTask.Get()));
	m_graphFlags |= kZoneFlag_InScene;
}

void SeInstanceNodeDriftZone::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & kZoneFlag_InScene) == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity >(m_sceneTask.Get()));
	m_graphFlags &= ~kZoneFlag_InScene;
}

int SeInstanceNodeDriftZone::OnCreateObjects()
{
	m_sceneTask = SlSceneRef<SeSceneManagerTask >(SeSceneManagerTask::Create().Get());
	m_sceneTask.Get()->m_pNode = this;
	m_sceneTask.Get()->SetLayerMask(0x4000003F);
	m_sceneTask.Get()->SetWindowMask(0x10000FFF);
	m_sceneTask.Get()->SetDrawFlags(0x4000003F);
	m_sceneTask.Get()->m_passFlags = 4;
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	entity->m_sortKey = -12;
	entity->m_sortKey2 = -1;
	return 1;
}

int SeDefinitionNodeDriftZone::OnCreate()
{
	SlRenderer::AddRenderTask(this, &SeDefinitionNodeDriftZone::OnCreateTask, this, 0);
	return 1;
}

SeInstanceNodeDriftZone::SeInstanceNodeDriftZone()
{
	m_pairCount = 0;
	m_pairsLeft = 0;
	m_vertexCount = 0;
	m_unknown168 = 64.0f;
	m_vertexColour = SlColourStatic<SlColourRGBA>::WHITE_AOVR2.m_packed;
	m_unknown16C = 2048.0f;
	m_unknown68B0 = 0;
	m_materialHash = 0;
	m_pTexture.Reset();
	m_renderBuffer = 0;
	m_renderBuffer1 = 0;
}

SeInstanceNodeDriftZone::~SeInstanceNodeDriftZone()
{
	m_started = 0;
}

SE_RTTI* SeInstanceNodeDriftZone::GetSE_RTTI() const
{
	return &SeInstanceNodeDriftZone::m_SE_RTTI;
}

SE_RTTI* SeInstanceNodeDriftZone::GetSE_RTTIPtr() const
{
	return &SeInstanceNodeDriftZone::m_SE_RTTI;
}

int SeInstanceNodeDriftZone::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceNodeDriftZone::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceNodeDriftZone::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeInstanceNodeDriftZone::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// The drift zone's scene object, counted.
SlSceneRef<SlSceneObject > SeInstanceNodeDriftZone::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject >(m_sceneTask);
}

void SeInstanceNodeDriftZone::OnUpdatedWorldMatrix()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeDriftZone::OnUpdatedWorldMatrixTask, &m_world, sizeof(m_world));
}

void SeInstanceNodeDriftZone::OnRemovedFromGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeDriftZone::OnRemoveFromSceneManagerTask, 0, 0);
}

void SeInstanceNodeDriftZone::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	SlRenderer::AddRenderTask(this, &SeInstanceNodeDriftZone::OnAddToSceneManagerTask, 0, 0);
}

void SeInstanceNodeDriftZone::Destroy()
{
	m_pTexture.Reset();
}

void SeInstanceNodeDriftZone::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_sceneTask.Reset();
	m_pTexture.Reset();
}

SePtr<SeInstanceNode > SeDefinitionNodeDriftZone::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceNodeDriftZone>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceNodeDriftZone>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	SeDefinitionTransformNode::InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	return SePtr<SeInstanceNode >(instance.Get());
}

void SeInstanceNodeDriftZone::FindTex()
{
	static const unsigned int uiHASH = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/slipstream_a_diff.tga.texture", kFnvOffsetBasis);
	m_pTexture = SlResourceDatabase::FindResourceByHash<SlTexture>(uiHASH, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
}

// the texture is found once; while the game runs the render thread is told which buffer to draw
void SeInstanceNodeDriftZone::OnPostUpdate()
{
	if (m_pTexture.Get() == 0)
	{
		FindTex();
	}
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	if (clock->m_stepMode != 0 && clock->m_stepRequested != 1)
	{
		return;
	}
	const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	if (physics->m_running == 0)
	{
		return;
	}
	SlRenderer::AddRenderTask(this, &SeInstanceNodeDriftZone::SetRenderBuffer, reinterpret_cast<const void*>(m_renderBuffer), 0);
	m_renderBuffer ^= 1;
}

int SeInstanceNodeDriftZone::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeDriftZone::OnScheduledForDeletionTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// 0x00666F50: forwards to SeInstanceNodeDriftZone::FindTex (0x00666DB0)
void SeInstanceNodeDriftZone::Init()
{
	this->::SeInstanceNodeDriftZone::FindTex();
}

// One batch of the strip: the material the definition names (else "simpletex.material" with the
// view projection in its first constant buffer), the zone texture on it and sampler 0 without its
// address modes; culling off with the alpha test of the global switch; the zone's own instance of
// the material (made on first use), and the batch's vertices (position, colour, texture
// coordinates) drawn with indices 0..n-1 in the effects' vertex declaration.
void SeInstanceNodeDriftZone::RenderTask1(SlRenderContext& context)
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	SlMaterial2* material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		m_materialHash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1).Get();
	if (material == 0)
	{
		material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
			SlStringIdHash<19>::Calc("simpletex.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1).Get();
		if (material == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\DriftZone.cpp", 0x188);
			SlDebugPrintf(SlDebugLevel_Error, "SeInstanceParticleSystemNode::Draw() No material to draw with");
			return;
		}
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[0];
		float* const data = buffer != 0 ? buffer->Lock(context) : 0;
		SlMatrix4_StoreTransposed(data, context.m_viewProjection);
		if (material->m_pConstantBuffers[0] != 0)
		{
			material->m_pConstantBuffers[0]->m_locked = 0;
		}
	}

	if (m_pTexture.Get() != 0)
	{
		material->SetTexture(context, 0, &m_pTexture);
	}
	const SlResPtr<SlSampler> sampler = material->GetSampler(context, 0);
	if (sampler.Get() != 0)
	{
		SlSamplerState state;
		state.m_values[0] = sampler->m_state.m_values[0] & ~0x1FFu;
		state.m_values[1] = sampler->m_state.m_values[1];
		state.m_masks[0] = 0xFFFFFFFF;
		state.m_masks[1] = 0xFFFFFFFF;
		sampler->SetSamplerState(context, state);
	}

	SlRenderState renderState;
	renderState.m_bits2.m_cullCounterClockwise = 0;
	renderState.m_bits.m_cullCounterClockwise = 0;
	renderState.m_bits2.m_cullEnable = 0;
	renderState.m_bits.m_cullEnable = 0;
	renderState.m_bits2.m_alphaTestEnable = 0;
	renderState.m_bits.m_alphaTestEnable = g_DriftZone_AlphaTest;
	const unsigned short count = static_cast<unsigned short>(m_vertexCount - 2);
	renderState.m_masks[0] = 0x70000000;

	if (m_pMaterial.Get() == 0)
	{
		const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
			m_materialHash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		if (source.Get() == 0)
		{
			return;
		}
		m_pMaterial = SlMaterial2_Allocate();
		m_pMaterial->Instance(context, source);
	}
	SlRenderStateManager::PushState(context, renderState, 1);
	SlTempPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleStrip;
	params.m_vertexCount = count;
	params.m_indexCount = count;
	params.m_material = m_pMaterial;
	params.m_declaration = RaceHandler::m_pWorld->m_pEffectsManager->GetVertexDeclaration();
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	DriftZoneVertex* vertices;
	unsigned short* indices;
	primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	for (unsigned short i = 0; i < count; ++i)
	{
		DriftZoneVertex& vertex = vertices[i];
		vertex.x = m_positions[i].X();
		vertex.y = m_positions[i].Y();
		vertex.z = m_positions[i].Z();
		vertex.colour = m_colours[i];
		vertex.u = m_texCoords[i].X();
		vertex.v = m_texCoords[i].Y();
		indices[i] = i;
	}
	primitive.m_platform.End(context);
	SlRenderStateManager::PopState(context, 1);
}

void SeInstanceNodeDriftZone::RenderTask(SlRenderContext& context)
{
	m_firstPair = 0;
	m_pairsLeft = m_pairCount;
	if (m_pairCount < 2)
	{
		return;
	}
	for (;;)
	{
		GenerateVerts(context, m_positions, m_colours, m_texCoords);
		if (m_vertexCount < 4)
		{
			break;
		}
		RenderTask1(context);
	}
}

void SeInstanceNodeDriftZone::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4&, unsigned int)
{
	SlSimdMath::SlMatrix4 identity;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(identity.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(identity.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(identity.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(identity.row[3]);
	SlModelLibrary::SetWorldMatrix(context, identity);
	RenderTask(context);
}

// a render thread sync point queued for the zone (its task is empty).
void SeDefinitionNodeDriftZone::OnCreateTask(SlRenderContext&, void*)
{
}
