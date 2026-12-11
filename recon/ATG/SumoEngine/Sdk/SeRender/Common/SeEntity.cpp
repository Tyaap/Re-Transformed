#include "SeEntity.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeEntityManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeSceneModel.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SePtr.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlRenderCommand.h"
#include "SeAnimation/Common/SeGraphNodeFlagForUpdate.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeWindow.h"
#include "SeEntitySceneSetup.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlDebug.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeInterpolation.h"
#include <new>
#include <string.h>
#include <windows.h>

namespace
{
	// a colour change for the render thread: the colour, multiply (0) or add (1), and the mask
	struct ColourChange
	{
		float colour[4];
		unsigned int add;
		unsigned int mask;
	};
}

// what the update thread sends the render thread's OnUpdateWorldMatrixTask
struct __declspec(align(16)) SeEntityWorldMatrixPayload
{
	SlSimdMath::SlMatrix4 m_world;
	SlSimdMath::SlMatrix4* m_pBoneMatrices;
	float* m_pUserFloats;
	unsigned int m_reserved[2];
};

SeManagerBase* SeEntityManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A390

SeEntityManager::SeEntityManager()
{
}

SE_RTTI* SeEntityManager::GetSE_RTTI() const  // 0x005421A0
{
	return &SeEntityManager::m_SE_RTTI;
}

SE_RTTI* SeEntityManager::GetSE_RTTIPtr() const
{
	return &SeEntityManager::m_SE_RTTI;
}

SeManagerBase* SeEntityManager::GetManager() const  // 0x005421B0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeEntityManager::GetManagerListVisible()  // 0x005421D0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeEntityManager::GetMetaFileSerialise() const  // 0x005421E0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeEntityManager::SetMetaFileSerialise(unsigned int serialise)  // 0x005421F0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the pose drawn with: the given bone matrices and user floats, or the bind pose's. With user
// floats, the bounds centre and box follow the resource's bones (an absolute extent).
void SlModel::SetPose(SlRenderContext&, SlSimdMath::SlMatrix4* matrices, float* floats)
{
	m_pBones = matrices != 0 ? matrices : m_pResource->m_pBindMatrices;
	m_pBoneFloats = floats != 0 ? floats : m_pResource->m_pBindFloats;
	const int centreBone = m_pResource->m_centreBone;
	if (centreBone != -1 && floats != 0)
	{
		SlSimdMath::SlVec(_mm_loadu_ps(floats + centreBone)).Store(m_centre);
	}
	const int boundsBone = m_pResource->m_boundsBone;
	if (boundsBone != -1 && floats != 0)
	{
		const __m128 extent = _mm_loadu_ps(floats + boundsBone + 4);
		SlSimdMath::SlVec(_mm_loadu_ps(floats + boundsBone)).Store(m_boxCentre);
		SlSimdMath::SlVec(_mm_andnot_ps(SlSimdMath::SignMask().m, extent)).Store(m_boxExtent);
	}
	++m_frame;
}

SeInstanceEntityNode::SeInstanceEntityNode()
{
	m_unknown168 = 0;
	m_unknown16C = 0;
	m_sortLayer = 0;
	m_entityFlags.m_SeInstanceEntityNodeFlagsStorage = 2;
	m_drawMask = 0xFFFF9FFF;
	m_pad17C = 0xBADF00D;
}

