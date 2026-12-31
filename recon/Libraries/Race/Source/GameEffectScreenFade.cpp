#include "GameEffectScreenFade.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitive.h"
#include "GameEffectScreenSplash.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneCopyRenderTargetTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "MiniMapInstance.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "SeRender/Common/SeWindow_Tasks_Create.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include <float.h>

class SeMenu;
class SlSceneManager;

SlSceneRef<ScreenFadeRenderTask> ScreenFadeRenderTask_Create();  // 0x0065A560

namespace
{
	const float kMinAlpha = FLT_EPSILON;

	const float kMinFadeAlpha = FLT_EPSILON;         // FLT_EPSILON

	typedef SlSceneRef<ScreenFadeRenderTask> FadeTaskRef;
	typedef SlSceneRef<SlSceneTask> SceneTaskRef;
}

void ASNDefinitionScreenFadeNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/water1.bmp";
}

void ASNInstanceScreenFadeNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/water1.bmp";
}

ASNDefinitionScreenFadeNode::ASNDefinitionScreenFadeNode()
{
}

SE_RTTI* ASNDefinitionScreenFadeNode::GetSE_RTTI() const
{
	return &ASNDefinitionScreenFadeNode::m_SE_RTTI;
}

SE_RTTI* ASNDefinitionScreenFadeNode::GetSE_RTTIPtr() const
{
	return &ASNDefinitionScreenFadeNode::m_SE_RTTI;
}

int ASNDefinitionScreenFadeNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ASNDefinitionScreenFadeNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ASNDefinitionScreenFadeNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

ASNDefinitionScreenFadeNode::~ASNDefinitionScreenFadeNode()
{
}

// the fade value travels as the task's data word itself
void ScreenFadeRenderTask::SetFadeValue(SlRenderContext&, void* data)
{
	m_fadeValue = *reinterpret_cast<const float*>(&data);
}

SeManagerBase* ASNDefinitionScreenFadeNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// queued by OnRender: the fade only draws in its own viewport, with a visible alpha
void ASNInstanceScreenFadeNode::EnableRenderTask(SlRenderContext&, void* enable)
{
	m_fadeTask->m_enabled = static_cast<int>(reinterpret_cast<size_t>(enable));
	m_copyTask->m_enabled = static_cast<int>(reinterpret_cast<size_t>(enable));
}

void ScreenFadeRenderTask::Draw(SlRenderContext& context, ASNInstanceScreenFadeNode* node)
{
	if (m_fadeValue < kMinAlpha || context.m_pWindow == 0)
	{
		return;
	}
	if ((node->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || node->m_pDefinition == 0)
	{
		return;
	}
	ScreenSplashManager* const manager = ScreenSplashManager::ms_pSE_RTTI_SINGLETON;
	float* const colour = manager->m_fadeMaterial.Get()->LockConstants(context, 0);
	SlSimdMath::SlVec(1.0f, 0.0f, 1.0f, m_fadeValue).Store(colour);
	manager->m_fadeMaterial.Get()->UnlockConstants(0);
	manager->m_fadeMaterial.Get()->Set(context, 0, 0);
	m_quad->Draw(context);
	manager->m_fadeMaterial.Get()->Unset(context);
}

ASNInstanceScreenFadeNode::ASNInstanceScreenFadeNode()
{
	m_viewport = 0;
	m_active = false;
	m_alpha = 0.0f;
	m_unknown90 = 0;
	m_fadeTask = SlSceneRef<ScreenFadeRenderTask>();
	m_taskHandle = 0;
}

SE_RTTI* ASNInstanceScreenFadeNode::GetSE_RTTI() const
{
	return &ASNInstanceScreenFadeNode::m_SE_RTTI;
}

SE_RTTI* ASNInstanceScreenFadeNode::GetSE_RTTIPtr() const
{
	return &ASNInstanceScreenFadeNode::m_SE_RTTI;
}

int ASNInstanceScreenFadeNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ASNInstanceScreenFadeNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ASNInstanceScreenFadeNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* ASNInstanceScreenFadeNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int ASNInstanceScreenFadeNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}

void ScreenFadeRenderTask::Process(SlRenderContext& context, SlSceneManager*)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	Draw(context, m_pNode);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

ASNInstanceScreenFadeNode::~ASNInstanceScreenFadeNode()
{
}

ScreenFadeRenderTask::ScreenFadeRenderTask()
{
	m_pNode = 0;
	m_fadeValue = 1.0f;
	m_name = "ScreenFadeRender";
}

ScreenFadeRenderTask::~ScreenFadeRenderTask()
{
	m_quad.Reset();
}

// Class ids of the render / scene tasks: allocated on first use from the global counter
// into a function-local static (a guard bit and the id). Is compares an id with
// the class's own and then with its base's.
int ScreenFadeRenderTask::Id() const
{
	return ScreenFadeRenderTask::ClassId();
}

int ScreenFadeRenderTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(ScreenFadeRenderTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

SePtr<SeInstanceNode> ASNDefinitionScreenFadeNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<ASNInstanceScreenFadeNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<ASNInstanceScreenFadeNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// queued by OnScheduledForDeletion: both tasks leave the main window and are released
void ASNInstanceScreenFadeNode::OnDeleteTask(SlRenderContext& context, void*)
{
	if (m_copyTask.Get() != 0)
	{
		SeWindowNode* const window = SeWindowManager::GetDefaultWindow().Get();
		const SceneTaskRef reference(m_copyTask.Get());
		window->RemoveDeferredRenderTask(context, reference);
	}
	if (m_fadeTask.Get() != 0)
	{
		SeWindowNode* const window = SeWindowManager::GetDefaultWindow().Get();
		const SceneTaskRef reference(m_fadeTask.Get());
		window->RemoveDeferredRenderTask(context, reference);
	}
	m_fadeTask = FadeTaskRef();
	m_copyTask = SlSceneRef<SlSceneCopyRenderTargetTask>();
}

void ASNInstanceScreenFadeNode::OnRender()
{
	if (m_active && m_fadeTask.Get() != 0 && m_taskHandle != 0)
	{
		const bool ownViewport = FindViewPortCam(SeWindowManager::ms_pActiveWindow->m_pCamera) == m_viewport;
		if (!IsMultiViewPort() && ownViewport && m_alpha > kMinFadeAlpha)
		{
			SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::EnableRenderTask, reinterpret_cast<const void*>(1), 0);
			return;
		}
	}
	SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::EnableRenderTask, 0, 0);
}

