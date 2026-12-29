#include "SeParticleReference_Attributes.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeParticleReference.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeParticleManager.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SlParticle/Common/SlParticleStyle.h"
#include "SlParticle/Common/SlParticleContainerTypes.h"
#include "SeParticleSystemDrawInfo.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlDebug.h"
#include "SeParticleSystem.h"
#include "SlParticle/Common/SlParticle.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <new>
#include <stdlib.h>
#include "SeCore/Common/SeInterpolation.h"
#include "SeCore/Common/SeTickRate.h"
#include <xmmintrin.h>

// The scene manager's task for a node: its class id comes from the scene's id counter on first
// use; processing hands the node its run of the task under the entity's matrix.
int SeSceneManagerTask::Id() const
{
	return SeSceneManagerTask::ClassId();
}

int SeSceneManagerTask::Is(unsigned int id)
{
	if (id != static_cast<unsigned int>(SeSceneManagerTask::ClassId()) && SlSceneEntity::Is(id) == 0)
	{
		return 0;
	}
	return 1;
}

void SeSceneManagerTask::Process(SlRenderContext& context, unsigned int flags, unsigned int, unsigned int)
{
	if (m_pNode != 0)
	{
		m_pNode->OnSceneManager_Task(context, m_matrix, flags);
	}
}

// the particle reference's task has a class id of its own (from the same counter, on first use)
int SeParticleReferenceSceneTask::Id() const
{
	return SeParticleReferenceSceneTask::ClassId();
}

// its own class, then the scene manager task's
int SeParticleReferenceSceneTask::Is(unsigned int id)
{
	return id == SeParticleReferenceSceneTask::ClassId() || SeSceneManagerTask::Is(id) != 0;
}

// the colours start as no addition and a multiplier of one
SeInstanceParticleReferenceNode::SeInstanceParticleReferenceNode()
{
	m_flags = 0;
	m_colourAdd = g_SlVector4_Zero;
	m_colourMul = g_SlVector4_One;
	m_pad168 = 0xADADADAD;
	m_pad16C = 0xADADADAD;
}

void SeInstanceParticleReferenceNode::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task == 0 || task->m_pNode == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(task));
	m_sceneTask->m_pNode = 0;
}

// The reference draws the particle system its definition names: its task takes that system task's
// sphere (or none, when the node has no definition or system) and the given matrix.
void SeInstanceParticleReferenceNode::UpdateEntity(SlRenderContext&, const SlSimdMath::SlMatrix4* matrix)
{
	static const __m128 noSphere = { 0.0f, 0.0f, 0.0f, 0.0f };
	__m128 sphere = noSphere;
	if (GetDefinitionPtr() != 0)
	{
		SeInstanceParticleSystemNode* const system = static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionParticleReferenceNode*>(m_pDefinition.Get())->m_referenceSystem.Get());
		if (system != 0)
		{
			SeSceneManagerTask* const systemTask = system->m_sceneTask.Get();
			if (systemTask != 0)
			{
				sphere = SlSimdMath::SlVec(systemTask->m_boundingSphere).m;
			}
		}
	}
	SeSceneManagerTask* const task = m_sceneTask.Get();
	SlSimdMath::SlVec(sphere).Store(task->m_boundingSphere);
	if (matrix != 0)
	{
		task->m_matrix.row[0] = matrix->row[0];
		task->m_matrix.row[1] = matrix->row[1];
		task->m_matrix.row[2] = matrix->row[2];
		task->m_matrix.row[3] = matrix->row[3];
	}
	task->UpdateCullSphere();
}

int SeInstanceParticleReferenceNode::GetLayer() const
{
	int layer;
	const SeInstanceParticleSystemNode* system = 0;
	if (GetDefinitionPtr() != 0)
	{
		system = static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionParticleReferenceNode*>(m_pDefinition.Get())->m_referenceSystem.Get());
	}
	if (system != 0)
	{
		layer = system->GetLayer() + (static_cast<int>(m_flags << 28) >> 28);
		if (layer < 0)
		{
			return 0;
		}
		if (layer > 8)
		{
			return 8;
		}
	}
	else
	{
		layer = (static_cast<int>(m_flags << 28) >> 28) + 4;
	}
	return layer;
}

SlSceneRef<SlSceneObject> SeInstanceParticleReferenceNode::GetSlSceneObject()
{
	return m_sceneTask;
}