SE_RTTI* SeInstanceEntityNode::GetSE_RTTI() const  // 0x00542320
{
	return &SeInstanceEntityNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceEntityNode::GetSE_RTTIPtr() const
{
	return &SeInstanceEntityNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceEntityNode::GetManager() const  // 0x00542330
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceEntityNode::GetManagerListVisible()  // 0x00542350
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceEntityNode::GetMetaFileSerialise() const  // 0x00542360
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceEntityNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00542370
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// on the render thread: the scene model's level of detail is set from the queued byte (every byte
// of it: 0 fixes the first level, 0xFF gives -1, the dynamic choice)
void SeInstanceEntityNode::OnSetDebugDynamicLodTask(SlRenderContext&, void* data)
{
	// the byte given, in every byte of the lod (shl 8 / or three times)
	const unsigned int value = *static_cast<const unsigned char*>(data);
	unsigned int lod = value;
	lod = lod << 8 | value;
	lod = lod << 8 | value;
	lod = lod << 8 | value;
	m_pSceneEntity->m_lod = lod;
}

// on the render thread: the entity is drawn in the forward pass (data non-zero) or back in its
// own passes; the scene model's pass flags follow (forward only: 0x10 without the first two)
void SeInstanceEntityNode::SetForceForwardRenderTask(SlRenderContext&, void* data)
{
	m_entityFlags.m_forceForwardRender = data != 0;
	SlSceneModel* const scene = m_pSceneEntity.Get();
	if (scene != 0)
	{
		if (m_entityFlags.m_forceForwardRender)
		{
			scene->m_passFlags = (scene->m_passFlags & 0xFFFFFFFC) | 0x10;
			return;
		}
		scene->m_passFlags &= 0xFFFFFFEF;
	}
}

// the model released (by the member's destructor), then the transform node
SeDefinitionEntityNode::~SeDefinitionEntityNode()
{
}

// a node that was unresolved before and is resolved now joins the graph again.
int SeInstanceEntityNode::OnPostLoadResolve()
{
	const unsigned int wasUnresolved = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0;
	const int result = SeInstanceTransformNode::OnPostLoadResolve();
	if (wasUnresolved != 0 && (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		OnAddedToGraph();
		SeGraphNode_FlagForUpdate(this);
	}
	return result;
}

// render thread: the entity's scene object released
void SeInstanceEntityNode::OnCleanupTask(SlRenderContext&, void*)
{
	m_pSceneEntity = SlSceneRef<SlSceneModel>();
}

// The graph search the entity code uses (the original's VisitDecendantsThatDeriveFrom with a
// FindVisitor): every node from the given one (the root's first child by default), its following
// siblings and children that derives from the class is added to the visitor's array. False when
// there is nothing to start from.
bool SeGraphNode::VisitDecendantsThatDeriveFrom(const SE_RTTI& type, SeGraphNodeFindVisitor& visitor, SeGraphNode* node)
{
	if (node == 0)
	{
		node = m_pFirstChild;
		if (node == 0)
		{
			return false;
		}
	}
	if (node->DerivesFrom(type) != 0)
	{
		visitor.m_pArray->Add(node);
	}
	if (node->m_pNextSibling != 0 && !VisitDecendantsThatDeriveFrom(type, visitor, node->m_pNextSibling))
	{
		return false;
	}
	if (node->m_pFirstChild != 0 && !VisitDecendantsThatDeriveFrom(type, visitor, node->m_pFirstChild))
	{
		return false;
	}
	return true;
}

SeDefinitionEntityNode::SeDefinitionEntityNode()
{
}

SE_RTTI* SeDefinitionEntityNode::GetSE_RTTI() const  // 0x00542850
{
	return &SeDefinitionEntityNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionEntityNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionEntityNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionEntityNode::GetManager() const  // 0x00542860
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionEntityNode::GetManagerListVisible()  // 0x00542880
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionEntityNode::GetMetaFileSerialise() const  // 0x00542890
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionEntityNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005428A0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// render thread: the model released
void SeDefinitionEntityNode::Cleanup(SlRenderContext&, void*)
{
	m_model.Reset();
}

int SeDefinitionEntityNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SeDefinitionEntityNode::Cleanup, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

// the model set (passed by value: the definition takes its own reference)
void SeDefinitionEntityNode::BindSlModel(SlResPtr<SlModel> model)
{
	m_model = model;
}

// an instance of the entity: named after the definition with its timestamp when no name is given,
// then its data and children instanced and the transform data copied
SePtr<SeInstanceNode> SeDefinitionEntityNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceEntityNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceEntityNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceEntityNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode>(instance.Get());
}

int SeInstanceEntityNode::OnScheduledForDeletion()
{
	ForgetInterpolation(this);
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnCleanupTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

void SeInstanceEntityNode::DebugDisableDynamicLods()
{
	const int enable = 0;
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnSetDebugDynamicLodTask, &enable, sizeof(enable));
}

// one of the model's materials, referenced (none past them)
SlResPtr<SlMaterial2> SlModel::GetMaterial(SlRenderContext&, unsigned int index) const
{
	if (index < m_materialCount)
	{
		return m_pMaterials[index];
	}
	return SlResPtr<SlMaterial2>();
}

// an entity's scene object: a scene model with no model, no render callbacks and no level of
// detail chosen
SeSceneModel::SeSceneModel()
	: m_pPreRender(0), m_pPostRender(0), m_pPreRenderData(0), m_pPostRenderData(0), m_needsProcess(0)
{
}

int SeSceneModel::Id() const
{
	return static_cast<int>(ClassId());
}

// its own class, then the scene model's
int SeSceneModel::Is(unsigned int id)
{
	return id == ClassId() || SlSceneModel::Is(id) != 0;
}

int SeSceneModel::NeedsProcess() const
{
	return m_needsProcess;
}

// drawn between its optional callbacks, each given its own data
void SeSceneModel::Process(SlRenderContext& context, unsigned int pass, unsigned int unused, unsigned int flags)
{
	if (m_pPreRender != 0)
	{
		m_pPreRender(context, m_pPreRenderData);
	}
	SlSceneModel::Process(context, pass, unused, flags);
	if (m_pPostRender != 0)
	{
		m_pPostRender(context, m_pPostRenderData);
	}
}

// render thread: the scene object takes the node's world matrix; an animated model on a shown node
// with a definition also has its pose set and its bounds centre taken from the model
void SeInstanceEntityNode::OnUpdateWorldMatrixTask(SlRenderContext& context, void* data)
{
	SlSceneModel* const scene = m_pSceneEntity.Get();
	if (scene == 0)
	{
		return;
	}
	const SeEntityWorldMatrixPayload* const payload = static_cast<const SeEntityWorldMatrixPayload*>(data);
	SlSimdMath::CopyMatrix(scene->m_matrix, payload->m_world);
	scene->UpdateCullSphere();
	if ((payload->m_pBoneMatrices == 0 && payload->m_pUserFloats == 0) || GetDefinitionPtr() == 0)
	{
		return;
	}
	SlResPtr<SlModel> model = m_pSceneEntity->GetModel();
	if (model.Get() == 0)
	{
		return;
	}
	model->SetPose(context, payload->m_pBoneMatrices, payload->m_pUserFloats);
	scene->m_boundingSphere = model->m_centre;
	scene->UpdateCullSphere();
}

// the world matrix sent to the render thread (OnUpdateWorldMatrixTask) with the animator's current
// bone matrices and user floats
namespace
{
	// the uncapped loop's moved entities (InterpolateRenderFrame)
	SeInterpolation::Set g_SeEntity_Interpolation;
}

void SeInstanceEntityNode::OnUpdatedWorldMatrix()
{
	SeEntityWorldMatrixPayload* const payload = SeQueueMemberRenderCommand<SeInstanceEntityNode, SeEntityWorldMatrixPayload>(this, &SeInstanceEntityNode::OnUpdateWorldMatrixTask);
	SlSimdMath::CopyMatrix(payload->m_world, m_world);
	SePtr<SeNodeBase> held(m_pAnimator);
	if (held.Get() == 0)
	{
		payload->m_pBoneMatrices = 0;
		payload->m_pUserFloats = 0;
	}
	else
	{
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
		if (!animator->m_animCompletion.IsDone())
		{
			SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
		}
		SlSkeletonPose* pose = animator->m_pAnim;
		if (pose == 0)
		{
			payload->m_pBoneMatrices = 0;
		}
		else
		{
			if (pose->m_dirtyCount != 0)
			{
				pose->EvaluateMatrices();
			}
			payload->m_pBoneMatrices = pose->m_pWorlds[pose->m_current];
		}
		if (!animator->m_animCompletion.IsDone())
		{
			SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
		}
		pose = animator->m_pAnim;
		payload->m_pUserFloats = pose != 0 ? pose->m_pWorldFloats[pose->m_current] : 0;
	}
	RenderCommand_Submit(payload);
	if (SeTickRate::g_uncapped != 0)
	{
		g_SeEntity_Interpolation.Record(this, &m_world.row[0].X(), SeTickRate::g_simTick);
	}
}

// the blended world of one entity for this display frame: the same render task as a tick's, without a pose
void SeEntity_SendInterpolatedWorld(void* key, const float* world, void*)
{
	SeInstanceEntityNode* const node = static_cast<SeInstanceEntityNode*>(key);
	SeEntityWorldMatrixPayload* const payload = SeQueueMemberRenderCommand<SeInstanceEntityNode, SeEntityWorldMatrixPayload>(node, &SeInstanceEntityNode::OnUpdateWorldMatrixTask);
	memcpy(&payload->m_world.row[0].X(), world, 16 * sizeof(float));
	payload->m_pBoneMatrices = 0;
	payload->m_pUserFloats = 0;
	RenderCommand_Submit(payload);
	++SeTickRate::g_statBlendSends;
}

void SeInstanceEntityNode::InterpolateRenderFrame(unsigned int tick, float alpha)
{
	g_SeEntity_Interpolation.Emit(tick, alpha, &SeEntity_SendInterpolatedWorld, 0);
	SeTickRate::g_statTrackedNodes = g_SeEntity_Interpolation.Count();
}

void SeInstanceEntityNode::ForgetInterpolation(SeInstanceEntityNode* node)
{
	if (SeTickRate::g_uncapped != 0)
	{
		g_SeEntity_Interpolation.Remove(node);
	}
}

void SeEntity_SnapInterpolationKey(void* key);

void SeInstanceEntityNode::SnapInterpolation(SeInstanceEntityNode* node)
{
	SeEntity_SnapInterpolationKey(node);
}

// any graph node: a no-op unless it is an entity that moved (SeWindowManager_SnapTree)
void SeEntity_SnapInterpolationKey(void* key)
{
	if (SeTickRate::g_uncapped != 0)
	{
		SeTickRate::g_statSnapNodes += g_SeEntity_Interpolation.Snap(key, SeTickRate::g_simTick);
	}
}

// render thread: an entity in the scene (graph flag 0x2) has its model's pose reset to the bind
// pose, its scene object taken out of the scene manager and its model dropped
void SeInstanceEntityNode::OnRemoveFromSceneManagerTask(SlRenderContext& context, void*)
{
	if ((m_graphFlags & 2) == 0)
	{
		return;
	}
	if (m_pSceneEntity->GetModel().Get() != 0)
	{
		m_pSceneEntity->GetModel()->SetPose(context, 0, 0);
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_pSceneEntity));
	m_graphFlags &= 0xFFFFFFFD;
	m_pSceneEntity->SetModel(SlResPtr<SlModel>());
	m_drawMask &= 0xFFFF9FFF;
}

// render thread: a colour change (see SetColour) applied to the entity's materials. The entity
// first gets a model (draw mask bit 13) and materials (bit 14) of its own; then each of its
// materials takes the definition model's colours: a change with no mask sets the multiply (or,
// when adding, the add) colour; otherwise the model's multiply colour is multiplied, or its add
// colour added to. A material that becomes see-through (alpha under 0.99) blends; an opaque one
// takes the model's render state again. The node remembers whether it is see-through (entity
// flag 0x1).
void SeInstanceEntityNode::OnSetColourTask(SlRenderContext& context, void* data)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	SlModel* const model = m_pDefinition != 0 ? static_cast<SeDefinitionEntityNode*>(m_pDefinition.Get())->m_model.Get() : 0;
	if (model == 0)
	{
		return;
	}
	const ColourChange* const change = static_cast<const ColourChange*>(data);
	if ((m_drawMask & 0x6000) != 0x6000)
	{
		if ((m_drawMask & 0x2000) == 0)
		{
			SlResPtr<SlModel> old = m_pSceneEntity->GetModel();
			m_drawMask |= 0x2000;
			SlResPtr<SlModel> unique;
			unique = SlModel::Create();
			unique->Instance(context, old, 0);
			m_pSceneEntity->SetModel(unique);
		}
		if ((m_drawMask & 0x4000) == 0)
		{
			SlResPtr<SlModel> unique = m_pSceneEntity->GetModel();
			m_drawMask |= 0x4000;
			unique->InstanceMaterials(context);
		}
	}
	SlModel* const instance = m_pSceneEntity->GetModel().Get();
	if (instance == 0 || model->m_materialCount != instance->m_materialCount)
	{
		return;
	}
	for (unsigned int i = 0; i < model->m_materialCount; ++i)
	{
		SlMaterial2* const source = model->GetMaterial(context, i).Get();
		SlMaterial2* const target = instance->GetMaterial(context, i).Get();
		if (source == target)
		{
			continue;
		}
		float* from = 0;
		SlConstantBuffer* const sourceBuffer = source->m_pConstantBuffers[2];
		if (sourceBuffer != 0)
		{
			from = sourceBuffer->Lock(context);
		}
		if (from != 0)
		{
			float* to = 0;
			SlConstantBuffer* const targetBuffer = target->m_pConstantBuffers[2];
			if (targetBuffer != 0)
			{
				to = targetBuffer->Lock(context);
			}
			if (to != 0)
			{
				if (change->mask != 0)
				{
					if (change->add == 0)
					{
						for (int c = 0; c < 4; ++c)
						{
							to[c] = from[c] * change->colour[c];
						}
					}
					else
					{
						for (int c = 0; c < 4; ++c)
						{
							to[4 + c] = from[4 + c] + change->colour[c];
						}
					}
				}
				else if (change->add == 0)
				{
					for (int c = 0; c < 4; ++c)
					{
						to[c] = change->colour[c];
					}
				}
				else
				{
					for (int c = 0; c < 4; ++c)
					{
						to[4 + c] = change->colour[c];
					}
				}
				SlRenderState* const state = target->m_stateCount != 0 ? target->m_pStates : 0;
				if (to[3] < 0.99f)
				{
					state->m_masks[0] |= 0xF;
					state->m_bits.m_blendEnable = 1;
					state->m_bits2.m_blendEnable = 0;
					state->SetSrcBlend(4, 0);
					if ((state->m_values[0] & 0xF00) == 0)
					{
						state->SetDestBlend(5, 0);
					}
				}
				else
				{
					*state = *(source->m_stateCount != 0 ? source->m_pStates : 0);
				}
				if (targetBuffer != 0)
				{
					targetBuffer->Unlock();
				}
			}
			if (sourceBuffer != 0)
			{
				sourceBuffer->Unlock();
			}
		}
	}
	const bool seeThrough = change->colour[3] < 0.99f;
	m_entityFlags.m_forceForwardRender = seeThrough;
}

// The entity's scene object, as a counted reference.
SlSceneRef<SlSceneObject> SeInstanceEntityNode::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject>(m_pSceneEntity.Get());
}

