#include "SeCore/Common/SeRTTI.h"
#include "GameEffectScreenPortal.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include <map>
#include <stdlib.h>
#include <math.h>
#include "SlRender/Common/SlTexture.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SeCore/Common/SeNodeBase_ExtraData.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlCore/Common/SlStringT.h"
#include "SeRender/Common/SeWindow.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "GameEffectScreenSplash.h"
#include "GameEffectScreenFade.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "World.h"
#include "SeCore/Common/SePtrBase.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <new>

class SeMenu;
class SlSceneManager;

// The portal's drawing (render thread): Render draws the portal quad into the task's target and viewport with the node's
// material. SetMaterial binds the shared portal material (the render helpers) with the definition's texture and the given
// one, and fills its constants: the definition's scale and the node's rotation (x, y, z), the definition's colours (the
// last scaled) and the rest of its constants. OnUpdate (shown, with a definition texture on, the game not paused unless
// stepping): the rotation angle advances by the definition's speed (turns a second) and its sine / cosine go to the render
// side with the alpha (20 bytes); a portal without alpha restarts its angle and is hidden on the render side (the shared
// hide task).

namespace
{
	const float kMinAlpha = 1.1920929e-07f;

	const unsigned int kPortalTextureSlots = 8;

	// not in the original: the portals' alpha rates (ScreenPortal_SetAlphaRate; main thread)
	std::map<const ScreenPortalSgNode*, float> g_ScreenPortal_AlphaRates;
}

// One texture of the definition (the object unused): the same body as the splash definition's.
void ScreenPortalDefNode::FindTextureByHash(unsigned int nameHash, unsigned int nodeHash, SePtr<SeDefinitionTextureNode>& node, SlResPtr<SlTexture>& texture)
{
	const unsigned int typeHash = SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4;
	SePtr<SeDefinitionTextureNode> found = SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(nameHash);
	if (found.Get() == 0 && nodeHash != 0)
	{
		found = static_cast<SeDefinitionTextureNode*>(SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(nodeHash).Get());
	}
	if (found.Get() != 0)
	{
		node = found;
		texture = found->GetTexture();
	}
	else if (nameHash != 0)
	{
		const SlResPtr<SlTexture> resource = SlResourceDatabase::FindResourceByHash<SlTexture>(nameHash, typeHash, 1);
		if (resource.Get() != 0)
		{
			node = static_cast<SeDefinitionTextureNode*>(0);
			texture = resource;
		}
	}
}

// A portal node's reset clears its two clocks.
int ScreenPortalSgNode::OnReset()
{
	m_params.m_alpha = 0.0f;
	m_params.m_angle = 0.0f;
	return 1;
}

// on the render thread: takes the frame's parameters and shows the portal's tasks
void ScreenPortalSgNode::UpdateEnableTask(SlRenderContext&, void* data)
{
	const ScreenPortalUpdate* const update = static_cast<const ScreenPortalUpdate*>(data);
	m_renderParams = update->m_params;
	ScreenPortalRenderTask* const task = m_renderTask.Get();
	task->m_renderAlphaRate = update->m_alphaRate;
	task->m_enabled = 1;
	task->m_pSecondPass->m_enabled = 1;
}

// on the render thread: hides the portal's tasks (the splash node queues the same body)
void ScreenPortalSgNode::DisableTask(SlRenderContext&, void*)
{
	ScreenPortalRenderTask* const task = m_renderTask.Get();
	task->m_enabled = 0;
	task->m_pSecondPass->m_enabled = 0;
}

int ScreenPortalSgNode::OnCreatedObjectFromFile()
{
	return 1;
}

void ScreenPortalSgNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00687920 folded into ScreenSplashSgNode::OnCreate on PC (identical code)
int ScreenPortalSgNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

void ScreenPortal_SetAlphaRate(const ScreenPortalSgNode* node, float rate)
{
	if (rate != 0.0f)
	{
		g_ScreenPortal_AlphaRates[node] = rate;
	}
	else
	{
		g_ScreenPortal_AlphaRates.erase(node);
	}
}

// 0x006899D0 folded into ScreenSplashSgNode::OnScheduledForDeletion on PC (identical code)
int ScreenPortalSgNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &ScreenPortalSgNode::OnDeleteTask, 0, 0);
	m_window = static_cast<SeWindowNode*>(0);
	g_ScreenPortal_AlphaRates.erase(this);  // not in the original
	return SeInstanceNode::OnScheduledForDeletion();
}

