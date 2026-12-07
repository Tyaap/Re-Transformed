#include "Libraries/Race/Source/GameEffectScreenFade.h"

#include "SeCore/Common/SeRTTI.h"

#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitive.h"
#include "Libraries/Race/Source/GameEffectScreenSplash.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

#include "SlSceneManager/Common/SlSceneCopyRenderTargetTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/Race/Source/MiniMapInstance.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "SeRender/Common/SeWindow_Tasks_Create.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;
class SlSceneManager;

namespace
{
	const float kMinAlpha = 1.1920929e-07f;

	const float kMinFadeAlpha = 1.1920929e-07f;         // FLT_EPSILON

	typedef SlSceneRef<ScreenFadeRenderTask > FadeTaskRef;
	typedef SlSceneRef<SlSceneTask > SceneTaskRef;
}

SlSceneRef<ScreenFadeRenderTask > ScreenFadeRenderTask_Create();       // 0x0065A560

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at, when set, GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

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

// the definition node's constructor: SeDefinitionNode's, then this class's vtable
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
	m_alpha = *reinterpret_cast<const float*>(&data);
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
void ASNInstanceScreenFadeNode::SetTasksEnabled(SlRenderContext&, void* enable)
{
	m_fadeTask->m_enabled = reinterpret_cast<int>(enable);
	m_copyTask->m_enabled = reinterpret_cast<int>(enable);
}

void ScreenFadeRenderTask::Draw(SlRenderContext& context, ASNInstanceScreenFadeNode* node)
{
	if (m_alpha < kMinAlpha || context.m_pWindow == 0)
	{
		return;
	}
	if ((node->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || node->m_pDefinition == 0)
	{
		return;
	}
	ScreenSplashManager* const manager = ScreenSplashManager::ms_pSE_RTTI_SINGLETON;
	SlConstantBuffer* constants = manager->m_fadeMaterial.Get()->m_pConstantBuffers[0];
	float* const colour = constants != 0 ? constants->Lock(context) : 0;
	SlSimdMath::SlVector4 value;
	SlSimdMath::SlVec(1.0f, 0.0f, 1.0f, m_alpha).Store(value);
	*reinterpret_cast<SlSimdMath::SlVector4*>(colour) = value;
	constants = manager->m_fadeMaterial.Get()->m_pConstantBuffers[0];
	if (constants != 0)
	{
		constants->m_locked = 0;
	}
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
	m_alpha = 1.0f;
	m_name = "ScreenFadeRender";
}

ScreenFadeRenderTask::~ScreenFadeRenderTask()
{
	m_quad.Reset();
}

// Class ids of the render / scene tasks: allocated on first use from the global counter
// into a function-local static (a guard bit and the id). Is compares an id with
// the class's own and then with its base's (inlined).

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
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

SePtr<SeInstanceNode > ASNDefinitionScreenFadeNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<ASNInstanceScreenFadeNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<ASNInstanceScreenFadeNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode >(instance.Get());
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
			SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::SetTasksEnabled, reinterpret_cast<const void*>(1), 0);
			return;
		}
	}
	SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::SetTasksEnabled, 0, 0);
}

void ScreenFadeRenderTask::Init(SlRenderContext& context, ASNInstanceScreenFadeNode* node)
{
	m_pNode = node;
	m_quad = CreateScreenQuad(context);
}

SlSceneRef<ScreenFadeRenderTask > ScreenFadeRenderTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(ScreenFadeRenderTask), 0x10);
	return FadeTaskRef(new (memory) ScreenFadeRenderTask());
}

// The fade node's deletion task, queued with SlRenderer::QueueTask, which takes the
// address of the member function.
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
	m_fadeTask->m_modelMask = 4;
	m_fadeTask->m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>(window->m_targets[3]);
	m_fadeTask->m_renderTarget.m_depth = window->GetDepthTexture(context);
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
	const SceneTaskRef before = (window->m_flags & 0x2000) != 0 ? window->m_screenFlareBeforeTask : window->m_flareBeforeTask;
	m_taskHandle = window->AddDeferredRenderTaskBefore(context, SceneTaskRef(m_fadeTask), before);
}

// 0x00659910: forwards to SeDefinitionNode::OnScheduledForDeletion (0x00565E50)
int ASNDefinitionScreenFadeNode::OnScheduledForDeletion()
{
	return this->::SeDefinitionNode::OnScheduledForDeletion();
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
	// the alpha travels as the argument word itself (no argument block)
	SlRenderer::AddRenderTask(m_fadeTask.Get(), &ScreenFadeRenderTask::SetFadeValue,
		*reinterpret_cast<const void* const*>(&m_alpha), 0);
}

// queued by OnCreate
void ASNInstanceScreenFadeNode::CreateTasks(SlRenderContext& context, void* data)
{
	m_fadeTask = ScreenFadeRenderTask_Create();
	m_fadeTask->Init(context, this);
	m_fadeTask->m_enabled = 0;
	AddFadeTask(context, data);
}

// the tasks are made on the render thread (CreateTasks)
int ASNInstanceScreenFadeNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	SlRenderer::AddRenderTask(this, &ASNInstanceScreenFadeNode::CreateTasks, 0, 0);
	return SeInstanceNode::OnCreate();
}

// 0x0069E110: forwards to SeDefinitionNode::OnDelete (0x00565DA0)
void ASNDefinitionScreenFadeNode::OnDelete()
{
	this->::SeDefinitionNode::OnDelete();
}