// a new scene object for an entity (16-aligned from the scene allocator), referenced
SlSceneRef<SeSceneModel> SeSceneModel::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SeSceneModel), 16);
	return SlSceneRef<SeSceneModel>(new (memory) SeSceneModel);
}

// the scene object made with its default draw settings, and the instance flags (bits 13, 14)
// cleared
int SeInstanceEntityNode::OnCreateObjects()
{
	m_pSceneEntity = SeSceneModel::Create();
	m_pSceneEntity->SetLayerMask(0);
	m_pSceneEntity->SetWindowMask(0x10000FFF);
	m_pSceneEntity->SetDrawFlags(0x4000003F);
	SlSceneEntity* const scene = m_pSceneEntity.Get();
	scene->SetRenderMask(0x3F000);
	m_drawMask &= 0xFFFF9FFF;
	return 1;
}

void SeInstanceEntityNode::OnRemovedFromGraph()
{
	ForgetInterpolation(this);
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnRemoveFromSceneManagerTask, 0, 0);
}

// render thread: the entity's scene object set up from what OnAddedToGraph sent. Without a model
// yet it gets one: the model itself when there is no animator or its bounds follow no bone, else
// an instance of its own (draw mask bit 13); the bounds centre comes from it. With a model, the
// pass flags follow it and the setup (bit 0: no culling, bit 1: shadows) and the scene masks are
// set; an entity with flag 0x4 is drawn without fading. An object not yet in the scene (graph flag
// 0x2) takes the world matrix and is added; the animator's cell is copied.
void SeInstanceEntityNode::OnAddToSceneManagerTask(SlRenderContext& context, void* data)
{
	const SeEntitySceneSetup* const setup = static_cast<const SeEntitySceneSetup*>(data);
	if (m_pSceneEntity->GetModel().Get() == 0 && setup->m_pModel != 0)
	{
		SlResPtr<SlModel> instance;
		const SlModelResource* const resource = setup->m_pModel->m_pResource.Get();
		if (setup->m_pAnimator != 0 && (resource == 0 || resource->m_centreBone != -1))
		{
			m_drawMask |= 0x2000;
			instance = SlModel::Create();
			instance->Instance(context, SlResPtr<SlModel>(setup->m_pModel), 0);
		}
		else
		{
			instance = SlResPtr<SlModel>(setup->m_pModel);
		}
		m_pSceneEntity->SetModel(instance);
		m_pSceneEntity->m_boundingSphere = instance->m_centre;
		m_pSceneEntity->UpdateCullSphere();
	}
	if (m_pSceneEntity->GetModel().Get() != 0)
	{
		SlSceneModel* const scene = m_pSceneEntity.Get();
		unsigned int passFlags = scene->GetModel()->m_pResource->m_passFlags & 0xFFFFFFEF;
		if ((setup->m_entityFlags & 1) != 0)
		{
			passFlags = (passFlags & 0xFFFFFFFC) | 0x10;
		}
		scene->m_passFlags = passFlags;
		unsigned int mask = setup->m_drawMask & scene->m_drawFlags & 0xFEFFFFFF;
		if ((setup->m_entityFlags & 2) != 0)
		{
			mask |= 0x1000000;
		}
		scene->m_sortLayer = setup->m_sortLayer;
		scene->SetDrawFlags(mask);
		if (scene->m_layerMask != 0)
		{
			scene->SetLayerMask(mask);
		}
		if (m_entityFlags.m_isHidden)
		{
			scene->SetRenderMask(0);
		}
	}
	if (m_pSceneEntity->GetModel().Get() != 0 && (m_graphFlags & 2) == 0)
	{
		SlSimdMath::SlMat(setup->m_world).Store(m_pSceneEntity->m_matrix);
		m_pSceneEntity->UpdateCullSphere();
		SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(m_pSceneEntity));
		m_graphFlags |= 2;
	}
	if (setup->m_pAnimator != 0)
	{
		m_pSceneEntity->m_cell = static_cast<const SeInstanceAnimatorNode*>(setup->m_pAnimator)->m_cell;
	}
}

