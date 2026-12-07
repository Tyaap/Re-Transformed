// An avatar (a Mii style character model): its frame counter and its world matrix. The scene
// changes are handed to the render thread as tasks on the avatar. Its scene manager task draws it.
// The PC queues the tasks through its own copy of the task queue (SlRenderer::QueueTask).
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SumoAvatarInstance.h"

#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>

#include "SeRender/Common/SeWindow.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlSceneManager/Common/SlSceneEntity.h"

#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"

void SumoAvatarInstance::OnUpdate()
{
	++m_frameCounter;
}

void SumoAvatarInstance::OnRemovedFromGraph()
{
	SlRenderer::AddRenderTask(this, &SumoAvatarInstance::OnRemoveFromSceneManagerTask, 0, 0);
}

void SumoAvatarInstance::OnAddedToGraph()
{
	SlRenderer::AddRenderTask(this, &SumoAvatarInstance::OnAddToSceneManagerTask, 0, 0);
}

void SumoAvatarInstance::OnUpdatedWorldMatrix()
{
	SlRenderer::AddRenderTask(this, &SumoAvatarInstance::OnUpdatedWorldMatrixTask,
		&m_world, sizeof(m_world));
}

int SumoAvatarInstance::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SumoAvatarInstance::DeleteTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

SumoAvatarInstance::SumoAvatarInstance()
	: m_colour(1.0f, 1.0f, 1.0f, 1.0f),
	m_hidden(0),
	m_renderFlags(1),
	m_frameCounter(0),
	m_platform(this)
{
}

SumoAvatarInstance::~SumoAvatarInstance()
{
}

// a new task in a counted reference
SlSceneRef<SumoAvatarSceneManagerTask> SumoAvatarSceneManagerTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SumoAvatarSceneManagerTask), 0x10);
	return SlSceneRef<SumoAvatarSceneManagerTask>(new (memory) SumoAvatarSceneManagerTask());
}

// The avatar's task: its scene object drawn on the avatar's windows and passes
int SumoAvatarInstance::OnCreateObjects()
{
	{
		const SlSceneRef<SumoAvatarSceneManagerTask> created = SumoAvatarSceneManagerTask_Create();
		m_task = SlSceneRef<SumoAvatarSceneManagerTask>(created);
	}
	m_task->m_pAvatar = this;
	m_task->SetWindowMask(0x10000FFF);
	m_task->SetDrawFlags(0x4000003F);
	m_task->SetLayerMask(0);
	m_task->SetRenderMask(0x3F000);
	m_task->m_passFlags = m_renderFlags;
	return 1;
}

// Render thread: the references go with the avatar
void SumoAvatarInstance::DeleteTask(SlRenderContext&, void*)
{
	m_task = SlSceneRef<SumoAvatarSceneManagerTask>();
	m_node = static_cast<SeNodeBase*>(0);
}

// Render thread: into the scene manager with a sphere around everything an avatar may do
void SumoAvatarInstance::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & 2) != 0)
	{
		return;
	}
	static const __m128 kBoundingSphere = { 0.0f, 0.0f, 0.0f, 1000.0f };
	SlSimdMath::SlVec(kBoundingSphere).Store(m_task->m_boundingSphere);
	m_task->UpdateCullSphere();
	SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(m_task));
	m_graphFlags |= 2;
}

// Render thread: and out of it
void SumoAvatarInstance::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & 2) == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_task));
	m_graphFlags &= 0xFFFFFFFD;
}

// OnCreate marks the avatar (flag 0x20000), clears the updated flag (0x2000) and creates the
// instance node. The scene task's class id is allocated on first use; processing the task renders
// the avatar with the task's world matrix.
int SumoAvatarInstance::OnCreate()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

int SumoAvatarSceneManagerTask::Id() const
{
	return SumoAvatarSceneManagerTask::ClassId();
}

void SumoAvatarSceneManagerTask::Process(SlRenderContext& context, unsigned int pass, unsigned int, unsigned int flags)
{
	if (m_pAvatar != 0)
	{
		m_pAvatar->OnSceneManagerAvatar_Task(context, m_matrix, pass, flags);
	}
}

// OnUpdatedWorldMatrixTask (render thread): the avatar's task takes the new world matrix, updates
// its sphere and gets the render flags (a hidden avatar draws in layer 0x10 only).
void SumoAvatarInstance::OnUpdatedWorldMatrixTask(SlRenderContext&, void* data)
{
	if (m_task.Get() != 0)
	{
		const SlSimdMath::SlMatrix4& world = *static_cast<const SlSimdMath::SlMatrix4*>(data);
		SlSimdMath::SlMatrix4& matrix = m_task->m_matrix;
		matrix.row[0] = world.row[0];
		matrix.row[1] = world.row[1];
		matrix.row[2] = world.row[2];
		matrix.row[3] = world.row[3];
		m_task->UpdateCullSphere();
		unsigned int flags = m_renderFlags;
		if (m_hidden != 0)
		{
			flags = (flags & 0xFFFFFFFC) | 0x10;
		}
		m_task->m_passFlags = flags;
	}
}

// Is: the task's own class id (its Id, inlined), then the scene entity's, then the scene object's
// Is.
int SumoAvatarSceneManagerTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SumoAvatarSceneManagerTask::Id()))
	{
		return 1;
	}
	if (id == static_cast<unsigned int>(SlSceneEntity::ClassId()))
	{
		return 1;
	}
	return SlSceneObject::Is(id) != 0;
}

// The avatar task lets go of its avatar; the scene entity part has nothing left to do (its
// destructor is an empty body).
SumoAvatarSceneManagerTask::~SumoAvatarSceneManagerTask()
{
	m_pAvatar = 0;
}

SE_RTTI* SumoAvatarInstance::GetSE_RTTI() const
{
	return &SumoAvatarInstance::m_SE_RTTI;
}

SE_RTTI* SumoAvatarInstance::GetSE_RTTIPtr() const
{
	return &SumoAvatarInstance::m_SE_RTTI;
}

void SumoAvatarInstance::OnSceneManagerAvatar_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int, unsigned int)
{
}

int SumoAvatarInstance::OnCreatedObjectFromFile()
{
	return 1;
}