void SeDefinitionParticleReferenceNode::SetReferenceSystem(const SePtr<SeGraphNode>& system)
{
	if (system.Get() != 0)
	{
		m_referenceSystem = system;
		const char* name = system->GetName();
		SlStringT<char>::IntAssign(m_referenceSystemName, name, SlStringT<char>::IntGetLength(name));
		m_hash = system->m_uid;
		return;
	}
	m_referenceSystem = static_cast<SeGraphNode*>(0);
	SlStringT<char>::IntDeleteAll(m_referenceSystemName);
	m_hash = 0;
}

// the referenced system let go before the transform node's deletion
int SeDefinitionParticleReferenceNode::OnScheduledForDeletion()
{
	m_referenceSystem = 0;
	return SeDefinitionTransformNode::OnScheduledForDeletion();
}

SeInstanceParticleReferenceNode::~SeInstanceParticleReferenceNode()
{
	ForgetInterpolation(this);  // not in the original
}

void SeInstanceParticleReferenceNode::OnAddToSceneManagerTask(SlRenderContext& context, void* matrix)
{
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task == 0 || task->m_pNode != 0)
	{
		return;
	}
	task->m_pNode = this;
	UpdateEntity(context, static_cast<const SlSimdMath::SlMatrix4*>(matrix));
	SeWindowManager::ms_pSceneManager->AddEntity(m_sceneTask);
}

// a system drawn in world space (definition flag 0x40) keeps its reference out of the normal pass
void SeInstanceParticleReferenceNode::OnUpdateTask(SlRenderContext& context, void* data)
{
	const SlSimdMath::SlMatrix4* const matrix = static_cast<const SlSimdMath::SlMatrix4*>(data);
	UpdateEntity(context, matrix);
	m_sceneTask->m_passFlags = SlScenePass_Translucent;
	if (GetDefinitionPtr() == 0)
	{
		return;
	}
	SeInstanceParticleSystemNode* const system = static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionParticleReferenceNode*>(m_pDefinition.Get())->m_referenceSystem.Get());
	if (system == 0)
	{
		return;
	}
	if (system->GetDefinition() != 0 && (static_cast<const SeDefinitionParticleSystemNode*>(system->GetDefinition().Get())->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_ForceOpaque) != 0)
	{
		m_sceneTask->m_passFlags = SlScenePass_Opaque;
	}
}

void SeInstanceParticleReferenceNode::OnDelete()
{
	ForgetInterpolation(this);  // not in the original
	SeInstanceNode::OnDelete();
	m_sceneTask = SlSceneRef<SeSceneManagerTask>();
}

SlSceneRef<SeParticleReferenceSceneTask> SeParticleReferenceSceneTask::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SeParticleReferenceSceneTask), 16);
	return SlSceneRef<SeParticleReferenceSceneTask>(new (memory) SeParticleReferenceSceneTask());
}

SeDefinitionParticleReferenceNode::~SeDefinitionParticleReferenceNode()
{
}

SePtr<SeInstanceNode> SeDefinitionParticleReferenceNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceParticleReferenceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleReferenceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceParticleReferenceNode>(this, ownName, m_uid);
	}
	SeInstanceParticleReferenceNode* const node = instance.Get();
	SeDefinitionNode::InstanceDataAndHeirarchy(static_cast<SeInstanceNode*>(node), parent, flags);
	InstanceData(static_cast<SeInstanceTransformNode*>(node));
	return SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(node));
}

int SeDefinitionParticleReferenceNode::FixupPointers()
{
	// linked, or nothing to link: resolved
	if (m_referenceSystem.Get() != 0 || (m_hash == 0 && m_referenceSystemName.m_uLength == 0))
	{
		return 1;
	}
	SePtr<SeInstanceNode> found;
	if (m_referenceSystemName.m_uLength != 0)
	{
		SeParticleManager* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
		found = manager->FindInstance(m_referenceSystemName.GetHash());
	}
	// m_hash read again after the first search
	if (found.Get() == 0 && m_hash != 0)
	{
		found = SeParticleManager::ms_pSE_RTTI_SINGLETON->FindInstance(m_hash);
	}
	// a node of the wrong type is reported, then linked anyway
	SeInstanceNode* const node = found.Get();
	if (node != 0)
	{
		if (node->DerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI) == 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "SeDefinitionParticleReferenceNode::FixupPointers( ): Finding link for DefRefNode(%s) : The Found Node is of the wrong type (%s)",
				GetName(), node->GetName());
		}
		m_referenceSystem = SePtr<SeGraphNode>(node);
	}
	return m_referenceSystem.Get() != 0;
}