// a shown entity joining the graph: the scene object is set up on the render thread with the
// definition's model
void SeInstanceEntityNode::OnAddedToGraph()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	SeGraphNode::OnAddedToGraph();
	SeEntitySceneSetup* const setup = static_cast<SeEntitySceneSetup*>(SlRenderer::AllocRenderTask(this,
		&SeInstanceEntityNode::OnAddToSceneManagerTask, sizeof(SeEntitySceneSetup)));
	const SeDefinitionNode* const definition = m_pDefinition;
	SlModel* const model = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && definition != 0 ? static_cast<const SeDefinitionEntityNode*>(definition)->m_model.Get() : 0;
	setup->m_pModel = model;
	SlSimdMath::CopyMatrix(setup->m_world, m_world);
	setup->m_pAnimator = m_pAnimator;
	setup->m_entityFlags = m_entityFlags.m_SeInstanceEntityNodeFlagsStorage;
	setup->m_sortLayer = m_sortLayer;
	setup->m_drawMask = m_drawMask;
	RenderCommand_Submit(setup);
}

// render thread: a new animator for an entity in the scene; its model is dropped (and the instance
// flags, draw mask bits 13 and 14, cleared) and the entity is set up again from the setup
void SeInstanceEntityNode::OnAddToSceneManagerTaskNullModel(SlRenderContext& context, void* data)
{
	m_pSceneEntity->SetModel(SlResPtr<SlModel>());
	m_drawMask &= 0xFFFF9FFF;
	OnAddToSceneManagerTask(context, data);
}