void ScreenPortalSgNode::SetMaterial(SlRenderContext& context, const void* texture)
{
	ScreenSplashManager* const splash = ScreenSplashManager::ms_pSE_RTTI_SINGLETON;
	const ScreenPortalDefNode* const definition = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 ? static_cast<const ScreenPortalDefNode*>(m_pDefinition.Get()) : 0;
	splash->m_portalMaterial->SetTexture(context, 0, &definition->m_normalTexture);
	splash->m_portalMaterial->SetTexture(context, 1, texture);
	float* const c = splash->m_portalMaterial->LockConstants(context, 0);
	// not in the original: uncapped, the rotation and the alpha at the frame's time (the update turns it by the
	// definition's speed, the teleport fades the alpha at its rate); SART_NOSPLASHFRAME=1 draws the update's
	static const int noFrame = getenv("SART_NOSPLASHFRAME") != 0 && getenv("SART_NOSPLASHFRAME")[0] == '1' ? 1 : 0;
	float alpha = m_renderParams.m_alpha;
	float sine = m_renderParams.m_sine;
	float cosine = m_renderParams.m_cosine;
	const ScreenPortalRenderTask* const task = m_renderTask.Get();
	if (SeTickRate::g_uncapped != 0 && noFrame == 0 && task != 0)
	{
		float offset = SeTickRate::g_renderAhead - SeTickRate::g_renderBehind;
		offset = offset < -0.034f ? -0.034f : (offset > 0.034f ? 0.034f : offset);
		const float angle = m_renderParams.m_angle + offset * kTwoPi * definition->m_fRotationSpeed;
		sine = sinf(angle);
		cosine = cosf(angle);
		alpha += task->m_renderAlphaRate * offset;
		alpha = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
		++SeTickRate::g_statScreenFrames;
	}
	c[0] = definition->m_fRefractionScale * alpha;
	c[1] = definition->m_fUVStretch;
	c[2] = sine;
	c[3] = cosine;
	c[4] = definition->m_tintColour[0];
	c[5] = definition->m_tintColour[1];
	c[6] = definition->m_tintColour[2];
	c[7] = definition->m_tintColour[3] * alpha;
	c[8] = definition->m_fCentreFadeAlphaMin;
	c[9] = definition->m_fCentreFadeAlphaMax;
	c[10] = definition->m_fCentreFadeDistMin;
	c[11] = definition->m_fCentreFadeDistMax;
	c[12] = definition->m_fVerticalFadeAlphaMin;
	c[13] = definition->m_fVerticalFadeAlphaMax;
	c[14] = definition->m_fVerticalFadeDistMin;
	c[15] = definition->m_fVerticalFadeDistMax;
	splash->m_portalMaterial->UnlockConstants(0);
	splash->m_portalMaterial->Set(context, 0, 0);
}

void ScreenPortalRenderTask::Render(SlRenderContext& context, const void* texture)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	m_pOwner->SetMaterial(context, texture);
	m_pQuad->Draw(context);
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_portalMaterial->Unset(context);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

void ScreenPortalDefNode::StoreOrRestoreHashes(unsigned int store)
{
	static const unsigned int s_attributeHash = SlStringIdHash<28>::Calc("m_uNormalTextureNodeHash_0_", kFnvOffsetBasis);
	static const unsigned int s_restoreHash = SlStringIdHash<35>::Calc("m_uNormalTextureNodeHash_0_Restore", kFnvOffsetBasis);
	SeAttribute* const root = &GetSE_RTTIPtr()->m_attributes;
	SeAttribute* attribute = root;
	if (root->m_name.GetHash() != s_attributeHash)
	{
		unsigned int i = 0;
		for (;;)
		{
			if (i >= root->m_children.GetSize())
			{
				return;
			}
			attribute = root->FindChildByHash(s_attributeHash, root->m_children[i]);
			if (attribute != 0)
			{
				break;
			}
			++i;
		}
	}
	if (attribute != 0)
	{
		attribute->SetAttributePointer(this);
		SeExtraData* const extra = GetExtraData(s_restoreHash, store);
		if (extra != 0)
		{
			unsigned int* const saved = static_cast<unsigned int*>(extra->m_pValue.Get());
			unsigned int* const value = static_cast<unsigned int*>(attribute->m_pValue);
			if (store != 0)
			{
				*saved = *value;
			}
			else
			{
				*value = *saved;
			}
		}
	}
}

