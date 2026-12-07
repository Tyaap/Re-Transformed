#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/SeSumoTool/SumoToolEm/SiffRenderer.h"
#include "SumoToolRenderNode.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include <new>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"

class SeMenu;

// The display is 16:9. A new render list is added with its last flag set unless
// this is 1.

SeManagerBase* SumoToolRenderNode::GetManager() const
{
	SeManagerBase* const* const managerHandle =
		m_SE_RTTI.m_ppManager;
	if (managerHandle != 0 && *managerHandle != 0)
	{
		return *managerHandle;
	}
	return 0;
}

int SumoToolRenderNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SumoToolRenderNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SumoToolRenderNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SumoToolRenderNode::~SumoToolRenderNode()
{
}

void SumoToolRenderNode::SetCloneRenderList(unsigned int renderList)
{
	m_cloneRenderListId = renderList;
}

void SumoToolRenderNode::OnDelete()
{
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RemoveRenderList(m_renderListId);
}

void SumoToolRenderNode::OnRender()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		SiffRenderer::BeginFrame(0, false);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->m_node.Get()->RenderFader(::eFaderOptions_Under2D);

		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderList(m_renderListId, true, true);

		if (m_list != 0)
		{
			const unsigned int cloneRenderList = m_cloneRenderListId;
			if (cloneRenderList == 0)
			{
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderBGScenes();
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderScenes();
			}
			else
			{
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderList(cloneRenderList, true, true);
			}
		}

		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->m_node.Get()->RenderFader(::eFaderOptions_OverEverything);
	}
}

// Switches this node to another render list: removes the one it had (if the scene manager still knows
// it) and adds the new one unless it already exists.
void SumoToolRenderNode::SetRenderList(unsigned int renderList)
{
	const unsigned int oldRenderList = m_renderListId;
	if (oldRenderList != 0)
	{
		SceneManager* const scenes = ToolSceneManager();
		if ((oldRenderList == 0 ? &scenes->m_defaultLists : scenes->m_renderLists.Find(oldRenderList)) != 0)
		{
			ToolSceneManager()->RemoveRenderList(m_renderListId);
		}
	}

	SceneManager* const scenes = ToolSceneManager();
	if ((renderList == 0 ? &scenes->m_defaultLists : scenes->m_renderLists.Find(renderList)) == 0)
	{
		const bool flag = g_SlDisplay_isWidescreen != 1;
		ToolSceneManager()->AddRenderList(renderList, 0.0f, 0.0f, false, flag);
	}

	m_renderListId = renderList;
}

SE_RTTI* SumoToolRenderNode::GetSE_RTTI() const
{
	return &SumoToolRenderNode::m_SE_RTTI;
}

SE_RTTI* SumoToolRenderNode::GetSE_RTTIPtr() const
{
	return &SumoToolRenderNode::m_SE_RTTI;
}

void SumoToolRenderNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00536700 folded on PC with HUD::DisplayListNode::OnCreate
int SumoToolRenderNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return SeInstanceNode::OnCreate();
}

// 0x00697C60 folded on PC with HUD::DisplayListNode::OnCreatedObjectFromFile
int SumoToolRenderNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return 1;
}