// the animator set; a first animator on a shown entity whose model can be animated (no resource,
// or one whose bounds follow a bone) is attached on the render thread
int SeInstanceEntityNode::SetAnimatorPtr(SeGraphNode* animator)
{
	SeGraphNode* const old = m_pAnimator;
	if (old != animator)
	{
		m_pAnimator = animator;
	}
	if (animator == 0 || old != 0 || (m_drawMask & 0x2000) != 0 || (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return 0;
	}
	const SeDefinitionNode* const definition = m_pDefinition;
	SlModel* const model = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && definition != 0 ? static_cast<const SeDefinitionEntityNode*>(definition)->m_model.Get() : 0;
	if (model == 0)
	{
		return 0;
	}
	const SlModelResource* const resource = model->m_pResource.Get();
	if (resource != 0 && resource->m_centreBone == -1)
	{
		return 0;
	}
	SeEntitySceneSetup* const setup = static_cast<SeEntitySceneSetup*>(SlRenderer::AllocRenderTask(this,
		&SeInstanceEntityNode::OnAddToSceneManagerTaskNullModel, sizeof(SeEntitySceneSetup)));
	setup->m_pModel = model;
	SlSimdMath::CopyMatrix(setup->m_world, m_world);
	setup->m_pAnimator = m_pAnimator;
	setup->m_entityFlags = m_entityFlags.m_SeInstanceEntityNodeFlagsStorage;
	setup->m_sortLayer = m_sortLayer;
	setup->m_drawMask = m_drawMask;
	RenderCommand_Submit(setup);
	return 0;
}

// a colour change queued for the entity, then for the entities below it
void SeInstanceEntityNode::SetColourMul(const SlColourfRGBA& colour, unsigned int mask, int recurse)
{
	ColourChange change;
	change.colour[0] = colour[0];
	change.colour[1] = colour[1];
	change.colour[2] = colour[2];
	change.colour[3] = colour[3];
	change.add = 0;
	change.mask = mask;
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnSetColourTask, &change, sizeof(change));
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourMul(colour, mask, 1);
	}
}

