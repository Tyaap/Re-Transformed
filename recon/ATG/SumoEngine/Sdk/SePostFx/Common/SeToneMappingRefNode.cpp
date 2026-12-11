#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeToneMappingRefNode.h"
#include "SeToneMappingRefNode_Attributes.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeCamera.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlSceneManager/Common/SlSceneSSAOTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeApp.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFxManager.h"
#include <new>

// Two global switches of the tone mapping reference (motion blur, SSAO). Each frame the node's parameters
// (m_params) go to the render thread: the window drawn to (the active window) and the current time (the clock
// manager's) are filled in and the task is queued with SlRenderer::AddRenderTask.

int SeToneMappingRefInstanceNode::ms_bEnableMotionBlur = 1;  // 0x00B063C4
unsigned int SeToneMappingRefInstanceNode::ms_bEnableSSAO = 1;  // 0x00B063C8

int SeToneMappingRefInstanceNode::GetEnableMotionBlur()
{
	return ms_bEnableMotionBlur;
}

void SeToneMappingRefInstanceNode::SetSSAOEnable(unsigned int enable)
{
	ms_bEnableSSAO = enable;
}

// the window's tone mapping task: the screen one when the 0x2000 flag is set
SlSceneRef<SlSceneTonalBloomColourGradingTask> SeWindowNode::GetToneMappingTask() const
{
	return (m_flags & 0x2000) != 0 ? m_screenToneMappingTask : m_toneMappingTask;
}

// the colour grading texture node found by name, and its texture kept
int SeToneMappingRefInstanceNode::OnCreatedObjectFromFile()
{
	const char* const name = m_textureName.AsChar();
	SeManagerBase* const manager = SeTextureManager::ms_pSE_RTTI_SINGLETON;
	const SePtr<SeDefinitionTextureNode> found(manager->FindDefinition(FnvHashString(name)));
	if (found.Get() != 0)
	{
		const SePtr<SeNodeBase> node(found);
		m_params.m_colourGradingTexture = node;
		m_params.m_colourGradingResource = found.Get()->GetTexture();
	}
	return 1;
}

// the colour grading texture taken again from its node once that is loaded (its NeedsToBeResolved
// flag clear), as well as the instance node's own resolve
int SeToneMappingRefInstanceNode::OnPostLoadResolve()
{
	int resolved = 0;
	const SeNodeBase* const node = m_params.m_colourGradingTexture.Get();
	if (node != 0 && (node->m_nodeFlags & SeNodeBaseFlag_NeedsToBeResolved) == 0)
	{
		m_params.m_colourGradingResource = static_cast<const SeDefinitionTextureNode*>(node)->GetTexture();
		resolved = 1;
	}
	return static_cast<int>(static_cast<unsigned int>(SeInstanceNode::OnPostLoadResolve()) & resolved);
}

// every window's tone mapping task loses its colour grading texture (the render thread's part of
// deleting the node)
void SeToneMappingRefInstanceNode::OnDeleteToneMap(SlRenderContext& context, void*)
{
	SeWindowManager* const manager = SeWindowManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	SeManagedNodeMap::const_iterator node = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pInstances->begin();
	while (node != SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pInstances->end())
	{
		const SeWindowNode* const window = static_cast<SeWindowNode*>(node->second);
		const SlSceneRef<SlSceneTonalBloomColourGradingTask> task = window->GetToneMappingTask();
		if (task.Get() != 0)
		{
			const SlResPtr<SlTexture> old = task->GetColourGradingTexture(context);
			task->SetColourGradingTexture(context, SlResPtr<SlTexture>());
			task->m_lum = SlColourf<0, 1, 2, 3>(0.0f, 0.0f, 0.0f, 0.0f);
		}
		++node;
	}
	--SeWindowManager::ms_pSE_RTTI_SINGLETON->m_instanceWalks;
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_instanceLock.Unlock();
}

