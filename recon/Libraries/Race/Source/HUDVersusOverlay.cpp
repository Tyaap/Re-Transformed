// The run-time class information accessors of the node classes above: GetManager returns the manager the class' SE_RTTI block
// points at, when set, GetManagerListVisible and Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI
// returns the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.
#include "SeCore/Common/SeRTTI.h"
#include "ToolSceneManager.h"
#include "HUDOverlayDisplayListNode.h"
#include <new>
#include <stdio.h>
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "HUDOverlay.h"
#include "HUDVersusOverlayScene.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ResourceManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SePtrBase.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/SeSumoTool/SumoToolEm/SiffRenderer.h"
#include "World.h"
#include "HUDManager.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	int HUDOverlayDisplayListNode::GetManagerListVisible()
	{
		return HUD::HUDOverlayDisplayListNode::m_SE_RTTI.m_managerListVisible;
	}

	unsigned int HUDOverlayDisplayListNode::GetMetaFileSerialise() const
	{
		return HUD::HUDOverlayDisplayListNode::m_SE_RTTI.m_metaFileSerialise;
	}

	void HUDOverlayDisplayListNode::SetMetaFileSerialise(unsigned int serialise)
	{
		HUD::HUDOverlayDisplayListNode::m_SE_RTTI.m_metaFileSerialise = serialise;
	}

	SeManagerBase* HUDOverlayDisplayListNode::GetManager() const
	{
		SeManagerBase** const handle = HUD::HUDOverlayDisplayListNode::m_SE_RTTI.m_ppManager;
		if (handle != 0 && *handle != 0)
		{
			return *handle;
		}
		return 0;
	}

	HUDOverlayDisplayListNode::~HUDOverlayDisplayListNode()
	{
	}

	HUDOverlayDisplayListNode::HUDOverlayDisplayListNode()
	{
		m_renderList = 0;
		m_windowMask = 0;
	}
}

ResourceManager* g_pResourceManager;                               // 0x00BD0CF4
HUD::HUDOverlay* HUD::HUDOverlay::m_Instance;                      // 0x00BC72C8
extern const char* g_HUDOverlay_Screens = "VERSUS_OVERLAY_SCREENS";         // 0x00B639B8 "VERSUS_OVERLAY_SCREENS"
extern const char* g_HUDOverlay_Screen2P[2] = { "VERSUS_OVERLAY_SCREEN_2P_P1", "VERSUS_OVERLAY_SCREEN_2P_P2" };                                // 0x00B639BC "VERSUS_OVERLAY_SCREEN_2P_P1", "..._P2"
extern const char* g_HUDOverlay_Screen4P[4] = { "VERSUS_OVERLAY_SCREEN_4P_P1", "VERSUS_OVERLAY_SCREEN_4P_P2", "VERSUS_OVERLAY_SCREEN_4P_P3", "VERSUS_OVERLAY_SCREEN_4P_P4" };                                // 0x00B639C4 "VERSUS_OVERLAY_SCREEN_4P_P1" .. "_P4"
namespace HUD
{
	const char* OverlaySetup = "ui\\frontend\\versus_overlay_screen\\versus_overlay_screen";                               // 0x00B639D4 "ui/frontend/versus_overlay_scre..."
}

namespace
{
	const unsigned int kOverlay_MaxScenes = 5;
	const float kResultHoldTime = 3.0f;
}

namespace HUD
{
	HUDOverlay::HUDOverlay()
	{
		m_setUp = 0;
		m_count = 0;
		for (unsigned int i = 0; i < kOverlay_MaxScenes; ++i)
		{
			m_scenes[i] = 0;
		}
	}

	HUDOverlay::~HUDOverlay()
	{
		Destroy();
	}

	void HUDOverlay::Destroy()
	{
		if (m_setUp == 0)
		{
			return;
		}
		for (unsigned int i = 0; i < kOverlay_MaxScenes; ++i)
		{
			delete m_scenes[i];
			m_scenes[i] = 0;
		}
		m_count = 0;
		m_setUp = 0;
	}

	void HUDOverlay::Update(float time)
	{
		for (int i = 0; i < m_count; ++i)
		{
			HUD::HUDVersusOverlayScene* const scene = m_scenes[i];
			const int state = scene->m_state;
			if (state == HUD::HUDVersusOverlayScene::kState_WaitSetup)
			{
				if (m_setUp != 0)
				{
					// the name's temporary is freed before the test; the scene is read again after the call
					const bool loaded = g_pResourceManager->IsLoading(SlStringT<char>(OverlaySetup)) == 0;
					if (loaded && m_scenes[i] != 0)
					{
						m_scenes[i]->m_state = HUD::HUDVersusOverlayScene::kState_CreateScene;
					}
				}
			}
			else if (state != HUD::HUDVersusOverlayScene::kState_Idle)
			{
				scene->Update(time);
			}
		}
	}

// the display list node leaves the graph and the scene's render list, the scene is killed
	HUDVersusOverlayScene::~HUDVersusOverlayScene()
	{
		HUD::HUDOverlayDisplayListNode* const node = m_node.Get();
		if (node != 0)
		{
			node->RemoveFromGraph(1);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RemoveRenderList(node->m_renderList);
		}
		const unsigned int scene = Hash(m_pName);
		if (ToolSceneManager()->IsSceneCreated(scene))
		{
			ToolSceneManager()->KillScene(scene);
		}
	}