// a colour change from any node: on it when it is an entity, else on the entities below it
void SeInstanceEntityNode::SetColourMul(SePtr<SeGraphNode>& node, const SlColourfRGBA& colour, unsigned int mask, unsigned int recurse)
{
	SeGraphNode* const start = node.Get();
	if (start->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
	{
		static_cast<SeInstanceEntityNode*>(node.Get())->SetColourMul(colour, mask, recurse);
		return;
	}
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	start->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourMul(colour, mask, 1);
	}
}

// render thread: a multiply colour change applied to each entity of an array at once
void SeInstanceEntityNode::SetColourMul(SlRenderContext& context, const Se_TPointerArray<SeGraphNode>& nodes, const SlColourfRGBA& colour, unsigned int mask)
{
	ColourChange change;
	change.colour[0] = colour[0];
	change.colour[1] = colour[1];
	change.colour[2] = colour[2];
	change.colour[3] = colour[3];
	change.add = 0;
	change.mask = mask;
	for (unsigned int i = 0; i < nodes.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(nodes[i])->OnSetColourTask(context, &change);
	}
}

// a colour change queued for the entity, then for the entities below it
void SeInstanceEntityNode::SetColourAdd(const SlColourfRGBA& colour, unsigned int mask, int recurse)
{
	ColourChange change;
	change.colour[0] = colour[0];
	change.colour[1] = colour[1];
	change.colour[2] = colour[2];
	change.colour[3] = colour[3];
	change.add = 1;
	change.mask = mask;
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnSetColourTask, &change, sizeof(change));
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourAdd(colour, mask, 1);
	}
}

// a colour change from any node: on it when it is an entity, else on the entities below it
void SeInstanceEntityNode::SetColourAdd(SePtr<SeGraphNode>& node, const SlColourfRGBA& colour, unsigned int mask, unsigned int recurse)
{
	SeGraphNode* const start = node.Get();
	if (start->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
	{
		static_cast<SeInstanceEntityNode*>(node.Get())->SetColourAdd(colour, mask, recurse);
		return;
	}
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	start->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourAdd(colour, mask, 1);
	}
}

// 0x0069E110 folded on PC with ASNDefinitionScreenFadeNode::OnDelete
void SeDefinitionEntityNode::OnDelete()
{
	SeDefinitionNode::OnDelete();
}
