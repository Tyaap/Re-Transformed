#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeFSAANode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeApp.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SeFSAAParameters.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include <new>

class SeMenu;

SeManagerBase* SeFSAADefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeFSAADefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeFSAADefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeFSAADefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeFSAAInstanceNode::GetSE_RTTI() const
{
	return &SeFSAAInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeFSAAInstanceNode::GetSE_RTTIPtr() const
{
	return &SeFSAAInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeFSAAInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeFSAAInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeFSAAInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeFSAAInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeFSAAInstanceNode::OnAddedToGraph()
{
	m_params.m_enabled = 1;
}

int SeFSAAInstanceNode::OnScheduledForDeletion()
{
	return SeInstanceNode::OnScheduledForDeletion();
}

SE_RTTI* SeFSAADefinitionNode::GetSE_RTTI() const
{
	return &SeFSAADefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeFSAADefinitionNode::GetSE_RTTIPtr() const
{
	return &SeFSAADefinitionNode::m_SE_RTTI;
}

int SeFSAAInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x0052AE90 folded on PC with SeFSAAInstanceNode::OnAddedToGraph
void SeFSAAInstanceNode::OnActivateRender()
{
	m_params.m_enabled = 1;
}

// 0x00536700 folded on PC with HUD::DisplayListNode::OnCreate
int SeFSAAInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return SeInstanceNode::OnCreate();
}

// 0x00536900 folded on PC with SeFSAAInstanceNode::OnRemovedFromGraph
void SeFSAAInstanceNode::OnDeactivateRender()
{
	m_params.m_enabled = 0;
	SlRenderer::AddRenderTask(this, &SeFSAAInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}

// the anti-aliasing parameters cleared (called by the node's constructor)
SeFSAAParameters::SeFSAAParameters()
{
	m_pWindow = 0;
	m_sampleQuality = 0;
	m_fSAASharpnessId = 0;
	m_fSAASharpnessScale = 0.0f;
	m_fSAAModel = 0;
	m_enabled = 0;
}

void SeFSAADefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

void SeFSAAInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("FSAA_Model", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_params.m_fSAAModel, 1, -1, -1, 0);
	attributes->AddChild("FSAA_SharpnessId", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_params.m_fSAASharpnessId, 1, -1, -1, 0);
	attributes->AddChild("FSAA_SharpnessScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_fSAASharpnessScale, 1, -1, -1, 0);
}

// The node's parameters go to the render thread each frame: the task is
// queued with SlRenderer::AddRenderTask, which takes the address of the member function.
// The first word of the parameters is the window drawn to: the active one.
// The render thread's part: the window's tone mapping task takes the parameters (the FXAA
// sharpness, the subpixel amount, the version) and FXAA is on when the node is and the application
// allows it; the window is then forgotten.
void SeFSAAInstanceNode::OnUpdateForSceneManagerTask(SlRenderContext&, void* data)
{
	SeFSAAParameters* const params = static_cast<SeFSAAParameters*>(data);
	if (params->m_pWindow == 0)
	{
		return;
	}
	{
		const SlSceneRef<SlSceneTonalBloomColourGradingTask> task = params->m_pWindow->GetToneMappingTask();
		if (task.Get() != 0)
		{
			task->m_fxaaOn = params->m_enabled != 0 && SeApp::ms_pSingleton->m_settings.m_antiAliasing != 0;
			task->m_fxaaSubpixel = params->m_fSAASharpnessScale;
			task->m_fxaaVersion = params->m_fSAAModel;
			task->m_fxaaSharpness = params->m_fSAASharpnessId;
		}
	}
	if (params->m_pWindow != 0)
	{
		params->m_pWindow = 0;
	}
}

// creates the instance node under the given name, or else under the definition's own name
// ("NoName" when it has none) with its uid as the timestamp, and fills it in from the definition
SePtr<SeInstanceNode> SeFSAADefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeFSAAInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeFSAAInstanceNode>(this, ownName, m_uid);
	}
	SeFSAADefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

void SeFSAAInstanceNode::OnRender()
{
	if (m_params.m_pWindow != SeWindowManager::ms_pActiveWindow)
	{
		m_params.m_pWindow = SeWindowManager::ms_pActiveWindow;
	}
	SlRenderer::AddRenderTask(this, &SeFSAAInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}

// the anti-aliasing stops and the render thread is told, with the parameters
void SeFSAAInstanceNode::OnRemovedFromGraph()
{
	m_params.m_enabled = 0;
	SlRenderer::AddRenderTask(this, &SeFSAAInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}