// created with its update callback on (OnUpdate queues the render-thread update each frame)
int SeInstanceParticleReferenceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceTransformNode::OnCreate();
}

int SeInstanceParticleReferenceNode::OnCreateObjects()
{
	m_sceneTask = SeParticleReferenceSceneTask::Create();
	m_sceneTask->SetLayerMask(0);
	m_sceneTask->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_sceneTask->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	m_sceneTask->m_passFlags = SlScenePass_Translucent;
	return 1;
}

void SeInstanceParticleReferenceNode::OnAddedToGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceParticleReferenceNode::OnAddToSceneManagerTask, &m_world, sizeof(m_world));
}

void SeInstanceParticleReferenceNode::OnRemovedFromGraph()
{
	if (SeTickRate::g_keepHistory == 0)
	{
		ForgetInterpolation(this);
	}
	SlRenderer::AddRenderTask(this, &SeInstanceParticleReferenceNode::OnRemoveFromSceneManagerTask, 0, 0);
}

// Not in the original: references moved by a tick are drawn at their world matrix blended to the frame's time, as
// the systems are (the systems they draw are blended already: the ones drawn relative to their system follow it)
namespace
{
	SeInterpolation::Set g_SeParticleReference_Interpolation;

	void SeParticleReference_SendInterpolatedWorld(void* key, const float* world, void*)
	{
		SlRenderer::AddRenderTask(static_cast<SeInstanceParticleReferenceNode*>(key), &SeInstanceParticleReferenceNode::OnUpdateTask,
			world, 16 * sizeof(float));
		++SeTickRate::g_statBlendSends;
		++SeTickRate::g_statReferenceBlends;
	}
}

// Not in the original: any graph node; a particle reference is sent world for this display frame (a joint
// follower's, SeInstanceEntityNode::FollowJointAtFrameTime). 0: not a reference.
int SeParticleReference_SendFrameWorld(SeGraphNode* node, const float* world)
{
	if (node->DerivesFrom(SeInstanceParticleReferenceNode::m_SE_RTTI) == 0)
	{
		return 0;
	}
	SeParticleReference_SendInterpolatedWorld(static_cast<SeInstanceParticleReferenceNode*>(node), world, 0);
	return 1;
}

void SeInstanceParticleReferenceNode::InterpolateRenderFrame(unsigned int tick, float alpha)
{
	g_SeParticleReference_Interpolation.Emit(tick, alpha, &SeParticleReference_SendInterpolatedWorld, 0);
}

void SeInstanceParticleReferenceNode::ForgetInterpolation(SeInstanceParticleReferenceNode* node)
{
	g_SeParticleReference_Interpolation.Remove(node);
}

// any graph node: a no-op unless it is a reference that moved (SeWindowManager_SnapTree)
void SeParticleReference_SnapInterpolationKey(void* key)
{
	SeTickRate::g_statSnapNodes += g_SeParticleReference_Interpolation.Snap(key, SeTickRate::g_simTick);
}

void SeInstanceParticleReferenceNode::OnUpdate()
{
	if (GetDefinitionPtr() == 0)
	{
		return;
	}
	SeInstanceParticleSystemNode* const system = static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionParticleReferenceNode*>(m_pDefinition.Get())->m_referenceSystem.Get());
	if (system != 0 && system->m_pSystem != 0 && system->m_pSystem->m_bActive != 0)
	{
		SlRenderer::AddRenderTask(this, &SeInstanceParticleReferenceNode::OnUpdateTask, 0, 0);
	}
}