SeOnGameResult ScreenPortalDefNode::OnGameStart(unsigned int restart)
{
	if (restart == 0 && SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		StoreOrRestoreHashes(1);
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

ScreenPortalSgNode::ScreenPortalSgNode()
{
	m_params.m_sine = 0;
	m_params.m_cosine = 0;
	m_params.m_unknown10 = 0;
	m_params.m_alpha = 0.0f;
	m_params.m_angle = 0.0f;
}

SE_RTTI* ScreenPortalSgNode::GetSE_RTTI() const
{
	return &ScreenPortalSgNode::m_SE_RTTI;
}

SE_RTTI* ScreenPortalSgNode::GetSE_RTTIPtr() const
{
	return &ScreenPortalSgNode::m_SE_RTTI;
}

int ScreenPortalSgNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ScreenPortalSgNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ScreenPortalSgNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* ScreenPortalSgNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int ScreenSplashSgNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// The portal definition: one normal map texture node (by pointer and by name hash) with its
// texture, and the effect's tuning (the member names are the attribute names OnRegisterAttributes
// registers).
ScreenPortalDefNode::ScreenPortalDefNode()
{
	m_fRefractionScale = 0.5f;
	m_uNormalTextureNodeHash = 0;
	m_fUVStretch = 0.75f;
	m_fRotationSpeed = 0.2f;
	m_fCentreFadeAlphaMin = 0.1f;
	m_fCentreFadeAlphaMax = 1.0f;
	m_fCentreFadeDistMin = 0.25f;
	m_fCentreFadeDistMax = 1.0f;
	m_fVerticalFadeAlphaMax = 1.0f;
	m_fVerticalFadeAlphaMin = 0.1f;
	m_fVerticalFadeDistMin = 0.0f;
	m_fVerticalFadeDistMax = 1.0f;
	m_tintColour[0] = 1.0f;
	m_tintColour[1] = 0.0f;
	m_tintColour[2] = 1.0f;
	m_tintColour[3] = 1.0f;
}

ScreenPortalDefNode::~ScreenPortalDefNode()
{
}

SE_RTTI* ScreenPortalDefNode::GetSE_RTTI() const
{
	return &ScreenPortalDefNode::m_SE_RTTI;
}

SE_RTTI* ScreenPortalDefNode::GetSE_RTTIPtr() const
{
	return &ScreenPortalDefNode::m_SE_RTTI;
}

int ScreenPortalDefNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ScreenPortalDefNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ScreenPortalDefNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* ScreenPortalDefNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SePtr<SeInstanceNode> ScreenPortalDefNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<ScreenPortalSgNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<ScreenPortalSgNode>(this, ownName,
			m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

void ScreenPortalDefNode::ScheduleForDeleteTask(SlRenderContext& context, void*)
{
	// the portal material's textures cleared, the normal texture node released (SeNodeBase.inl: the
	// reference cleared first, the node destroyed when its count reaches zero) and the texture let go
	for (unsigned int slot = 0; static_cast<int>(slot) < static_cast<int>(kPortalTextureSlots); ++slot)
	{
		const SlResPtr<SlTexture> none;
		ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_portalMaterial->SetTexture(context, slot, &none);
	}
	m_normalTextureNode = 0;
	m_normalTexture = SlResPtr<SlTexture>();
}

void ScreenPortalSgNode::OnUpdate()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const ScreenPortalDefNode* const definition = static_cast<const ScreenPortalDefNode*>(m_pDefinition.Get());
	if (definition == 0 || definition->m_normalTexture.Get() == 0 || m_renderTask.Get() == 0)
	{
		return;
	}
	if (SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode != 0 && SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested != 1)
	{
		return;
	}
	const float dt = GetLocalTimeStep();
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && m_pDefinition != 0 &&
		m_params.m_alpha > kMinAlpha)
	{
		m_params.m_angle = dt * kTwoPi * definition->m_fRotationSpeed + m_params.m_angle;
		m_params.m_sine = sinf(m_params.m_angle);
		m_params.m_cosine = cosf(m_params.m_angle);
		// not in the original: the alpha's rate goes along, for the frame's time (SetMaterial)
		ScreenPortalUpdate update;
		update.m_params = m_params;
		const std::map<const ScreenPortalSgNode*, float>::const_iterator rate = g_ScreenPortal_AlphaRates.find(this);
		update.m_alphaRate = rate != g_ScreenPortal_AlphaRates.end() ? rate->second : 0.0f;
		SlRenderer::AddRenderTask(this, &ScreenPortalSgNode::UpdateEnableTask, &update, sizeof(update));
		return;
	}
	m_params.m_angle = 0.0f;
	SlRenderer::AddRenderTask(this, &ScreenPortalSgNode::DisableTask, 0, 0);
}

// the members: the window, then the render task
ScreenPortalSgNode::~ScreenPortalSgNode()
{
}

ScreenPortalRenderTask::ScreenPortalRenderTask()
{
	m_name = "ScreenPortalRender";
	m_renderAlphaRate = 0.0f;  // not in the original
}

// the members, in reverse order
ScreenPortalRenderTask::~ScreenPortalRenderTask()
{
}

int ScreenPortalRenderTask::Id() const
{
	return ScreenPortalRenderTask::ClassId();
}

int ScreenPortalRenderTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(ScreenPortalRenderTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

// 0x00655BE0 folded on PC with ScreenSplashRenderTask::Init
void ScreenPortalRenderTask::Init(SlRenderContext& context, ScreenPortalSgNode* owner, const SePtr<SeWindowNode>& window)
{
	typedef SlSceneRef<SlSceneTask> SceneTaskRef;
	m_pOwner = owner;
	m_pQuad = CreateScreenQuad(context);
	m_pNode = window;
	m_pSecondPass = SlSecondPassTask_Create();
	m_pSecondPass->m_name = m_name.AsChar();
	m_pSecondPass->SetTask(context, SceneTaskRef(this));
	m_pSecondPass->m_enabled = 0;
	if ((m_pNode->m_flags & 0x2000) != 0)
	{
		m_toneMappingTask = m_pNode->GetToneMappingTask();
		m_pNode->AddDeferredRenderTaskBefore(context, SceneTaskRef(this), SceneTaskRef(m_toneMappingTask));
		m_pNode->AddDeferredRenderTaskAfter(context, SceneTaskRef(m_pSecondPass), SceneTaskRef(m_toneMappingTask));
	}
}

void ScreenPortalRenderTask::Destroy(SlRenderContext& context)
{
	if ((m_pNode->m_flags & 0x2000) != 0)
	{
		{
			const SlSceneRef<SlSceneTask> self(this);
			m_pNode->RemoveDeferredRenderTask(context, self);
		}
		const SlSceneRef<SlSceneTask> secondPass(m_pSecondPass);
		m_pNode->RemoveDeferredRenderTask(context, secondPass);
	}
	m_pQuad = SlResPtr<SlPrimitive>();
	m_pOwner = 0;
	m_pNode = static_cast<SeWindowNode*>(0);
	m_toneMappingTask = SlSceneRef<SlSceneTonalBloomColourGradingTask>();
	m_pSecondPass = SlSceneRef<SlSecondPassTask>();
}

SlSceneRef<ScreenPortalRenderTask> ScreenPortalRenderTask_Create()
{
	// (the original's 0x120 bytes, and the frame time state after them)
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(ScreenPortalRenderTask), 16);
	return SlSceneRef<ScreenPortalRenderTask>(new (memory) ScreenPortalRenderTask());
}

// The normal map texture node's name hash is noted (zero without a node) and its texture taken.
void ScreenPortalDefNode::UpdateTextureNodeHashes()
{
	if (m_normalTextureNode.Get() == 0)
	{
		m_uNormalTextureNodeHash = 0;
		return;
	}
	const char* name = m_normalTextureNode->GetName();
	unsigned int hash = kFnvOffsetBasis;
	for (; *name != 0; ++name)
	{
		hash = hash * kFnvPrime ^ static_cast<unsigned int>(static_cast<int>(*name));
	}
	m_uNormalTextureNodeHash = hash;
	m_normalTexture = m_normalTextureNode->GetTexture();
}

// The portal definition's render tasks, queued with SlRenderer::QueueTask, which
// takes the address of the member function.
int ScreenPortalDefNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &ScreenPortalDefNode::ScheduleForDeleteTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

// The normal map texture, when there is none yet: from the texture node hash, or (with the default
// asked for) the default portal texture's node or resource.
void ScreenPortalDefNode::InitialiseTextures(unsigned int useDefault)
{
	const unsigned int typeHash = SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4;
	const unsigned int defaultHash = SlStringIdHash<67>::Calc("assets/default/genericfx/sourceimages/screentwirl_norm.tga.texture", kFnvOffsetBasis);
	if (m_normalTexture.Get() == 0)
	{
		FindTextureByHash(m_uNormalTextureNodeHash, useDefault != 0 ? defaultHash : 0, m_normalTextureNode, m_normalTexture);
		if (m_normalTexture.Get() == 0 && useDefault != 0)
		{
			const SlResPtr<SlTexture> found = SlResourceDatabase::FindResourceByHash<SlTexture>(defaultHash, typeHash, 1);
			m_normalTexture = SlResPtr<SlTexture>(found.Get());
		}
	}
}

void ScreenPortalSgNode::OnDeleteTask(SlRenderContext& context, void*)
{
	if (m_renderTask.Get() != 0)
	{
		m_renderTask->Destroy(context);
		m_renderTask = SlSceneRef<ScreenPortalRenderTask>();
	}
}

// render-thread task: the portal render task is made, disabled, and initialised
// with the node and its definition.
void ScreenPortalSgNode::CreateTasks(SlRenderContext& context, void*)
{
	m_renderTask = ScreenPortalRenderTask_Create();
	m_renderTask->m_enabled = 0;
	m_renderTask->Init(context, this, m_window);
}

void ScreenPortalRenderTask::Process(SlRenderContext&, SlSceneManager*)
{
	SlResPtr<SlTexture>& windowTexture = m_pNode->m_targets[6];
	m_renderTarget.m_colour[0].m_texture = m_toneMappingTask->m_output;
	m_renderTarget.m_colour[0].m_flags |= 3;
	SlViewport& viewport = m_toneMappingTask->m_viewport;
	m_viewport = viewport;
	SlViewport_SetFromTexture(&windowTexture, &viewport);
	m_toneMappingTask->m_output = windowTexture;
}

void ScreenPortalRenderTask::Process2(SlRenderContext& context, SlSceneManager*)
{
	Render(context, &m_toneMappingTask->m_output);
	SlResPtr<SlTexture>& target = m_renderTarget.m_colour[0].m_texture;
	m_toneMappingTask->m_output = target;
	target = SlResPtr<SlTexture>();
	const SlViewport* const saved = &m_viewport;
	m_toneMappingTask->m_viewport = *saved;
}

void ScreenPortalDefNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/water1.bmp";
	attributes->AddChild("---Refraction---", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("NormalMapTexture", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_normalTextureNode, 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("refractionScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRefractionScale, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("UVStretch", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fUVStretch, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("RotationSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRotationSpeed, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("-", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeAlphaMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeAlphaMin, 1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeAlphaMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeAlphaMax, 1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeDistMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeDistMin, 1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeDistMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeDistMax, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeAlphaMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeAlphaMin, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeAlphaMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeAlphaMax, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeDistMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeDistMin, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeDistMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeDistMax, 1, -1, -1, 0);
	attributes->AddChild("---ScreenTint---", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("TintColour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_tintColour, 1, -1, -1, 0);
	attributes->AddChild("m_uNormalTextureNodeHash_0_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uNormalTextureNodeHash, 1, -1, -1, 0);
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uNormalTextureNodeHash_0_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
	}
}

void ScreenPortalDefNode::OnGameStopTask(SlRenderContext& context, void*)
{
	// the portal material's textures cleared, the normal texture node released (SeNodeBase.inl: the
	// reference cleared first, the node destroyed when its count reaches zero) and the texture let go
	for (unsigned int slot = 0; static_cast<int>(slot) < static_cast<int>(kPortalTextureSlots); ++slot)
	{
		const SlResPtr<SlTexture> none;
		ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_portalMaterial->SetTexture(context, slot, &none);
	}
	m_normalTextureNode = 0;
	m_normalTexture = SlResPtr<SlTexture>();
	StoreOrRestoreHashes(0);
	if (m_normalTexture.Get() == 0)
	{
		FindTextureByHash(m_uNormalTextureNodeHash, 0, m_normalTextureNode, m_normalTexture);
	}
}

int ScreenPortalDefNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	if ((SeApp::ms_pSingleton->m_appFlags & 4) != 0)
	{
		if (m_normalTexture.Get() == 0)
		{
			FindTextureByHash(m_uNormalTextureNodeHash, 0, m_normalTextureNode, m_normalTexture);
		}
		UpdateTextureNodeHashes();
	}
	return 1;
}

// a full stop (type 0) clears the portals on the render thread
SeOnGameResult ScreenPortalDefNode::OnGameStop(unsigned int stopType)
{
	if (stopType == 0)
	{
		SlRenderer::AddRenderTask(this, &ScreenPortalDefNode::OnGameStopTask, 0, 0);
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

void ScreenPortalSgNode::SetViewPort(unsigned int viewport)
{
	m_window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportWindow(viewport);
	if (m_window.Get() != 0)
	{
		SlRenderer::AddRenderTask(this, &ScreenPortalSgNode::CreateTasks, 0, 0);
	}
}