void SeToneMappingRefInstanceNode::OnUpdateToneMapRefParams(SlRenderContext& context, void* data)
{
	SeToneMappingRefParams* const params = static_cast<SeToneMappingRefParams*>(data);
	const SeWindowNode* const window = params->m_pWindow;
	if (window != 0)
	{
		const SlSceneRef<SlSceneTonalBloomColourGradingTask> task = window->GetToneMappingTask();
		if (task.Get() != 0)
		{
			const SeDefinitionTextureNode* const textureNode = static_cast<const SeDefinitionTextureNode*>(params->m_colourGradingTexture.Get());
			if (textureNode != 0 && textureNode->GetTexture().Get() != 0)
			{
				task->SetColourGradingTexture(context, textureNode->GetTexture());
			}
			else
			{
				params->m_colourGrading[3] = 0.0f;
				task->SetColourGradingTexture(context, SlResPtr<SlTexture>());
			}
			task->m_key = params->m_middleGrey;
			task->m_exposure = params->m_bloomScale;
			task->m_brightThreshold = params->m_bloomOffset;
			task->m_brightOffset = params->m_bloomThreshold;
			task->m_bloomSettingA = params->m_bloomSettingA;
			task->m_bloomSettingB = params->m_bloomSettingB;
			task->m_adaptRate = m_params.m_adaptFrameTime * params->m_adaptSpeed;
			task->m_lum = params->m_colourGrading;
			task->m_filter = params->m_filter;
			task->m_curve = params->m_curve;
			task->m_toe = params->m_toe;
			task->m_grade = params->m_grade;
			task->m_colourBalance = params->m_colourBalance;
			task->m_colourOffset = params->m_colourOffset;
			// the camera's range for the occlusion
			const SeInstanceCameraNode* const camera = window->m_pCamera;
			if (camera != 0)
			{
				m_params.m_ssao.m_nearDistance = camera->m_nearPlane;
				m_params.m_ssao.m_farDistance = camera->m_farPlane;
			}
			SlColourf<0, 1, 2, 3> switches = params->m_ssaoSwitches;
			if (ms_bEnableSSAO == 0 || window->m_settings.m_noSsao != 0)
			{
				switches[0] = 0.0f;
			}
			const SlSceneRef<SlSceneSSAOTask> ssao(window->m_ssaoTask);
			if (ssao.Get() != 0)
			{
				ssao->m_settings = params->m_ssao;
				ssao->m_enabled = !(switches[0] < 1.0f) && ssao->m_available[0] != 0;
				ssao->m_blurEnabled = !(switches[1] < 1.0f) && ssao->m_available[1] != 0;
				ssao->m_showOnly = !(switches[2] < 1.0f) && ssao->m_available[0] != 0;
				ssao->m_postBlurGaussEnabled = !(switches[3] < 1.0f) && ssao->m_available[2] != 0;
			}
			SlColourf<0, 1, 2, 3> blur = params->m_motionBlur;
			if (params->m_motionBlurGameUpdate != 0)
			{
				blur[0] = params->m_motionBlurScale[0] * blur[0];
				blur[1] = params->m_motionBlurScale[1] * blur[1];
				blur[2] = params->m_motionBlurScale[2] * blur[2];
			}
			const bool motionBlur = params->m_motionBlurEnabled != 0 && ms_bEnableMotionBlur != 0
				&& SeApp::ms_pSingleton->m_settings.m_motionBlur != 0 && window->m_settings.m_noMotionBlur == 0;
			task->m_motionBlurParams = blur;
			task->m_motionBlur = motionBlur;
		}
	}
	params->m_pWindow = 0;
}

// the texture let go and every window's colour grading taken away on the render thread
int SeToneMappingRefInstanceNode::OnScheduledForDeletion()
{
	m_params.m_colourGradingTexture = static_cast<SeNodeBase*>(0);
	m_params.m_colourGradingResource = SlResPtr<SlTexture>();
	SlRenderer::AddRenderTask(this, &SeToneMappingRefInstanceNode::OnDeleteToneMap, 0, 0);
	return SeInstanceNode::OnScheduledForDeletion();
}

// 0x00536700 folded on PC with HUD::DisplayListNode::OnCreate
int SeToneMappingRefInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return SeInstanceNode::OnCreate();
}

void SeToneMappingRefInstanceNode::OnRender()
{
	m_params.m_pWindow = SeWindowManager::ms_pActiveWindow;
	m_params.m_adaptFrameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
	if (SeTickRate::g_uncapped != 0)
	{
		// Not from the original game: each render moves the adapted luminance by the fraction
		// m_adaptFrameTime * m_adaptSpeed of the way. Rendering more often than the tick, each render
		// takes the share of the tick's fraction that its real time is of the tick (the fraction rule,
		// 1 - (1 - r)^n), so the eye adapts as fast as it did at 60 fps. A paused clock (no time)
		// adapts nothing, as before.
		const float tick = m_params.m_adaptFrameTime;
		const float speed = m_params.m_adaptSpeed;
		if (tick > 0.0f && speed > 0.0f)
		{
			const float fraction = SeTickRate::Fraction(tick * speed, SeTickRate::g_renderDt / tick);
			m_params.m_adaptFrameTime = fraction / speed;
		}
	}
	SlRenderer::AddRenderTask(this, &SeToneMappingRefInstanceNode::OnUpdateToneMapRefParams, &m_params, sizeof(m_params));
}

// creates the instance node under the given name, or else under the definition's own name
// ("NoName" when it has none) with its timestamp, and fills it in from the definition
SePtr<SeInstanceNode> SeToneMappingRefDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeToneMappingRefInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeToneMappingRefInstanceNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable
	return SePtr<SeInstanceNode>(instance.Get());
}