	void HUDVersusOverlayScene::Update(float time)
	{
		switch (m_state)
		{
		case kState_CreateScene:
		{
			const unsigned int scene = Hash(m_pName);
			if (!ToolSceneManager()->IsSceneCreated(scene))
			{
				m_node = SeCreateNode<HUD::HUDOverlayDisplayListNode>();
				m_node->CreateDisplayList("HUD::HUDOverlayDisplayListNode_", m_index + 1);
				if (ToolSceneManager()->CreateScene(scene, true, m_node->m_renderList) == 0)
				{
					break;
				}
			}
			m_state = kState_Idle;
			break;
		}
		case kState_Idle:
			break;
		case kState_ShowResult:
		{
			char object[256];
			sprintf(object, "%s\\RESULT", m_pName);
			if (ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("KEYFRAME_0"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true) == 0)
			{
				m_state = kState_HideResult;
			}
			else
			{
				m_state = kState_HoldResult;
				m_timer = 0.0f;
			}
			break;
		}
		case kState_HoldResult:
		{
			char object[256];
			sprintf(object, "%s\\RESULT", m_pName);
			if (ToolSceneManager()->IsObjectAnimFinished(Hash(object)))
			{
				m_timer = m_timer + time;
				if (m_timer > kResultHoldTime)
				{
					m_state = kState_HideResult;
				}
			}
			break;
		}
		case kState_HideResult:
			{
				char object[256];
				sprintf(object, "%s\\RESULT", m_pName);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("KEYFRAME_1"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
			}
			m_state = kState_Idle;
			break;
		default:
			break;
		}
	}

// Setup: once, with the HUD's viewport count as the scene count, the overlay's resources are loaded (type 4) unless already there
// and a scene record (0x18 bytes) is made per viewport, named for the screen layout. OnRender draws the node's render list into the
// windows of its mask (its mask against the active window's).
	void HUDOverlay::Setup()
	{
		if (m_setUp != 0)
		{
			return;
		}
		const int count = static_cast<int>(RaceHandler::m_pWorld->m_pHUDManager->m_numInstances);
		m_count = count;
		if (count == 0)
		{
			return;
		}
		bool loaded;
		{
			const SlStringT<char> resource(OverlaySetup);
			loaded = g_pResourceManager->GetResource(resource) != 0;
		}
		if (!loaded)
		{
			const SlStringT<char> resource(OverlaySetup);
			g_pResourceManager->LoadResource(resource, ::eResourceType_SumoTool, true);
		}
		m_setUp = 1;
		if (m_count == 0)
		{
			return;
		}
		for (int i = 0; i < m_count; ++i)
		{
			HUD::HUDVersusOverlayScene*& scene = m_scenes[i];
			if (scene == 0)
			{
				scene = new HUD::HUDVersusOverlayScene();
			}
			scene->m_index = static_cast<unsigned int>(i);
		}
		switch (m_count)
		{
		case 1:
			m_scenes[0]->m_pName = g_HUDOverlay_Screens;
			break;
		case 2:
			m_scenes[0]->m_pName = g_HUDOverlay_Screen2P[0];
			m_scenes[1]->m_pName = g_HUDOverlay_Screen2P[1];
			break;
		case 4:
			m_scenes[3]->m_pName = g_HUDOverlay_Screen4P[3];
			// fall through
		case 3:
			m_scenes[0]->m_pName = g_HUDOverlay_Screen4P[0];
			m_scenes[1]->m_pName = g_HUDOverlay_Screen4P[1];
			m_scenes[2]->m_pName = g_HUDOverlay_Screen4P[2];
			break;
		default:
			break;
		}
	}

	void HUDOverlayDisplayListNode::OnRender()
	{
		if ((m_windowMask & SeWindowManager::ms_pActiveWindow->m_renderMask) == 0)
		{
			return;
		}
		SiffRenderer::BeginFrame(0, false);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderList(m_renderList, true, true);
	}

// CreateDisplayList: the render list is the hash of "<name><index>", the node is named "<name>_<index>_<hash>", the list is added to
// the SumoTool scenes (no offset; the last flag set unless the display mode is 1), the node draws in the window of that index and
// goes under the scene root.

	void HUDOverlayDisplayListNode::CreateDisplayList(const char* name, unsigned int index)
	{
		SlStringT<char> text;
		text.Sprintf("%s%u", name, index);
		const unsigned int list = Hash(text.AsChar());
		m_renderList = list;
		text.Sprintf("%s_%u_%u", name, index, list);
		SetUidName(text.AsChar(), 1);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->AddRenderList(m_renderList, 0.0f, 0.0f, false, g_SlDisplay_isWidescreen != 1);
		m_windowMask = 1u << index;
		const SePtr<SeGraphNode> self(this);
		static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->AddChildTail(self);
	}

	SE_RTTI* HUDOverlayDisplayListNode::GetSE_RTTI() const
	{
		return &HUD::HUDOverlayDisplayListNode::m_SE_RTTI;
	}

	SE_RTTI* HUDOverlayDisplayListNode::GetSE_RTTIPtr() const
	{
		return &HUD::HUDOverlayDisplayListNode::m_SE_RTTI;
	}
}