// The reference's matrix relative to the system it draws (identity without a live system), then the
// render-thread update queued with the new world matrix.
void SeInstanceParticleReferenceNode::OnUpdatedWorldMatrix()
{
	SlSimdMath::StoreIdentity(m_relativeToSystem);
	if (GetDefinitionPtr() != 0)
	{
		SeInstanceParticleSystemNode* const system = static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionParticleReferenceNode*>(m_pDefinition.Get())->m_referenceSystem.Get());
		if (system != 0 && system->GetDefinitionPtr() != 0 &&
			(static_cast<SeDefinitionParticleSystemNode*>(system->m_pDefinition.Get())->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) != 0)
		{
			const SlSimdMath::SlMat inverse = SlSimdMath::Inverse(SlSimdMath::SlMat(system->m_world));
			SlSimdMath::Multiply(inverse, m_world).Store(m_relativeToSystem);
		}
	}
	// not in the original: under the tick loop the display frame sends it (InterpolateRenderFrame)
	if (SeTickRate::g_tickLoop == 0)
	{
		SlRenderer::AddRenderTask(this, &SeInstanceParticleReferenceNode::OnUpdateTask, &m_world, sizeof(m_world));
	}
	g_SeParticleReference_Interpolation.Record(this, &m_world.row[0].X(), SeTickRate::g_simTick, SeTickRate::g_tickLoop);
}

void SeInstanceParticleReferenceNode::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4& world, unsigned int flags)
{
	if (GetDefinitionPtr() == 0)
	{
		return;
	}
	SeInstanceParticleSystemNode* const system = static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionParticleReferenceNode*>(m_pDefinition.Get())->m_referenceSystem.Get());
	if (system == 0 || system->m_pSystem == 0)
	{
		return;
	}
	SeParticleManager* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
	SlMaterial2* const material = manager->m_material.Get();
	if (material == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleReference.cpp", 342);
		SlDebugPrintf(SlDebugLevel_Error, "SeInstanceParticleSystemNode::Draw() No material to draw with");
		return;
	}
	const SlSimdMath::SlMatrix4* matrix = &world;
	if (system->GetDefinitionPtr() == 0
		|| (static_cast<SeDefinitionParticleSystemNode*>(system->m_pDefinition.Get())->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) != 0)
	{
		matrix = &m_relativeToSystem;
	}
	SlModelLibrary::SetWorldMatrix(context, *matrix);
	SeWindowNode* const window = context.m_pWindow;
	bool constantsSet = false;
	if (window == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < system->m_pSystem->m_containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(system->m_pSystem->m_containers.m_ppData[i]);
		if (container == 0)
		{
			continue;
		}
		if (container->m_buffers[g_SlParticle_BufferIndex.Get() ^ 1].m_streams[0] == 0 || container->m_buffers[g_SlParticle_BufferIndex.Get() ^ 1].m_count == 0)
		{
			continue;
		}
		if (!constantsSet)
		{
			SlConstantBuffer* const buffer = material->m_pConstantBuffers[0];
			if (buffer != 0)
			{
				float* const data = buffer->Lock(context);
				if (data != 0)
				{
					SlMatrix4_StoreTransposed(data, context.m_worldView);
					SlMatrix4_StoreTransposed(data + 16, context.m_worldViewProjection);
				}
			}
			material->UnlockConstants(0);
			constantsSet = true;
		}
		SeParticleSystemDrawInfo* const drawInfo = system->GetDrawInfo(context, i);
		if (drawInfo == 0)
		{
			continue;
		}
		SlParticleStyle* const style = container->m_pStyle;
		SeParticleStyleRenderParams* const renderParams = style->m_pRenderParams;
		if (renderParams == 0)
		{
			continue;
		}
		SlResPtr<SlPrimitive> primitive = manager->GetCurrentPrimitive(context);
		if (primitive.Get() == 0)
		{
			continue;
		}
		if (drawInfo->m_vertexCount == -1 && !system->SetRenderVertexData(context, primitive, container, renderParams, drawInfo))
		{
			continue;
		}
		if (drawInfo->m_vertexCount > 0)
		{
			system->SetupParticleDrawInfo(context, window, drawInfo, renderParams);
			system->SetMaterialConstants(context, window, style, renderParams, material, flags, system, m_colourAdd, m_colourMul);
			system->SubmitDraw(context, primitive, material, drawInfo);
		}
	}
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeInstanceParticleReferenceNode::OnCreatedObjectFromFile()
{
	return 1;
}

// resolved when the graph node resolves and the reference's pointers are fixed up
int SeDefinitionParticleReferenceNode::OnPostLoadResolve()
{
	const int resolved = SeGraphNode::OnPostLoadResolve();
	return FixupPointers() & resolved;
}

// the task runs its ref count 0 handler, then forgets its node
SeSceneManagerTask::~SeSceneManagerTask()
{
	SeSceneManagerTask::OnRefCount0();
	m_pNode = 0;
}