void ScreenFadeRenderTask::InitialiseTask(SlRenderContext& context, ASNInstanceScreenFadeNode* node)
{
	m_pNode = node;
	m_quad = CreateScreenQuad(context);
}

SlSceneRef<ScreenFadeRenderTask> ScreenFadeRenderTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(ScreenFadeRenderTask), 16);
	return FadeTaskRef(new (memory) ScreenFadeRenderTask());
}

// Queues OnDeleteTask on the render thread.
int ASNInstanceScreenFadeNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::OnDeleteTask, 0, 0);
	return SeInstanceNode::OnScheduledForDeletion();
}

// On the main render window, once: the copy of the window's targets is made (if it is not there yet) and
// goes after the window's last task; the fade draws into the same target over its whole size and goes
// before the task the lens flares go before (the screen's, when the window has one).
void ASNInstanceScreenFadeNode::AddFadeTask(SlRenderContext& context, void*)
{
	SeWindowNode* const window = SeWindowManager::GetDefaultWindow().Get();
	if (m_taskHandle != 0 || window == 0)
	{
		return;
	}
	if (m_copyTask.Get() == 0)
	{
		m_copyTask = SeWindow_CreateCopyRenderTargetTask();
		m_copyTask->Init(context, window->m_targets[3], window->m_targets[4]);
		window->AddDeferredRenderTaskAfter(context, m_copyTask, window->GetLastTask());
		m_copyTask->m_enabled = 0;
	}
	if (m_copyTask.Get() == 0)
	{
		return;
	}
	m_fadeTask->m_modelMask = SlScenePass_Translucent;
	m_fadeTask->m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>(window->m_targets[3]);
	m_fadeTask->m_renderTarget.m_depth = window->GetDepthTexture(context);
	// not in the original: the scene's own depth when the scene is larger than the screen
	if (window->m_targets[1].Get() != 0 && m_fadeTask->m_renderTarget.m_depth->m_width < window->m_targets[3]->m_width)
	{
		m_fadeTask->m_renderTarget.m_depth = window->m_targets[1];
	}
	const unsigned int width = window->m_targets[3]->m_width;
	const unsigned int height = window->m_targets[3]->m_height;
	SlViewport& viewport = m_fadeTask->m_viewport;
	viewport.m_x = 0;
	viewport.m_y = 0;
	viewport.m_width = static_cast<unsigned short>(width);
	viewport.m_height = static_cast<unsigned short>(height);
	viewport.m_scissorX = 0;
	viewport.m_scissorY = 0;
	viewport.m_scissorWidth = static_cast<unsigned short>(width);
	viewport.m_scissorHeight = static_cast<unsigned short>(height);
	const SceneTaskRef before = window->m_bRenderDeferred != 0 ? window->m_screenFlareBeforeTask : window->m_flareBeforeTask;
	m_taskHandle = window->AddDeferredRenderTaskBefore(context, SceneTaskRef(m_fadeTask), before);
}

int ASNDefinitionScreenFadeNode::OnScheduledForDeletion()
{
	return SeDefinitionNode::OnScheduledForDeletion();
}

int ASNInstanceScreenFadeNode::OnReset()
{
	return 1;
}

// once active, the fade task is added (once) and fed the alpha every frame
void ASNInstanceScreenFadeNode::OnUpdate()
{
	if (!m_active)
	{
		if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && m_pDefinition != 0)
		{
			m_active = true;
		}
		return;
	}
	if (m_taskHandle == 0)
	{
		SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::AddFadeTask, 0, 0);
	}
	// the alpha travels as the argument word itself (no argument block). Not in the original: the fade task is read on
	// the render thread (FeedFadeValue), not here: it is made there (CreateFadeRenderTask, queued by OnCreate), and an update
	// soon after the node's creation (above 60 Hz, SeTickRate, the updates come sooner) found it not made yet
	// and queued its value for no task.
	SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::FeedFadeValue,
		*reinterpret_cast<const void* const*>(&m_alpha), 0);
}

void ASNInstanceScreenFadeNode::FeedFadeValue(SlRenderContext& context, void* data)
{
	if (m_fadeTask.Get() != 0)
	{
		m_fadeTask->SetFadeValue(context, data);
	}
}

// queued by OnCreate
void ASNInstanceScreenFadeNode::CreateFadeRenderTask(SlRenderContext& context, void* data)
{
	m_fadeTask = ScreenFadeRenderTask_Create();
	m_fadeTask->InitialiseTask(context, this);
	m_fadeTask->m_enabled = 0;
	AddFadeTask(context, data);
}

// the tasks are made on the render thread (CreateFadeRenderTask)
int ASNInstanceScreenFadeNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::CreateFadeRenderTask, 0, 0);
	return SeInstanceNode::OnCreate();
}

void ASNDefinitionScreenFadeNode::OnDelete()
{
	SeDefinitionNode::OnDelete();
}
