#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"

#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cWorldTourSelectEvent.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "AnnouncerShoutHashes.h"

#include "cWorldTourChapterSelect.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "cProgressUnlockHelpers.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "cTouchAreaList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include <new>
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "cUnlockPopupHelper.h"
#include "cLicence.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "cFrontEndScene.h"
#include "SeCore/Common/SeClockManager.h"
#include "cASNProfile.h"
#include "WTBaseNodeInfo.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "cMouseMenuHelper.h"
#include "cOptionsCredits.h"
#include "cWarpGate.h"
#include "cWorldTourEventDetailsAndDiffSelect.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The event selection grid of a world tour chapter (scene EVENT_SELECT_NEW). The selected node per
// chapter is the static m_uiSelectedEvent; a chapter's nodes are 0xBC bytes each (the node type hash,
// the event record whose track hash is part of that record).
// The information panel of the highlighted node.
// ---- entering and leaving the screen -------------------------------------------------------------
// ---- construction, the island assets and the touch areas ------------------------------------------
// The padlock's animator ("se_animator_unlock_padlock" in the scene) is put back: locked, it
// plays "idle" then holds at the start of "padlockunlock"; unlocked, it plays "padlockunlock"
// and then loops "idle". Both go through the padlock's held stream.

// ---- the grid of the chapter ---------------------------------------------------------------------

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera and lighting), its parts triggered on, waiting for them, the earned stars counted up, the announcer.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Open = 1,
		kPreStep_Opening = 2,
		kPreStep_CountStars = 3,
		kPreStep_Done = 4
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input; the fruit machine set up, spinning, played off; the movie.
	enum
	{
		kStep_Input = 0,
		kStep_FruitMachine = 10,
		kStep_FruitMachineSpin = 11,
		kStep_FruitMachineClosing = 12,
		kStep_Movie = 15
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	unsigned int gTrophys[6] = { 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F }; // 0x00B96DF8
	unsigned int gDefaultTrophyMaterials[18] = {
		0x4Eu, 2u, 0x4Fu, 0x52u, 0xAu, 0x9Cu, 0x54u, 0x12u,
		0x55u, 0x58u, 0x1Au, 0x9Cu, 0x5Au, 0x22u, 0x9Cu, 0x5Cu,
		0x2Au, 0x9Cu
	};        // 0x00B96E10  (3 per island, 0x9C = none)
	unsigned int gTrophyMaterials[18] = {
		0x50u, 0u, 0x51u, 0x53u, 8u, 0x9Cu, 0x56u, 0x10u,
		0x57u, 0x59u, 0x18u, 0x9Cu, 0x5Bu, 0x20u, 0x9Cu, 0x5Du,
		0x28u, 0x9Cu
	};            // 0x00B96E58

	const unsigned int kCharacterIsland = 0x35;
}

unsigned int cWorldTourSelectEvent::m_uiSelectedEvent[10] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF }; // 0x00B96EA0

// ---- the per-frame update ------------------------------------------------------------------------
bool cWorldTourSelectEvent::m_bReturnToWorldTourSelectEvent;                // 0x00C4E616

bool cWorldTourSelectEvent::m_bResetAssets;                                 // 0x00C4E614

::c3dManager::ObjectAnimation g_cWorldTourSelectEvent_PadlockAnimation; // 0x00C4E658

// ---- the 3D unlock animations ------------------------------------------------------------------
unsigned int g_cWorldTourSelectEvent_UnlockAnimationNode;                    // 0x00C4E610

bool cWorldTourSelectEvent::m_bGoToChapterSelect;                           // 0x00C4E615

// the island asset of the selected node (direction 9) or of its neighbour in a direction
int cWorldTourSelectEvent::GetIslandLocator(int direction)
{
	WTBaseNodeInfo* node = &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
	if (direction != 9)
	{
		node = &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[node->m_links[direction]];
	}
	if (node->m_islandType == Hash("Event"))
	{
		if (node->m_pEvent == 0)
		{
			return ::c3dManager::kNoAsset;
		}
		return cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByLocation(node->m_pEvent->m_location);
	}
	if (node->m_islandType == Hash("Casino"))
	{
		return 0x33;
	}
	if (node->m_islandType == Hash("Gate"))
	{
		return 0x34;
	}
	if (node->m_islandType == Hash("ModPack") || node->m_islandType == Hash("LevelUp"))
	{
		unsigned int texture;
		if (cWorldTourChapterSelect::m_uiSelectedChapter == 5)
		{
			texture = node->m_endNode == 0 ? 0x24 : 0x25;
		}
		else
		{
			texture = cWorldTourChapterSelect::m_uiSelectedChapter + 0x1F;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x36, 0x9B, 4, texture);
		return 0x36;
	}
	if (node->m_islandType == Hash("Character"))
	{
		const RacerInfo* const racer = GameDatabase::GetRacer(node->m_content);
		if (racer != 0)
		{
			const unsigned int racerAsset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(racer->m_pDisplayName);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x35, 0x9A, 4, racerAsset - 0x13);
		}
		return 0x35;
	}
	if (node->m_islandType != Hash("WarpGate"))
	{
		return ::c3dManager::kNoAsset;
	}
	if (node->m_gridCodes[WTBaseNodeInfo::kLink_Left] != WTBaseNodeInfo::kLink_None)
	{
		return cWorldTourChapterSelect::m_uiSelectedChapter + 0x1B;
	}
	return cWorldTourChapterSelect::m_uiSelectedChapter + 0x19;
}

// the island asset of the node at an index
int cWorldTourSelectEvent::GetAbsoluteIslandLocator(unsigned int index)
{
	WTBaseNodeInfo* const node = &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[index];
	if (node->m_islandType == Hash("Event"))
	{
		if (node->m_pEvent == 0)
		{
			return ::c3dManager::kNoAsset;
		}
		return cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByLocation(node->m_pEvent->m_location);
	}
	if (node->m_islandType == Hash("Casino"))
	{
		return 0x33;
	}
	if (node->m_islandType == Hash("Gate"))
	{
		return 0x34;
	}
	if (node->m_islandType == Hash("ModPack") || node->m_islandType == Hash("LevelUp"))
	{
		unsigned int texture;
		if (cWorldTourChapterSelect::m_uiSelectedChapter == 5)
		{
			texture = node->m_endNode == 0 ? 0x24 : 0x25;
		}
		else
		{
			texture = cWorldTourChapterSelect::m_uiSelectedChapter + 0x1F;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x36, 0x9B, 4, texture);
		return 0x36;
	}
	if (node->m_islandType == Hash("Character"))
	{
		const RacerInfo* const racer = GameDatabase::GetRacer(node->m_content);
		if (racer != 0)
		{
			const unsigned int racerAsset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(racer->m_pDisplayName);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x35, 0x9A, 4, racerAsset - 0x13);
		}
		return 0x35;
	}
	if (node->m_islandType != Hash("WarpGate"))
	{
		return ::c3dManager::kNoAsset;
	}
	if (node->m_gridCodes[WTBaseNodeInfo::kLink_Left] != WTBaseNodeInfo::kLink_None)
	{
		return cWorldTourChapterSelect::m_uiSelectedChapter + 0x1B;
	}
	return cWorldTourChapterSelect::m_uiSelectedChapter + 0x19;
}

// after a node that is no event: unlocks what comes next in the world tour and shows the unlocks
void cWorldTourSelectEvent::CheckFurtherIslandUnlock()
{
	unsigned int node[0x2F];
	memcpy(node, &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]], sizeof(node));
	if (node[1] == Hash("Event"))
	{
		return;
	}
	::cProgressUnlockHelpers::UnlockNextWorldTourItems(true, false, false);
	cUnlockPopupHelper::m_FromScreenHash = Hash("cWorldTourSelectEvent");
	if (::cProgressUnlockHelpers::GetNumberOfFrontendUnlocks() != 0)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cUnlockPopupHelper", new ::cUnlockPopupHelper(), 0x37);
	}
}

// shows the selected event's game series logo, or takes the logo away for a node that is no event
void cWorldTourSelectEvent::HighlightIslandInfo()
{
	const unsigned int chapter = cWorldTourChapterSelect::m_uiSelectedChapter;
	const WTChapterInfo* const chapterInfo = GameDatabase::m_pWTChapterInfo[chapter];
	const unsigned int eventHash = Hash("Event");
	SceneManager* scenes;
	unsigned int end;
	const char* startName;
	if (chapterInfo->m_nodes[m_uiSelectedEvent[chapter]].m_islandType == eventHash)
	{
		const WTEventInfo* const event =
			chapterInfo->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_pEvent;
		if (event == 0)
		{
			return;
		}
		const TrackInfo* const track = GameDatabase::GetTrack(event->m_location);
		if (track == 0)
		{
			return;
		}
		ToolSceneManager()->SetNewTexture(Hash("EVENT_SELECT_NEW\\IP_LOGO"), track->m_wTEventSelectLogoHash);
		scenes = ToolSceneManager();
		end = Hash("ON_END");
		startName = "ON_START";
	}
	else
	{
		scenes = ToolSceneManager();
		end = Hash("OFF_END");
		startName = "OFF_START";
	}
	const unsigned int start = Hash(startName);
	scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\IP_LOGO_GROUP"), start, end, PLAYBACK_LINEAR, true);
}

void cWorldTourSelectEvent::Update2dMove()
{
	if (m_moveFinished != 0)
	{
		return;
	}
	m_time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_time;
	CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
	if ((m_twoStages == 0 && m_time >= m_firstTime) || (m_twoStages != 0 && m_time >= m_secondTime && m_secondStage != 0))
	{
		state->m_x = m_targetX;
		state->m_y = m_targetY;
		m_moveFinished = 1;
	}
	else if (m_twoStages == 0)
	{
		// a straight slide: the rest of the way over the rest of the time
		m_stepX = (state->m_x - m_targetX) / (m_firstTime / m_time);
		m_stepY = (state->m_y - m_targetY) / (m_firstTime / m_time);
		state->m_x = state->m_x - m_stepX;
		state->m_y = state->m_y - m_stepY;
	}
	else
	{
		m_stepX = (state->m_x - m_targetX) / (m_firstTime / m_time);
		m_stepY = (state->m_y - m_targetY) / (m_firstTime / m_time);
		if (m_time < m_firstTime && m_secondStage == 0)
		{
			// the first stage: along the direction
			if (m_direction == WTBaseNodeInfo::kLink_Up || m_direction == WTBaseNodeInfo::kLink_Down)
			{
				state->m_y = state->m_y - m_stepY;
			}
			else
			{
				state->m_x = state->m_x - m_stepX;
			}
		}
		else
		{
			// the second stage: across the direction
			if (m_secondStage == 0)
			{
				m_secondStage = 1;
				m_time = 0.0f;
			}
			m_stepX = (state->m_x - m_targetX) / (m_secondTime / m_time);
			m_stepY = (state->m_y - m_targetY) / (m_secondTime / m_time);
			if (m_direction == WTBaseNodeInfo::kLink_Up || m_direction == WTBaseNodeInfo::kLink_Down)
			{
				state->m_x = state->m_x - m_stepX;
			}
			else
			{
				state->m_y = state->m_y - m_stepY;
			}
		}
	}
	{
		CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
		entry->UpdateRenderProperties();
	}
}

void cWorldTourSelectEvent::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	SceneManager* scenes = ToolSceneManager();
	scenes->KillScene(Hash("EVENT_SELECT_NEW"));
	scenes = ToolSceneManager();
	scenes->KillScene(Hash("STAR_PANEL"));
	scenes = ToolSceneManager();
	scenes->KillScene(Hash("POINTER_AREA"));
}

// the next screen: the credits, the chapter select, the warp gate or the event details
void cWorldTourSelectEvent::Finish()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ShowIslandJoins(false);
	if (m_credits != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptionsCredits", new ::cOptionsCredits(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetLighting(0);
		return;
	}
	if (m_back != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourChapterSelect", new ::cWorldTourChapterSelect(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetLighting(0);
		return;
	}
	if (m_warpGate != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWarpGate", new ::cWarpGate(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourEventDetailsAndDiffSelect",
		static_cast<::cFrontEndScene*>(new ::cWorldTourEventDetailsAndDiffSelect()), 3);
	m_bResetAssets = false;
}

void cWorldTourSelectEvent::PlayCameraZoom(bool zoomIn)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(zoomIn);
}

void cWorldTourSelectEvent::PlayUnlockAnimations(unsigned int node)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cWorldTourSelectEvent_PadlockAnimation, "se_animator_unlocklarge", "idle02", true, true);
	g_cWorldTourSelectEvent_UnlockAnimationNode = node;
}

// a racer has been unlocked: their model goes onto the character island and both play "unlock"
void cWorldTourSelectEvent::PlayCharacterAnimation(unsigned int asset)
{
	::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
	islands->DetachAsset(asset);
	islands->AttachAsset(kCharacterIsland, asset, 0);
	{
		const char* const animator = islands->GetAssetInfo(asset).m_animator;
		islands->PlayObjectAnimationOnNode(m_characterAnimation, islands->GetAssetRootNode(asset), animator, "unlock.anim", true, false);
	}
	{
		const char* const animator = islands->GetAssetInfo(kCharacterIsland).m_animator;
		islands->PlayObjectAnimationOnNode(m_islandAnimation, islands->GetAssetRootNode(kCharacterIsland), animator, "unlock.anim", true, false);
	}
	m_characterAsset = asset;
}

void cWorldTourSelectEvent::StopCharacterAnimation()
{
	SeInstanceAnimationStreamNode*& character = m_characterAnimation.m_pStream;
	if (character != 0)
	{
		character->Stop();
		character = 0;
		if (m_characterAsset != ::c3dManager::kNoAsset)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DetachAsset(m_characterAsset);
		}
		m_characterAsset = ::c3dManager::kNoAsset;
	}
	SeInstanceAnimationStreamNode*& island = m_islandAnimation.m_pStream;
	if (island != 0)
	{
		island->Stop();
		island = 0;
	}
}

// when the islands must be reset: puts back each chapter island's materials and attaches the asset
// shown for the selected node (the event's track, the casino, a gate, the mod pack or level up
// island with its texture, a character's island with the racer's texture, or the warp gate)
void cWorldTourSelectEvent::Setup3dScene()
{
	if (!m_bResetAssets)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayFrontEndShotCamera();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	int entry = 0;
	for (unsigned int island = 0; island < 6; ++island)
	{
		for (int i = 3; i != 0; --i)
		{
			if (gTrophyMaterials[entry] != 0x9C)
			{
				::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
				const unsigned int slot = ::c3dManager::GetMaterialSlot(gDefaultTrophyMaterials[entry]);
				islands->SetAssetMaterial(gTrophys[island], gTrophyMaterials[entry], slot);
			}
			++entry;
		}
	}
	WTBaseNodeInfo* const node = &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
	unsigned int asset = ::c3dManager::kNoAsset;
	if (node->m_islandType == Hash("Event"))
	{
		if (node->m_pEvent != 0)
		{
			asset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByLocation(node->m_pEvent->m_location);
		}
	}
	else if (node->m_islandType == Hash("Casino"))
	{
		asset = 0x33;
	}
	else if (node->m_islandType == Hash("Gate"))
	{
		asset = 0x34;
	}
	else if (node->m_islandType == Hash("ModPack") || node->m_islandType == Hash("LevelUp"))
	{
		if (cWorldTourChapterSelect::m_uiSelectedChapter == 5)
		{
			if (node->m_endNode != 0)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x36, 0x9B, 4, 0x25);
			}
			else
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x36, 0x9B, 4, 0x24);
			}
		}
		else
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x36, 0x9B, 4, cWorldTourChapterSelect::m_uiSelectedChapter + 0x1F);
		}
		asset = 0x36;
	}
	else if (node->m_islandType == Hash("Character"))
	{
		const RacerInfo* const racer = GameDatabase::GetRacer(node->m_content);
		if (racer != 0)
		{
			const unsigned int racerAsset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(racer->m_pDisplayName);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(0x35, 0x9A, 4, racerAsset - 0x13);
		}
		asset = 0x35;
	}
	else if (node->m_islandType == Hash("WarpGate"))
	{
		asset = node->m_gridCodes[WTBaseNodeInfo::kLink_Left] == WTBaseNodeInfo::kLink_None ? cWorldTourChapterSelect::m_uiSelectedChapter + 0x19
			: cWorldTourChapterSelect::m_uiSelectedChapter + 0x1B;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(asset, ::c3dManager::kNoAsset);
}

// takes the screen off (the "back" animations when returning to the chapter select), then waits
// for every panel, the island camera and the transition before moving on
void cWorldTourSelectEvent::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_back);
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("OFF");
			const unsigned int startHash = Hash("ON");
			scenes->PlayObjectAnimByHash(Hash("STAR_PANEL\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
		if (m_back == 0)
		{
			{
				auto* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("OFF_END");
				const unsigned int startHash = Hash("OFF_START");
				scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
		}
		else
		{
			{
				auto* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("BACK_END");
				const unsigned int startHash = Hash("BACK_START");
				scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		if (m_back == 0 && m_warpGate == 0)
		{
			if (m_credits == 0)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(true);
			}
		}
		else if (m_credits == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		ToolSceneManager()->IsObjectAnimFinished(Hash("STAR_PANEL\\MAINGROUP")) != 0 &&
		ToolSceneManager()->IsObjectAnimFinished(Hash("EVENT_SELECT_NEW\\MAINGROUP")) != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating() == 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		NextState();
	}
}

// once the unlock animations have played, the racer and the island idle
void cWorldTourSelectEvent::UpdateCharacterAnimation()
{
	SeInstanceAnimationStreamNode* const character = m_characterAnimation.m_pStream;
	if (character != 0 && character->m_playing == 0 && m_characterAsset != ::c3dManager::kNoAsset)
	{
		{
			const char* const animator = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetInfo(m_characterAsset).m_animator;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(m_characterAnimation, cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetRootNode(m_characterAsset), animator, "unlockidle.anim", true, false);
		}
	}
	SeInstanceAnimationStreamNode* const island = m_islandAnimation.m_pStream;
	if (island != 0 && island->m_playing == 0 && m_characterAsset != ::c3dManager::kNoAsset)
	{
		{
			const char* const animator = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetInfo(kCharacterIsland).m_animator;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(m_islandAnimation, cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetRootNode(kCharacterIsland), animator, "unlockidle.anim", true, false);
		}
	}
}

bool cWorldTourSelectEvent::IsCharacterAnimationPlaying()
{
	SeInstanceAnimationStreamNode* const stream = m_characterAnimation.m_pStream;
	if (stream != 0 && stream->m_playing != 0)
	{
		return true;
	}
	return false;
}

void cWorldTourSelectEvent::ResetPadlockUnlockAnimation(bool unlocked)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	SePtr<SeInstanceAnimatorNode> animator(static_cast<SeInstanceAnimatorNode*>(
		root->FindNodeByName("se_animator_unlock_padlock").Get()));
	if (unlocked)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetupAnimation(g_cWorldTourSelectEvent_PadlockAnimation, animator, "padlockunlock", true, true, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetupAnimation(g_cWorldTourSelectEvent_PadlockAnimation, animator, "idle", true, true, true);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetupAnimation(g_cWorldTourSelectEvent_PadlockAnimation, animator, "idle", true, true, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetupAnimation(g_cWorldTourSelectEvent_PadlockAnimation, animator, "padlockunlock", true, false, true);
	}
}

// m_list is a std::vector that neither build reads or writes outside the constructor and destructor
//; its element type is a guess.
cWorldTourSelectEvent::cWorldTourSelectEvent()
{
	m_characterAnimation.m_pStream = 0;
	m_islandAnimation.m_pStream = 0;
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	m_back = 0;
	m_credits = 0;
	m_characterUnlock = 0;
	cWorldTourSelectEvent::m_bReturnToWorldTourSelectEvent = false;
	m_idleTime = 0.0f;
	m_warpUnlocking = 0;
	m_nextChapter = 0;
	m_warpGate = 0;
	m_unknown5C = 0;
	m_pStarText = new CSizedStringGen(10);
	m_pUnlockNumber = new CSizedStringGen(10);
	m_pTokens = new CSizedStringGen(0x32);
	m_unknown4C = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pText1FD8;
	m_pRacerName = new CSizedStringGen(0x32);
	for (unsigned int i = 0; i < 10; ++i)
	{
		m_pTexts[i] = new CSizedStringGen(10);
	}
	// no node selected yet in this chapter: the first open one
	unsigned int& selected = cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter];
	if (selected == 0xFFFFFFFF)
	{
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			if (chapter->m_nodes[i].m_startNode != 0)
			{
				selected = i;
				break;
			}
		}
	}
	// the grid's last row
	m_maxRow = 0;
	unsigned int maxRow = 0;
	for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
	{
		const unsigned int row = chapter->m_nodes[i].m_gridY;
		if (maxRow < row)
		{
			m_maxRow = row;
			maxRow = row;
		}
	}
	m_moveFinished = 1;
}

cWorldTourSelectEvent::~cWorldTourSelectEvent()
{
	delete m_pStarText;
	delete m_pUnlockNumber;
	delete m_pRacerName;
	delete m_pTokens;
	for (unsigned int i = 0; i < 10; ++i)
	{
		delete m_pTexts[i];
	}
}

// when a gate has been reached, its padlock plays: opened ("padlockunlock") once every event the gate
// asks for is complete, else shut; for any other node the padlock animation stops
void cWorldTourSelectEvent::PlayAppropriate3dPadlockAnim(bool checkEvents)
{
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Gate"))
	{
		bool allComplete = true;
		if (!checkEvents)
		{
			for (unsigned int i = 0; i < 5; ++i)
			{
				const unsigned int required = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlockOnSuccess[i];
				char name[10];
				sprintf_s(name, 10, "Chp%d", cWorldTourChapterSelect::m_uiSelectedChapter + 1);
				::std::vector<WTBaseNodeInfo*> events = FeGameDatabaseHelpers::GetAllWTChaptersEvents(Hash(name));
				for (unsigned int e = 0; e < events.size(); ++e)
				{
					if (events[e]->m_nameHash == required && events[e]->m_unlocked == 0)
					{
						allComplete = false;
					}
				}
			}
			if (!allComplete)
			{
				ResetPadlockUnlockAnimation(true);
				return;
			}
		}
		ResetPadlockUnlockAnimation(false);
	}
	else
	{
		SeInstanceAnimationStreamNode* const stream = g_cWorldTourSelectEvent_PadlockAnimation.m_pStream;
		if (stream != 0)
		{
			stream->Stop();
			g_cWorldTourSelectEvent_PadlockAnimation.m_pStream->m_weight = 0.0f;
			g_cWorldTourSelectEvent_PadlockAnimation.m_pStream = 0;
		}
	}
}

// fills in the panel for the highlighted node: an event (title, stars earned), a character or
// gate (unlock state), a warp gate, the casino (tokens) or a mod pack; then the notification,
// the arrows to the neighbouring nodes and the node's lock state. animate: play the panel's
// "on" animations.
void cWorldTourSelectEvent::OverrideDetails(bool animate)
{
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
	{
		WTBaseNodeInfo* const node = &chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
		if (node->m_islandType == Hash("Event") && node->m_pEvent != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("WORLDTOUREVENTSTEXT"), node->m_pEvent->m_sumoToolRefHash, 0, 1, 0);
		}
		else
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(0, 0, 0, 1, 0);
		}
	}

	if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Event"))
	{
		const WTEventInfo* const event = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_pEvent;
		if (event != 0 && GameDatabase::GetTrack(event->m_location) != 0)
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int goalText = Hash("GOAL_TEXT");
			const EventInfo* const record = GameDatabase::GetEvent(chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_pEvent->m_eventType);
			scenes->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), record->m_sumoToolRefHash, goalText);
			if (animate)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\TITLE_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
				{
					auto* const scenes = ToolSceneManager();
					const unsigned int endHash = Hash("STARS_ON_END");
					const unsigned int startHash = Hash("STARS_ON_START");
					scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\TITLE_GROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
				}
				const unsigned int earned = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_stars;
				for (unsigned int star = 0; star < 4; ++star)
				{
					char object[50];
					char from[30];
					char to[30];
					sprintf_s(object, 0x32, "EVENT_SELECT_NEW\\STAR_%d", star + 1);
					sprintf_s(from, 0x1E, "EARNED");
					sprintf_s(to, 0x1E, "EARNED");
					if (earned <= star)
					{
						sprintf_s(from, 0x1E, "UNEARNED");
						sprintf_s(to, 0x1E, "UNEARNED");
					}
					{
						const bool allStar = static_cast<unsigned char>(g_ASNProfile->m_allStarClass) != 0;
						{
							auto* const scenes = ToolSceneManager();
							const unsigned int endHash = Hash(allStar ? "4_OPTIONS" : "3_OPTIONS");
							const unsigned int startHash = Hash(allStar ? "4_OPTIONS" : "3_OPTIONS");
							scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
						}
						if (allStar)
						{
							ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\4_SELECT_ALL_STAR_CLASS"), true);
							ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\STAR_4_MOVE"), true);
						}
						else
						{
							ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\4_SELECT_ALL_STAR_CLASS"), true);
							ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STAR_4_MOVE"), true);
						}
					}
					SceneManager* const playScenes = ToolSceneManager();
					const unsigned int end = Hash(to);
					const unsigned int start = Hash(from);
					const unsigned int first = Hash(from);
					playScenes->PlayObjectAnimByHash(Hash(object), first, start, end, PLAYBACK_LINEAR, -1, true);
				}
			}
			else
			{
				{
					const bool allStar = static_cast<unsigned char>(g_ASNProfile->m_allStarClass) != 0;
					{
						auto* const scenes = ToolSceneManager();
						const unsigned int endHash = Hash(allStar ? "4_OPTIONS" : "3_OPTIONS");
						const unsigned int startHash = Hash(allStar ? "4_OPTIONS" : "3_OPTIONS");
						scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
					}
					if (allStar)
					{
						ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\4_SELECT_ALL_STAR_CLASS"), true);
						ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\STAR_4_MOVE"), true);
					}
					else
					{
						ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\4_SELECT_ALL_STAR_CLASS"), true);
						ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STAR_4_MOVE"), true);
					}
				}
			}
		}
	}
	else if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Character") || chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Gate"))
	{
		// a character is unlocked when its racer is; a gate when every event it names is done
		bool unlocked = true;
		if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Character"))
		{
			const RacerInfo* const racer = GameDatabase::GetRacer(chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_content);
			if (racer != 0)
			{
				unlocked = racer->m_unlocked != 0;
			}
		}
		else
		{
			for (unsigned int i = 0; i < 5; ++i)
			{
				const unsigned int required = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlockOnSuccess[i];
				char chapter[10];
				sprintf_s(chapter, 10, "Chp%d", cWorldTourChapterSelect::m_uiSelectedChapter + 1);
				const ::std::vector<WTBaseNodeInfo*> events = FeGameDatabaseHelpers::GetAllWTChaptersEvents(Hash(chapter));
				for (unsigned int e = 0; e < events.size(); ++e)
				{
					if (events[e]->m_nameHash == required && events[e]->m_unlocked == 0)
					{
						unlocked = false;
					}
				}
			}
		}

		if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Character"))
		{
			const RacerInfo* const racer = GameDatabase::GetRacer(chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_content);
			if (racer != 0)
			{
				CStringGenerator* const name = m_pRacerName;
				sprintf_s(static_cast<CSizedStringGen*>(name)->m_pBuffer, 0x32, "%s", racer->m_pDisplayName);
				ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), name);
			}
		}
		else
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), Hash("GATE"));
		}

		if (!unlocked)
		{
			const unsigned int needed = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gateCriteria;
			if (needed == 0)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
			}
			else if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) < needed)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
				sprintf_s(m_pUnlockNumber->m_pBuffer, 10, "%d", chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gateCriteria);
				ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), m_pUnlockNumber);
				goto AnimateUnlockGroup;
			}
			else
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
				->RemapTextObjButtons(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), 0, 0, 0, false);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
		}
		else
		{
			ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
			ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
			ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
			ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
			ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
			ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), Hash("UNLOCKED"));
		}
	AnimateUnlockGroup:
		if (animate)
		{
			{
				auto* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("STARS_ON_END");
				const unsigned int startHash = Hash("STARS_ON_START");
				scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
		}
	}
	else if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("WarpGate"))
	{
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
		ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), Hash("WARP_GATE"));
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
		const unsigned int text = Hash(chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_startWarp == 0 ? "WARP_TO_NEXT_CHAPTER" : "WARP_TO_PREVIOUS_CHAPTER");
		ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), text);
		if (animate)
		{
			{
				auto* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("STARS_ON_END");
				const unsigned int startHash = Hash("STARS_ON_START");
				scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
			}
		}
	}
	else if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Casino"))
	{
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
		{
			const unsigned int tokens = g_ASNProfile->m_experience;
			const unsigned int label = Hash("TOKENS_EARNED");
			SceneManager* const scenes = ToolSceneManager();
			CStringGenerator* const text = m_pTokens;
			sprintf_s(static_cast<CSizedStringGen*>(text)->m_pBuffer, 0x32, "%d %s", tokens, scenes->GetTextString(Hash("EVENT_SELECT_NEW"), label));
			ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\TOKEN_EARNED"), text);
		}
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
		ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), Hash("CASINO"));
		ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
		if (animate)
		{
			{
				auto* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("STARS_ON_END");
				const unsigned int startHash = Hash("STARS_ON_START");
				scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
		}
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("FRUIT_ON_END");
			const unsigned int startHash = Hash("FRUIT_ON_START");
			scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	else if (!(chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("ModPack")))
	{
		ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TITLE_GROUP"), true);
	}
	else
	{
		// a mod pack: each of its special mods is either won, affordable or needs more stars
		for (unsigned int i = 0; i < 5; ++i)
		{
			if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlockOnSuccess[i] != Hash("MOD_SPECIAL"))
			{
				continue;
			}
			const unsigned int mod = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlockExtra[i];
			if (!::cProgressUnlockHelpers::HaveWeUnlockedSpecialMod(mod))
			{
				const unsigned int stars = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_intCriteria[i];
				if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) < stars)
				{
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
					ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), Hash("MOD_TITLE_7"));
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
					CStringGenerator* const number = m_pUnlockNumber;
					sprintf_s(static_cast<CSizedStringGen*>(number)->m_pBuffer, 10, "%d", chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_intCriteria[i]);
					ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), number);
				}
				else
				{
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
					ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), Hash("MOD_TITLE_7"));
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
					ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
						->RemapTextObjButtons(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), 0, 0, 0, false);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
					ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
				}
			}
			else
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\FRUIT_MACHINE_GROUP"), true);
				ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\EVENT_TITLE"), Hash("MOD_TITLE_7"));
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\BACK_BAR"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\STARS_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_STAR_MOVE"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\INFO_TEXT"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\PRESS_START_TEXT"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\TO_UNLOCK_TEXT"), true);
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\MOD_GROUP"), true);
				ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\UNLOCK_NUMBER"), true);
				const unsigned int texture = FeGameDatabaseHelpers::GetSuperModTextureHash(mod);
				ToolSceneManager()->SetNewTexture(Hash("EVENT_SELECT_NEW\\MOD_ICON"), texture);
			}
			if (animate)
			{
				{
					auto* const scenes = ToolSceneManager();
					const unsigned int endHash = Hash("STARS_ON_END");
					const unsigned int startHash = Hash("STARS_ON_START");
					scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\UNLOCK_GROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
				}
			}
		}
	}

	// the node's notification: shown while its unlocks are pending and affordable
	char notification[50];
	char unlockGroup[50];
	sprintf_s(notification, 0x32, "EVENT_SELECT_NEW\\NOTIFICATION_%d", chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index + 1);
	sprintf_s(unlockGroup, 0x32, "EVENT_SELECT_NEW\\UNLOCK_GROUP_%d", chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index + 1);
	if (!::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter,
		chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index, false))
	{
		const unsigned int needed = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gateCriteria;
		if (static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) < needed || chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gateCriteria == 0)
		{
			ToolSceneManager()->HideObject(Hash(notification), true);
		}
		else
		{
			ToolSceneManager()->ShowObject(Hash(notification), true);
		}
	}
	else
	{
		ToolSceneManager()->HideObject(Hash(notification), true);
		ToolSceneManager()->HideObject(Hash(unlockGroup), true);
	}

	// arrows towards the unlocked neighbours
	ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\ARROW_LEFT_GROUP"), true);
	ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\ARROW_RIGHT_GROUP"), true);
	ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\ARROW_UP_GROUP"), true);
	ToolSceneManager()->HideObject(Hash("EVENT_SELECT_NEW\\ARROW_DOWN_GROUP"), true);
	for (unsigned int direction = 0; direction < 4; ++direction)
	{
		if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gridCodes[direction] == WTBaseNodeInfo::kLink_None)
		{
			continue;
		}
		switch (direction)
		{
		case WTBaseNodeInfo::kLink_Left:
			if (chapter->m_nodes[chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_links[2]].m_unlocked != 0)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\ARROW_LEFT_GROUP"), true);
			}
			break;
		case WTBaseNodeInfo::kLink_Right:
			if (chapter->m_nodes[chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_links[3]].m_unlocked != 0)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\ARROW_RIGHT_GROUP"), true);
			}
			break;
		case WTBaseNodeInfo::kLink_Up:
			if (chapter->m_nodes[chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_links[0]].m_unlocked != 0)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\ARROW_UP_GROUP"), true);
			}
			break;
		case WTBaseNodeInfo::kLink_Down:
			if (chapter->m_nodes[chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_links[1]].m_unlocked != 0)
			{
				ToolSceneManager()->ShowObject(Hash("EVENT_SELECT_NEW\\ARROW_DOWN_GROUP"), true);
			}
			break;
		}
	}

	// the node itself: highlight and lock state
	const int index = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index + 1;
	char object[50];
	sprintf_s(object, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", index);
	if (animate)
	{
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("HILITE_ON_END");
			const unsigned int startHash = Hash("HILITE_ON_START");
			scenes->PlayObjectAnimByHash(Hash(object), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	sprintf_s(object, 0x32, "EVENT_SELECT_NEW\\NODE_LOCK_%d", index);
	if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked != 0 &&
		::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter,
			m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter], false))
	{
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("UNLOCKED");
			const unsigned int startHash = Hash("UNLOCKED");
			scenes->PlayObjectAnimByHash(Hash(object), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	else if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked != 0 || animate)
	{
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("LOCKED");
			const unsigned int startHash = Hash("LOCKED");
			scenes->PlayObjectAnimByHash(Hash(object), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
}

// Lays the chapter's nodes and their connectors out on the grid between the MARKER_TOP_LEFT and
// MARKER_BOTTOM_RIGHT objects (20 columns, 6 rows), with each node's icon, stars and lock state.
void cWorldTourSelectEvent::BuildUpGrid()
{
	char nodeName[50];
	char starsName[50];
	char connector[50];
	char state[50];
	char lockedName[50];
	char modeName[50];
	char notification[50];
	char texture[50];
	char groupName[50];
	char unlockGroup[50];
	const CurrentKeyFrameState* const topLeft = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\MARKER_TOP_LEFT"));
	const float left = topLeft->m_x;
	const float top = topLeft->m_y;
	const CurrentKeyFrameState* const bottomRight = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\MARKER_BOTTOM_RIGHT"));
	const float right = bottomRight->m_x;
	const float bottom = bottomRight->m_y;
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	const float cellWidth = (right - left) / 20.0f;
	const float cellHeight = (bottom - top) / 6.0f;
	const unsigned int nodeCount = chapter->m_numNodes;
	unsigned int index = 0;
	if (nodeCount != 0)
	{
		CSizedStringGen** texts = m_pTexts;
		unsigned int number = 1;
		bool more;
		do
		{
			WTBaseNodeInfo* const node = &const_cast<WTChapterInfo*>(chapter)->m_nodes[number - 1];
			sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\NODE_%d", number);
			sprintf_s(lockedName, 0x32, "EVENT_SELECT_NEW\\NODE_LOCKED_%d", number);
			sprintf_s(modeName, 0x32, "EVENT_SELECT_NEW\\GAME_MODE_AND_STARS_%d", number);
			sprintf_s(groupName, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", number);
			sprintf_s(unlockGroup, 0x32, "EVENT_SELECT_NEW\\UNLOCK_GROUP_%d", number);
			sprintf_s(notification, 0x32, "EVENT_SELECT_NEW\\NOTIFICATION_%d", number);
			ToolSceneManager()->HideObject(Hash(notification), true);
			node->m_index = index;
			const unsigned int kind = node->m_islandType;

			if (kind == Hash("Event"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				ToolSceneManager()->HideObject(Hash(starsName), true);
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\STARS_NUMBER_%d", number);
				if (g_ASNProfile->m_allStarClass == 0)
				{
					{
						SceneManager* const scenes = ToolSceneManager();
						const unsigned int end = Hash("3_OPTIONS");
						const unsigned int start = Hash("3_OPTIONS");
						scenes->PlayObjectAnimByHash(Hash(starsName), start, end, PLAYBACK_LINEAR, true);
					}
				}
				else
				{
					{
						SceneManager* const scenes = ToolSceneManager();
						const unsigned int end = Hash("4_OPTIONS");
						const unsigned int start = Hash("4_OPTIONS");
						scenes->PlayObjectAnimByHash(Hash(starsName), start, end, PLAYBACK_LINEAR, true);
					}
				}
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\ICON_%d", number);
				if (node->m_pEvent != 0)
				{
					const EventInfo* const eventInfo = GameDatabase::GetEvent(node->m_pEvent->m_eventType);
					ToolSceneManager()->SetNewTexture(Hash(starsName), eventInfo->m_sumoToolNavImageHash);
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->ShowObject(Hash(modeName), true);
					}
					ToolSceneManager()->HideObject(Hash(unlockGroup), true);
					const TrackInfo* const track = GameDatabase::GetTrack(node->m_pEvent->m_location);
					if (track != 0 && strcmp(track->m_pWT2DIslandString, "(unknown)") != 0)
					{
						// the track's icon, plain and locked
						sprintf_s(texture, 0x32, "%s.tga", track->m_pWT2DIslandString);
						{
							SceneManager* const sceneManager = ToolSceneManager();
							const unsigned int textureHash = Hash(texture);
							sceneManager->SetNewTexture(Hash(nodeName), textureHash);
						}
						sprintf_s(texture, 0x32, "%s_Locked.tga", track->m_pWT2DIslandString);
						{
							SceneManager* const sceneManager = ToolSceneManager();
							const unsigned int textureHash = Hash(texture);
							sceneManager->SetNewTexture(Hash(lockedName), textureHash);
						}
					}
				}
				const unsigned int earned = node->m_stars;
				for (unsigned int star = 0; star < 4; ++star)
				{
					sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\NODE_STAR_%d_%d", star + 1, number);
					if (star < earned)
					{
						{
							SceneManager* const scenes = ToolSceneManager();
							const unsigned int end = Hash("EARNED");
							const unsigned int start = Hash("EARNED");
							scenes->PlayObjectAnimByHash(Hash(starsName), start, end, PLAYBACK_LINEAR, true);
						}
					}
					else
					{
						{
							SceneManager* const scenes = ToolSceneManager();
							const unsigned int end = Hash("UNEARNED");
							const unsigned int start = Hash("UNEARNED");
							scenes->PlayObjectAnimByHash(Hash(starsName), start, end, PLAYBACK_LINEAR, true);
						}
					}
					if (star == 3 && g_ASNProfile->m_allStarClass == 0)
					{
						ToolSceneManager()->HideObject(Hash(starsName), true);
					}
					else
					{
						{
							SceneManager* const scenes = ToolSceneManager();
							scenes->ShowObject(Hash(starsName), true);
						}
					}
				}
			}
			if (kind == Hash("Dummy"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				ToolSceneManager()->HideObject(Hash(starsName), true);
				ToolSceneManager()->HideObject(Hash(modeName), true);
				ToolSceneManager()->HideObject(Hash(unlockGroup), true);
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_Blank_Node.tga");
					sceneManager->SetNewTexture(Hash(nodeName), textureHash);
				}
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_Blank_Node.tga");
					sceneManager->SetNewTexture(Hash(lockedName), textureHash);
				}
			}
			if (kind == Hash("WarpGate"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				ToolSceneManager()->HideObject(Hash(starsName), true);
				ToolSceneManager()->HideObject(Hash(modeName), true);
				ToolSceneManager()->HideObject(Hash(unlockGroup), true);
				// the gate shows the chapter it leads to (the next one, or the previous one going back)
				const WTChapterInfo* const target = node->m_startWarp == 0 ? GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter + 1]
					: GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter - 1];
				ToolSceneManager()->SetNewTexture(Hash(nodeName), static_cast<unsigned int>(target->m_warpGateImageHash));
				ToolSceneManager()->SetNewTexture(Hash(lockedName), static_cast<unsigned int>(target->m_warpGateLockedImageHash));
			}
			if (kind == Hash("Gate"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				if (node->m_gateCriteria == 0 || (node->m_gateCriteria <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) &&
					::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter, index, false)))
				{
					ToolSceneManager()->HideObject(Hash(unlockGroup), true);
				}
				else
				{
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->ShowObject(Hash(unlockGroup), true);
					}
					sprintf_s((*texts)->m_pBuffer, 10, "%d", node->m_gateCriteria);
					ToolSceneManager()->ChangeTextObjectString(Hash(starsName), static_cast<CStringGenerator*>(*texts));
					++texts;
				}
				{
					SceneManager* const scenes = ToolSceneManager();
					scenes->ShowObject(Hash(starsName), true);
				}
				ToolSceneManager()->HideObject(Hash(modeName), true);
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_Unlocked_Gate.tga");
					sceneManager->SetNewTexture(Hash(nodeName), textureHash);
				}
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_Locked_Gate.tga");
					sceneManager->SetNewTexture(Hash(lockedName), textureHash);
				}
			}
			if (kind == Hash("ModPack") || kind == Hash("LevelUp"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				if (node->m_gateCriteria == 0 || (node->m_gateCriteria <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) &&
					::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter, index, false)))
				{
					ToolSceneManager()->HideObject(Hash(unlockGroup), true);
				}
				else
				{
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->ShowObject(Hash(unlockGroup), true);
					}
					sprintf_s((*texts)->m_pBuffer, 10, "%d", node->m_gateCriteria);
					ToolSceneManager()->ChangeTextObjectString(Hash(starsName), static_cast<CStringGenerator*>(*texts));
					++texts;
				}
				ToolSceneManager()->HideObject(Hash(modeName), true);
				const unsigned int pack = static_cast<unsigned int>(node->m_unlockExtra[0]);
				if (pack == Hash("GenesisPackMod"))
				{
					{
						SceneManager* const sceneManager = ToolSceneManager();
						const unsigned int textureHash = Hash("Nav_Mod_Genesis.tga");
						sceneManager->SetNewTexture(Hash(nodeName), textureHash);
					}
				}
				if (pack == Hash("AgesPackMod"))
				{
					{
						SceneManager* const sceneManager = ToolSceneManager();
						const unsigned int textureHash = Hash("Nav_Mod_Ages.tga");
						sceneManager->SetNewTexture(Hash(nodeName), textureHash);
					}
				}
				if (pack == Hash("AllStarsPackMod"))
				{
					{
						SceneManager* const sceneManager = ToolSceneManager();
						const unsigned int textureHash = Hash("Nav_Mod_AllStar.tga");
						sceneManager->SetNewTexture(Hash(nodeName), textureHash);
					}
				}
				if (pack == Hash("ArcadePackMod"))
				{
					{
						SceneManager* const sceneManager = ToolSceneManager();
						const unsigned int textureHash = Hash("Nav_Mod_Arcade.tga");
						sceneManager->SetNewTexture(Hash(nodeName), textureHash);
					}
				}
				if (pack == Hash("DreamcastPackMod"))
				{
					{
						SceneManager* const sceneManager = ToolSceneManager();
						const unsigned int textureHash = Hash("Nav_Mod_Dreamcast.tga");
						sceneManager->SetNewTexture(Hash(nodeName), textureHash);
					}
				}
				if (pack == Hash("SaturnPackMod"))
				{
					{
						SceneManager* const sceneManager = ToolSceneManager();
						const unsigned int textureHash = Hash("Nav_Mod_Saturn.tga");
						sceneManager->SetNewTexture(Hash(nodeName), textureHash);
					}
				}
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_Item_Locked.tga");
					sceneManager->SetNewTexture(Hash(lockedName), textureHash);
				}
			}
			if (kind == Hash("Casino"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				ToolSceneManager()->HideObject(Hash(starsName), true);
				ToolSceneManager()->HideObject(Hash(modeName), true);
				ToolSceneManager()->HideObject(Hash(unlockGroup), true);
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_FruitMachine.tga");
					sceneManager->SetNewTexture(Hash(nodeName), textureHash);
				}
				{
					SceneManager* const sceneManager = ToolSceneManager();
					const unsigned int textureHash = Hash("Island_FruitMachine_Locked.tga");
					sceneManager->SetNewTexture(Hash(lockedName), textureHash);
				}
			}
			if (kind == Hash("Character"))
			{
				sprintf_s(starsName, 0x32, "EVENT_SELECT_NEW\\UNLOCK_STARS_%d", number);
				if (node->m_gateCriteria == 0 || (node->m_gateCriteria <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) &&
					::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter, index, false)))
				{
					ToolSceneManager()->HideObject(Hash(unlockGroup), true);
				}
				else
				{
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->ShowObject(Hash(unlockGroup), true);
					}
					sprintf_s((*texts)->m_pBuffer, 10, "%d", node->m_gateCriteria);
					ToolSceneManager()->ChangeTextObjectString(Hash(starsName), static_cast<CStringGenerator*>(*texts));
					++texts;
				}
				ToolSceneManager()->HideObject(Hash(modeName), true);
				const RacerInfo* const racer = GameDatabase::GetRacer(node->m_content);
				if (racer != 0)
				{
					ToolSceneManager()->SetNewTexture(Hash(nodeName), racer->m_wTCharIsland);
					ToolSceneManager()->SetNewTexture(Hash(lockedName), racer->m_wTCharIslandLocked);
				}
			}

			// the lock over the node, and the "new" notification once it can be opened
			sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\NODE_LOCK_%d", number);
			const bool unlocked = node->m_unlocked != 0 && !::cProgressUnlockHelpers::IsEventInUnlockList(node->m_nameHash) &&
				::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter, number - 1, false);
			if (unlocked)
			{
				{
					SceneManager* const scenes = ToolSceneManager();
					const unsigned int end = Hash("UNLOCKED");
					const unsigned int start = Hash("UNLOCKED");
					scenes->PlayObjectAnimByHash(Hash(nodeName), start, end, PLAYBACK_LINEAR, true);
				}
			}
			else
			{
				{
					SceneManager* const scenes = ToolSceneManager();
					const unsigned int end = Hash("LOCKED");
					const unsigned int start = Hash("LOCKED");
					scenes->PlayObjectAnimByHash(Hash(nodeName), start, end, PLAYBACK_LINEAR, true);
				}
			}
			const unsigned int needed = node->m_gateCriteria;
			if (!::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter, index, false) &&
				needed <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) && needed != 0)
			{
				{
					SceneManager* const scenes = ToolSceneManager();
					scenes->ShowObject(Hash(notification), true);
				}
			}
			else
			{
				ToolSceneManager()->HideObject(Hash(notification), true);
			}
			sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\NODE_%d", number);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(nodeName), number + 0xFEFF, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", number);
			++index;
			{
				SceneManager* const scenes = ToolSceneManager();
				scenes->SetOverrideType(Hash(nodeName), OverrideType_Position);
			}
			CurrentKeyFrameState* const groupState = ToolSceneManager()->GetObjectState(Hash(nodeName));
			groupState->m_x = static_cast<float>(node->m_gridX) * cellWidth + left;
			groupState->m_y = static_cast<float>(node->m_gridY) * cellHeight + top;
			{
				CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash(nodeName));
				entry->UpdateRenderProperties();
			}
			more = number < nodeCount;
			++number;
		} while (more);
	}

	// the highlighter on the selected node
	const WTBaseNodeInfo* const selected = &chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
	const unsigned int selectedRow = selected->m_gridY;
	const unsigned int selectedColumn = selected->m_gridX;
	{
		SceneManager* const playScenes = ToolSceneManager();
		playScenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\HIGHLIGHTER_ANIMS"), Hash("ARROW_LOOP_START"), Hash("ARROW_LOOP_START"), Hash("ARROW_LOOP_END"),
			PLAYBACK_LINEAR, -1, true);
	}
	{
		SceneManager* const scenes = ToolSceneManager();
		scenes->SetOverrideType(Hash("EVENT_SELECT_NEW\\HIGHLITER_GROUP"), OverrideType_Position);
	}
	CurrentKeyFrameState* const highlighter = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\HIGHLITER_GROUP"));
	const double columnOffset = static_cast<double>(static_cast<float>(selectedColumn) * cellWidth);
	highlighter->m_x = static_cast<float>(selectedColumn) * cellWidth + left;
	const double rowOffset = static_cast<double>(static_cast<float>(selectedRow) * cellHeight);
	highlighter->m_y = static_cast<float>(selectedRow) * cellHeight + top;
	{
		CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash("EVENT_SELECT_NEW\\HIGHLITER_GROUP"));
		entry->UpdateRenderProperties();
	}

	// the connectors between the nodes (numbered per kind)
	unsigned int horizontal = 0;
	unsigned int vertical = 0;
	unsigned int upRight = 0;
	unsigned int downRight = 0;
	unsigned int rightDown = 0;
	unsigned int rightUp = 0;
	for (unsigned int n = 0; n < nodeCount; ++n)
	{
		WTBaseNodeInfo* const node = &const_cast<WTChapterInfo*>(chapter)->m_nodes[n];
		for (unsigned int link = 0; link < 4; ++link)
		{
			if (node->m_gridCodes[link] == WTBaseNodeInfo::kLink_None)
			{
				continue;
			}
			unsigned int target;
			float x;
			float y;
			switch (link)
			{
			case WTBaseNodeInfo::kLink_Up:
				// up
				if (node->m_links[4] == GameDatabase::kHash_Empty)
				{
					sprintf_s(connector, 0x32, "EVENT_SELECT_NEW\\VERTICAL_GROUP_%d", vertical + 1);
					sprintf_s(state, 0x32, "EVENT_SELECT_NEW\\VERT_STATE_%d", vertical + 1);
					node->m_connectors[0] = Hash(connector);
					const_cast<WTChapterInfo*>(chapter)->m_nodes[node->m_links[0]].m_connectors[1] = Hash(connector);
					++vertical;
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->SetOverrideType(Hash(connector), OverrideType_Position);
					}
					CurrentKeyFrameState* const object = ToolSceneManager()->GetObjectState(Hash(connector));
					object->m_x = static_cast<float>(node->m_gridX) * cellWidth + left;
					y = static_cast<float>(node->m_gridY - 1) * cellHeight + top;
					object->m_y = y;
				}
				else
				{
					if (node->m_links[4] == Hash("None"))
					{
						continue;
					}
					sprintf_s(connector, 0x32, "EVENT_SELECT_NEW\\CURVE_U_R_GROUP_%d", upRight + 1);
					sprintf_s(state, 0x32, "EVENT_SELECT_NEW\\U_R_STATE_%d", upRight + 1);
					node->m_connectors[0] = Hash(connector);
					const_cast<WTChapterInfo*>(chapter)->m_nodes[node->m_links[0]].m_connectors[2] = Hash(connector);
					++upRight;
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->SetOverrideType(Hash(connector), OverrideType_Position);
					}
					CurrentKeyFrameState* const object = ToolSceneManager()->GetObjectState(Hash(connector));
					object->m_x = static_cast<float>(node->m_gridX) * cellWidth + left;
					x = static_cast<float>(node->m_gridY) * cellHeight + top + 0.027f;
					object->m_y = x;
				}
				{
					CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash(connector));
					entry->UpdateRenderProperties();
				}
				target = node->m_links[0];
				break;
			case WTBaseNodeInfo::kLink_Down:
			{
				// down
				if (node->m_links[5] == GameDatabase::kHash_Empty || node->m_links[5] == Hash("None"))
				{
					continue;
				}
				sprintf_s(connector, 0x32, "EVENT_SELECT_NEW\\CURVE_D_R_GROUP_%d", downRight + 1);
				sprintf_s(state, 0x32, "EVENT_SELECT_NEW\\D_R_STATE_%d", downRight + 1);
				node->m_connectors[1] = Hash(connector);
				const_cast<WTChapterInfo*>(chapter)->m_nodes[node->m_links[1]].m_connectors[2] = Hash(connector);
				++downRight;
				{
					SceneManager* const scenes = ToolSceneManager();
					scenes->SetOverrideType(Hash(connector), OverrideType_Position);
				}
				CurrentKeyFrameState* const object = ToolSceneManager()->GetObjectState(Hash(connector));
				object->m_x = static_cast<float>(node->m_gridX) * cellWidth + left;
				object->m_y = (static_cast<float>(node->m_gridY) * cellHeight + top) - 0.027f;
				{
					CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash(connector));
					entry->UpdateRenderProperties();
				}
				target = node->m_links[1];
				break;
			}
			case WTBaseNodeInfo::kLink_Right:
			{
				// right
				const unsigned int kindRight = node->m_links[7];
				if (kindRight == GameDatabase::kHash_Empty)
				{
					sprintf_s(connector, 0x32, "EVENT_SELECT_NEW\\HORIZONTAL_GROUP_%d", horizontal + 1);
					sprintf_s(state, 0x32, "EVENT_SELECT_NEW\\HORIZ_STATE_%d", horizontal + 1);
					node->m_connectors[3] = Hash(connector);
					const_cast<WTChapterInfo*>(chapter)->m_nodes[node->m_links[3]].m_connectors[2] = Hash(connector);
					++horizontal;
				}
				else if (kindRight == Hash("RightDown"))
				{
					sprintf_s(connector, 0x32, "EVENT_SELECT_NEW\\CURVE_R_D_GROUP_%d", rightDown + 1);
					sprintf_s(state, 0x32, "EVENT_SELECT_NEW\\R_D_STATE_%d", rightDown + 1);
					node->m_connectors[3] = Hash(connector);
					const_cast<WTChapterInfo*>(chapter)->m_nodes[node->m_links[3]].m_connectors[0] = Hash(connector);
					++rightDown;
				}
				else if (kindRight != Hash("None"))
				{
					sprintf_s(connector, 0x32, "EVENT_SELECT_NEW\\CURVE_R_U_GROUP_%d", rightUp + 1);
					sprintf_s(state, 0x32, "EVENT_SELECT_NEW\\R_U_STATE_%d", rightUp + 1);
					node->m_connectors[3] = Hash(connector);
					const_cast<WTChapterInfo*>(chapter)->m_nodes[node->m_links[3]].m_connectors[1] = Hash(connector);
					++rightUp;
				}
				if (kindRight == Hash("None"))
				{
					continue;
				}
				{
					SceneManager* const scenes = ToolSceneManager();
					scenes->SetOverrideType(Hash(connector), OverrideType_Position);
				}
				CurrentKeyFrameState* const object = ToolSceneManager()->GetObjectState(Hash(connector));
				object->m_x = static_cast<float>(node->m_gridX) * cellWidth + left;
				object->m_y = static_cast<float>(node->m_gridY) * cellHeight + top;
				{
					CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash(connector));
					entry->UpdateRenderProperties();
				}
				target = node->m_links[3];
				break;
			}
			default:
				continue;
				break;
			}
			// the connector's state follows the node it leads to
			if (chapter->m_nodes[target].m_unlocked == 0 || ::cProgressUnlockHelpers::IsEventInUnlockList(chapter->m_nodes[target].m_nameHash))
			{
				{
					SceneManager* const scenes = ToolSceneManager();
					const unsigned int end = Hash("LOCKED");
					const unsigned int start = Hash("LOCKED");
					scenes->PlayObjectAnimByHash(Hash(state), start, end, PLAYBACK_LINEAR, true);
				}
			}
			else
			{
				{
					SceneManager* const scenes = ToolSceneManager();
					const unsigned int end = Hash("UNLOCKED");
					const unsigned int start = Hash("UNLOCKED");
					scenes->PlayObjectAnimByHash(Hash(state), start, end, PLAYBACK_LINEAR, true);
				}
			}
		}
	}

	// the grid follows the highlighter (nudged at the top and bottom rows)
	{
		SceneManager* const scenes = ToolSceneManager();
		scenes->SetOverrideType(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"), OverrideType_Position);
	}
	CurrentKeyFrameState* const controller = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
	controller->m_x = static_cast<float>((cellWidth - columnOffset) + 0.025f);
	const float row = static_cast<float>((cellHeight - rowOffset) + 0.025f);
	controller->m_y = row;
	if (selectedRow == 0)
	{
		controller->m_y = static_cast<float>(row - 0.120000005f);
	}
	else if (selectedRow == m_maxRow)
	{
		controller->m_y = static_cast<float>(row + 0.060000002f);
	}
	{
		CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
		entry->UpdateRenderProperties();
	}
	OverrideDetails(true);

	// the scene's spare objects
	for (unsigned int i = index; i < 0x1E;)
	{
		++i;
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", i);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
	for (unsigned int i = horizontal; i < 0x1E;)
	{
		++i;
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\HORIZONTAL_GROUP_%d", i);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
	for (unsigned int i = vertical; i < 0xF; ++i)
	{
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\VERTICAL_GROUP_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
	for (unsigned int i = upRight; i < 5; ++i)
	{
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\CURVE_U_R_GROUP_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
	for (unsigned int i = downRight; i < 5; ++i)
	{
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\CURVE_D_R_GROUP_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
	for (unsigned int i = rightDown; i < 5; ++i)
	{
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\CURVE_R_D_GROUP_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
	for (unsigned int i = rightUp; i < 5; ++i)
	{
		sprintf_s(nodeName, 0x32, "EVENT_SELECT_NEW\\CURVE_R_U_GROUP_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(nodeName), true);
	}
}

// step 0 turns the island camera off and sets the chapter's lighting; step 1 builds the screen (the
// grid, the star panel, the touch areas, the button bar and header); step 2 waits for it to come on;
// step 3 counts the star total up to the stars now earned; step 4 shows any unlocks and moves on.
void cWorldTourSelectEvent::PreUpdate()
{
	::cASNProfile* const profile = g_ASNProfile;
	if (m_preUpdateStep == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(m_bResetAssets);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetLighting(cWorldTourChapterSelect::m_uiSelectedChapter + 0x37);
		m_preUpdateStep = kPreStep_Open;
		return;
	}
	if (m_preUpdateStep == kPreStep_Open)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		Setup3dScene();
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
		ToolSceneManager()->CreateScene(Hash("EVENT_SELECT_NEW"), true, 0);
		ToolSceneManager()->CreateScene(Hash("STAR_PANEL"), true, 0);
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		const unsigned int seen = static_cast<unsigned int>(profile->m_starsSeen);
		if (seen < 999)
		{
			m_displayedStars = seen;
			sprintf_s(m_pStarText->m_pBuffer, 10, "%d", seen);
			ToolSceneManager()->ChangeTextObjectString(Hash("STAR_PANEL\\STAR_TEXT"), m_pStarText);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("EVENT_SELECT_NEW\\ARROW_LEFT"), ::cFrontEndManager::Button_Left, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("EVENT_SELECT_NEW\\ARROW_RIGHT"), ::cFrontEndManager::Button_Right, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("EVENT_SELECT_NEW\\ARROW_UP"), ::cFrontEndManager::Button_Up, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("EVENT_SELECT_NEW\\ARROW_DOWN"), ::cFrontEndManager::Button_Down, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"), ::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		::cMouseMenuHelper* const mouse = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
		mouse->m_pListener = this;  // the mouse menu interface
		mouse->Start();
		::cTouchMenuHelper* const touch = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->Start();
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("ON");
			const unsigned int startHash = Hash("OFF");
			scenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
		}
		BuildUpGrid();
		{
			auto* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("ON");
			const unsigned int startHash = Hash("OFF");
			scenes->PlayObjectAnimByHash(Hash("STAR_PANEL\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
		HighlightIslandInfo();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		WTBaseNodeInfo* const node = &chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
		unsigned int title = 0;
		unsigned int text = 0;
		if (node->m_islandType == Hash("Event") && node->m_pEvent != 0)
		{
			ToolSceneManager()->ShowObject(Hash("HEADER\\MAINGROUP"), true);
			title = node->m_pEvent->m_sumoToolRefHash;
			text = Hash("WORLDTOUREVENTSTEXT");
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(text, title, 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_preUpdateStep = kPreStep_Opening;
		return;
	}
	if (m_preUpdateStep == kPreStep_Opening)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		ToolSceneManager()->IsObjectAnimFinished(Hash("STAR_PANEL\\MAINGROUP")) != 0 &&
		ToolSceneManager()->IsObjectAnimFinished(Hash("EVENT_SELECT_NEW\\MAINGROUP")) != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			const int seen = profile->m_starsSeen;
			const bool more = seen != FeGameDatabaseHelpers::GetStarsEarned();
			{
				auto* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("ANIM_END");
				const unsigned int startHash = Hash("ANIM_START");
				scenes->PlayObjectAnimByHash(Hash("STAR_PANEL\\STAR_GROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
			}
			if (more)
			{
				m_starTimer = 0.0f;
				m_preUpdateStep = kPreStep_CountStars;
				return;
			}
			m_preUpdateStep = kPreStep_Done;
		}
		return;
	}
	if (m_preUpdateStep == kPreStep_CountStars)
	{
		const unsigned int shown = m_displayedStars;
		if (shown >= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
		{
			m_preUpdateStep = kPreStep_Done;
			return;
		}
		m_starTimer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_starTimer;
		if (m_starTimer >= 0.5f)
		{
			m_displayedStars = shown + 1;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Extra, OutputRouting_Main);
			sprintf_s(m_pStarText->m_pBuffer, 10, "%d", m_displayedStars);
			ToolSceneManager()->ChangeTextObjectString(Hash("STAR_PANEL\\STAR_TEXT"), m_pStarText);
			m_starTimer = 0.0f;
		}
		return;
	}
	if (m_preUpdateStep == kPreStep_Done)
	{
		profile->m_starsSeen = FeGameDatabaseHelpers::GetStarsEarned();
		Announcer::PlayAnnouncerShout(HASH_Event_Select, 0, 0, 2000);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		cUnlockPopupHelper::m_FromScreenHash = Hash("cWorldTourSelectEvent");
		if (::cProgressUnlockHelpers::GetNumberOfFrontendUnlocks() != 0)
		{
			::cUnlockPopupHelper* const popup = new (kMemAlloc) ::cUnlockPopupHelper();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cUnlockPopupHelper", popup, 0x37);
		}
		cUnlockPopupHelper::m_bJustTriggeredUnlockPopup = false;
		SceneManager* const playScenes = ToolSceneManager();
		playScenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
		NextState();
	}
}

// Moves the selection along the node's link in a direction (0 up, 1 down, 2 left, 3 right) when the linked
// node is open: the island camera flies to the next node and the 2d grid follows.
void cWorldTourSelectEvent::CheckAndMoveCam(unsigned int direction, bool silent)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating())
	{
		return;
	}
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	const unsigned int selected = m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter];
	if (chapter->m_nodes[selected].m_gridCodes[direction] == WTBaseNodeInfo::kLink_None ||
		chapter->m_nodes[chapter->m_nodes[selected].m_links[direction]].m_unlocked == 0)
	{
		return;
	}
	const unsigned int target = chapter->m_nodes[selected].m_links[direction];
	const bool forward = chapter->m_nodes[target].m_gridX > chapter->m_nodes[selected].m_gridX;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	if (forward)
	{
		::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
		const unsigned int to = GetIslandLocator(direction);
		islands->AttachAssetsForNavigation(GetIslandLocator(9), to);
	}
	else
	{
		::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
		const unsigned int to = GetIslandLocator(9);
		islands->AttachAssetsForNavigation(GetIslandLocator(direction), to);
	}
	StopCharacterAnimation();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(forward);
	// the node being left: its highlight goes off and its stars and lock are redrawn
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
		WTBaseNodeInfo* const node = &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
		const int number = node->m_index + 1;
		char name[50];
		sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", number);
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("HILITE_ON_START");
			const unsigned int startHash = Hash("HILITE_ON_END");
			scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, false);
		}
		if (GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Event"))
		{
			sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\STARS_NUMBER_%d", number);
			if (g_ASNProfile->m_allStarClass != 0)
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("4_OPTIONS"), Hash("4_OPTIONS"), PLAYBACK_LINEAR, true);
			}
			else
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, true);
			}
			const unsigned int earned = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_stars;
			for (unsigned int star = 0; star < 4; ++star)
			{
				sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_STAR_%d_%d", star + 1, number);
				{
					SceneManager* const scenes = ToolSceneManager();
					if (star >= earned)
					{
						scenes->PlayObjectAnimByHash(Hash(name), Hash("UNEARNED"), Hash("UNEARNED"), PLAYBACK_LINEAR, true);
					}
					else
					{
						scenes->PlayObjectAnimByHash(Hash(name), Hash("EARNED"), Hash("EARNED"), PLAYBACK_LINEAR, true);
					}
				}
				if (star == 3 && g_ASNProfile->m_allStarClass == 0)
				{
					ToolSceneManager()->HideObject(Hash(name), true);
					ToolSceneManager()->SetObjectLockState(Hash(name), true);
				}
				else
				{
					ToolSceneManager()->SetObjectLockState(Hash(name), false);
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->ShowObject(Hash(name), true);
					}
				}
			}
		}
		sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_LOCK_%d", number);
		const bool locked = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked == 0 ||
			!::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(
				cWorldTourChapterSelect::m_uiSelectedChapter,
				cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter], false);
		if (locked)
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int end = Hash("LOCKED");
				const unsigned int start = Hash("LOCKED");
				scenes->PlayObjectAnimByHash(Hash(name), start, end, PLAYBACK_LINEAR, true);
			}
		}
		else
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int end = Hash("UNLOCKED");
				const unsigned int start = Hash("UNLOCKED");
				scenes->PlayObjectAnimByHash(Hash(name), start, end, PLAYBACK_LINEAR, true);
			}
		}
		(void)chapter;
	}
	m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter] = target;
	PlayAppropriate3dPadlockAnim(false);
	Trigger2dMove(direction);
	if (!silent)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

// Starts the 2d grid's slide to the selected node (two stages for a diagonal move: first along the
// direction, then across), and moves the highlighter onto the node. A "Dummy" node is passed over.
void cWorldTourSelectEvent::Trigger2dMove(unsigned int direction)
{
	if (GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Dummy"))
	{
		if (direction == WTBaseNodeInfo::kLink_Right)
		{
			CheckAndMoveCam(WTBaseNodeInfo::kLink_Right, true);
		}
		else
		{
			CheckAndMoveCam(WTBaseNodeInfo::kLink_Left, true);
		}
		return;
	}
	HighlightIslandInfo();
	const CurrentKeyFrameState* const topLeft = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\MARKER_TOP_LEFT"));
	const float left = topLeft->m_x;
	const float top = topLeft->m_y;
	const CurrentKeyFrameState* const bottomRight = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\MARKER_BOTTOM_RIGHT"));
	const unsigned int column = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gridX;
	const unsigned int row = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gridY;
	const float cellWidth = (bottomRight->m_x - left) / 20.0f;
	const float cellHeight = (bottomRight->m_y - top) / 6.0f;
	{
		SceneManager* const playScenes = ToolSceneManager();
		const unsigned int loopEnd = Hash("ARROW_LOOP_END");
		const unsigned int loopStart = Hash("ARROW_LOOP_START");
		const unsigned int start = Hash("ARROW_LOOP_START");
		playScenes->PlayObjectAnimByHash(Hash("EVENT_SELECT_NEW\\HIGHLIGHTER_ANIMS"), start, loopStart, loopEnd,
			PLAYBACK_LINEAR, -1, true);
	}
	{
		SceneManager* const scenes = ToolSceneManager();
		scenes->SetOverrideType(Hash("EVENT_SELECT_NEW\\HIGHLITER_GROUP"), OverrideType_Position);
	}
	CurrentKeyFrameState* const highlighter = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\HIGHLITER_GROUP"));
	const float columnOffset = static_cast<float>(column) * cellWidth;
	highlighter->m_x = columnOffset + left;
	const float rowOffset = static_cast<float>(row) * cellHeight;
	highlighter->m_y = rowOffset + top;
	{
		CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(Hash("EVENT_SELECT_NEW\\HIGHLITER_GROUP"));
		entry->UpdateRenderProperties();
	}
	{
		SceneManager* const scenes = ToolSceneManager();
		scenes->SetOverrideType(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"), OverrideType_Position);
	}
	const CurrentKeyFrameState* const controller = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));

	m_time = 0.0f;
	m_direction = direction;
	m_moveFinished = 0;
	OverrideDetails(true);
	const float targetX = (cellWidth - columnOffset) + 0.025f;
	m_targetX = targetX;
	const float targetY = (cellHeight - rowOffset) + 0.025f;
	m_targetY = targetY;
	if (row == 0)
	{
		m_targetY = targetY - 0.120000005f;   // 0x3DF5C290
	}
	else if (row == m_maxRow)
	{
		m_targetY = targetY + 0.060000002f;   // 0x3D75C290
	}
	m_twoStages = 0;
	m_firstTime = 0.5f;
	m_secondStage = 0;
	if (controller->m_x != targetX && controller->m_y != m_targetY)
	{
		m_twoStages = 1;
		m_firstTime = 0.25f;
		m_secondTime = 0.25f;
	}
}

void cWorldTourSelectEvent::Update()
{
	char name[50];
	::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	if (m_updateStep == kStep_Input)
	{
		if (cUnlockPopupHelper::m_bTriggeredUnlockPopup)
		{
			return;
		}
		if (m_warpUnlocking != 0)
		{
			// a warp gate's unlock animation: on to the next chapter once it has played
			sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index + 1);
			if (ToolSceneManager()->IsObjectAnimFinished(Hash(name)) != 0)
			{
				if (g_ASNProfile->m_allStarDifficultyUnlocked == 0 && cWorldTourChapterSelect::m_uiSelectedChapter == 4)
				{
					// the first time through the fifth chapter's gate: the all-star difficulty unlocks
					::cProgressUnlockHelpers::ClearUnlocks();
					::cProgressUnlockHelpers::AddToUnlock(1, Hash("ALL_STAR_DIFFICULTY"), 0, 0);
					::cUnlockPopupHelper* const popup = new (kMemAlloc) ::cUnlockPopupHelper();
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cUnlockPopupHelper", popup, 0x37);
					g_ASNProfile->m_allStarDifficultyUnlocked = 1;
				}
				else
				{
					::cProgressUnlockHelpers::ClearUnlocks();
					OverrideDetails(true);
					m_warpUnlocking = 0;
					m_bGoToChapterSelect = true;
					if (cWorldTourChapterSelect::m_uiSelectedChapter == 4)
					{
						m_credits = 1;
						::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetMasterPadUser();
						if (user != 0)
						{
							GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(user, "De Rol Le Credits", 1, 0);
						}
					}
					else
					{
						m_back = 1;
					}
					m_idleTime = 0.0f;
					NextState();
				}
				return;
			}
		}
		if (cUnlockPopupHelper::m_bJustTriggeredUnlockPopup)
		{
			if (m_characterUnlock != 0)
			{
				const RacerInfo* const racer = GameDatabase::GetRacer(GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_content);
				if (racer != 0)
				{
					const unsigned int asset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager
						->GetAssetByDisplayName(racer->m_pDisplayName);
					if (!IsCharacterAnimationPlaying())
					{
						PlayCharacterAnimation(asset);
					}
					else
					{
						StopCharacterAnimation();
					}
				}
				m_characterUnlock = 0;
			}
			if (m_nextChapter != 0)
			{
				m_credits = 1;
				m_bGoToChapterSelect = false;
				m_bReturnToWorldTourSelectEvent = true;
				m_idleTime = 0.0f;
				NextState();
			}
			if (m_bGoToChapterSelect)
			{
				m_back = 1;
				m_idleTime = 0.0f;
				NextState();
				return;
			}
			OverrideDetails(false);
			cUnlockPopupHelper::m_bJustTriggeredUnlockPopup = false;
		}
		if (cLicence::m_bTriggeredLicence)
		{
			return;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
		if (m_state != kSceneState_Update)
		{
			return;
		}
		const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
		if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
		{
			// confirm on the selected node
			m_idleTime = 0.0f;
			WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
			if ((chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Event") && chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked != 0))
			{
				const unsigned int mode = chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_pEvent->m_eventType;
				// the announcer names the event type
				if (mode == Hash("SingleRace"))
				{
					Announcer::PlayAnnouncerShout(HASH_Mode_Race, 0, 0, 2000);
				}
				else if (mode == Hash("BoostChallenge"))
				{
					Announcer::PlayAnnouncerShout(HASH_Mode_BoostChallenge, 0, 0, 2000);
				}
				else if (mode == Hash("RingRace"))
				{
					Announcer::PlayAnnouncerShout(HASH_Mode_RingRace, 0, 0, 2000);
				}
				else if (mode == Hash("DriftChallenge"))
				{
					Announcer::PlayAnnouncerShout(HASH_Mode_DriftChallenge, 0, 0, 2000);
				}
				else if (mode == Hash("Pursuit"))
				{
					Announcer::PlayAnnouncerShout(HASH_Mode_Pursuit, 0, 0, 2000);
				}
				else if (mode == Hash("Overtake"))
				{
					Announcer::PlayAnnouncerShout(HASH_Mode_TrafficAttack, 0, 0, 2000);
				}
				else if (mode == Hash("Versus"))
				{
					Announcer::PlayAnnouncerShout(HASH_Versus_Intro, 0, 0, 2000);
				}
				else if (mode == Hash("HotLapWT"))
				{
					Announcer::PlayAnnouncerShout(HASH_Sprint, 0, 0, 2000);
				}
				else if (mode == Hash("BoostRace"))
				{
					Announcer::PlayAnnouncerShout(HASH_Announcer_BoostRace, 0, 0, 2000);
				}
				else if (mode == Hash("BattleRace"))
				{
					Announcer::PlayAnnouncerShout(HASH_Announcer_BattleRace, 0, 0, 2000);
				}
				::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
				NextState();
			}
			else if ((chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Casino") && chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked != 0))
			{
				::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
				m_updateStep = kStep_FruitMachine;
				return;
			}
			else if ((chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("WarpGate") && chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked != 0))
			{
				::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
				::cProgressUnlockHelpers::UnlockNextWorldTourItems(true, false, false);
				if (::cProgressUnlockHelpers::GetNumberOfFrontendUnlocks() == 0)
				{
					m_warpGate = 1;
					NextState();
					return;
				}
				sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index + 1);
				const unsigned int end = Hash("UNLOCK_ANIM_END");
				const unsigned int start = Hash("UNLOCK_ANIM_START");
				const unsigned int hash = Hash(name);
				ToolSceneManager()->PlayObjectAnimByHash(hash, start, end, PLAYBACK_LINEAR, true);
				m_warpUnlocking = 1;
			}
			else
			{
				if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType != Hash("Event") && chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked != 0)
				{
					// a gate / pack / character node with enough stars opens
					if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gateCriteria <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) &&
						!::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(
							cWorldTourChapterSelect::m_uiSelectedChapter,
							m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter], false))
					{
						sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_index + 1);
						const unsigned int end = Hash("UNLOCK_ANIM_END");
						const unsigned int start = Hash("UNLOCK_ANIM_START");
						const unsigned int hash = Hash(name);
						ToolSceneManager()->PlayObjectAnimByHash(hash, start, end, PLAYBACK_LINEAR, true);
						if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Gate"))
						{
							PlayAppropriate3dPadlockAnim(true);
						}
					}
					CheckFurtherIslandUnlock();
				}
			}
			if (chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Character") &&
				chapter->m_nodes[m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gateCriteria <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()))
			{
				m_characterUnlock = 1;
			}
			if (cWorldTourChapterSelect::m_uiSelectedChapter == 5 &&
				chapter->m_nodes[m_uiSelectedEvent[5]].m_endNode != 0)
			{
				m_nextChapter = 1;
			}
		}
		else if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
		{
			// back
			m_idleTime = 0.0f;
			m_back = 1;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
			NextState();
		}
		else if ((buttons & ::cFrontEndManager::Button_Right) != 0)
		{
			m_idleTime = 0.0f;
			CheckAndMoveCam(WTBaseNodeInfo::kLink_Right, false);
		}
		else if ((buttons & ::cFrontEndManager::Button_Left) != 0)
		{
			m_idleTime = 0.0f;
			CheckAndMoveCam(WTBaseNodeInfo::kLink_Left, false);
		}
		else if ((buttons & ::cFrontEndManager::Button_Up) != 0)
		{
			m_idleTime = 0.0f;
			CheckAndMoveCam(WTBaseNodeInfo::kLink_Up, false);
		}
		else if ((buttons & ::cFrontEndManager::Button_Down) != 0)
		{
			m_idleTime = 0.0f;
			CheckAndMoveCam(WTBaseNodeInfo::kLink_Down, false);
		}
		else if ((buttons & ::cFrontEndManager::Button_Y) != 0)
		{
			// the licence screen
			m_idleTime = 0.0f;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
			::cLicence::SetLicenceType(false, 0);
			::cLicence* const licence = new (kMemAlloc) ::cLicence();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
		}
		else
		{
			m_idleTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_idleTime;
			if (m_idleTime > kIdlePromptTime)
			{
				Announcer::PlayAnnouncerShout(HASH_Event_Select, 0, 0, 2000);
				m_idleTime = 0.0f;
			}
		}
		Update2dMove();
	}

	if (m_updateStep == kStep_FruitMachine)
	{
		if (g_ASNProfile->m_retries == 0)
		{
			if (ToolSceneManager()->IsSceneCreated(Hash("FRUIT_MACHINE")) == 0)
			{
				ToolSceneManager()->CreateScene(Hash("FRUIT_MACHINE"), true, 0);
				ToolSceneManager()->CreateScene(Hash("FRUIT_MACHINE_LOADING_ICON"), true, 0);
				g_ASNProfile->m_retries = ::stFrontEndExposedGlobals::GetInstance()->m_wTCooldownEvents;
			}
			const unsigned int back = Hash("BACK");
			bar->SetText(Hash("MENUSCENE"), 0, false, 1, false, "{B}", back, 0);
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetupFruitMachineScene() == 0)
			{
				m_updateStep = kStep_FruitMachineClosing;
			}
			else
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetupFruitMachineBackground(0, 0, 1);
				m_updateStep = kStep_FruitMachineSpin;
			}
		}
		else
		{
			m_updateStep = kStep_Input;
		}
	}
	if (m_updateStep == kStep_FruitMachineSpin)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasFinishedFruitMachine() == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FruitMachineHandler();
		}
		else
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("OFF");
				const unsigned int startHash = Hash("ON");
				scenes->PlayObjectAnimByHash(Hash("FRUIT_MACHINE\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("KEYFRAME_0");
				const unsigned int startHash = Hash("KEYFRAME_4");
				scenes->PlayObjectAnimByHash(Hash("FRUIT_MACHINE\\GRAD_BKG"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int endHash = Hash("OFF_END");
				const unsigned int startHash = Hash("OFF_START");
				scenes->PlayObjectAnimByHash(Hash("FRUIT_MACHINE_LOADING_ICON\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
			}
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			const unsigned int licence = Hash("LICENCE");
			const unsigned int back = Hash("BACK");
			const unsigned int select = Hash("SELECT");
			bar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
			// the tokens won
			const unsigned int tokens = g_ASNProfile->m_experience;
			SceneManager* const scenes = ToolSceneManager();
			const char* const text = scenes->GetTextString(Hash("EVENT_SELECT_NEW"), Hash("TOKENS_EARNED"));
			CSizedStringGen* const tokensText = m_pTokens;
			sprintf_s(tokensText->m_pBuffer, 0x32, "%d %s", tokens, text);
			ToolSceneManager()->ChangeTextObjectString(Hash("EVENT_SELECT_NEW\\TOKEN_EARNED"), static_cast<CStringGenerator*>(tokensText));
			m_updateStep = kStep_FruitMachineClosing;
		}
	}
	if (m_updateStep == kStep_FruitMachineClosing)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("FRUIT_MACHINE\\MAINGROUP")) != 0)
		{
			ToolSceneManager()->KillScene(Hash("FRUIT_MACHINE"));
			ToolSceneManager()->KillScene(Hash("FRUIT_MACHINE_LOADING_ICON"));
			bar->TriggerOn(false, true, true, true, 0, 0);
			m_updateStep = kStep_Input;
		}
	}
	if (m_updateStep == kStep_Movie)
	{
		// a cut-scene movie: back to the map when it ends or is skipped
		MoviePlayer2::Update();
		const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
		if (MoviePlayer2::IsMovieStopped() || (buttons & ::cFrontEndManager::Button_Accept) != 0)
		{
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			ToolSceneManager()->ShowScene(Hash("EVENT_SELECT_NEW"));
			ToolSceneManager()->ShowScene(Hash("STAR_PANEL"));
			ToolSceneManager()->ShowScene(Hash("GRADS"));
			ToolSceneManager()->ShowScene(Hash("BUTTON_BAR"));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->RestartAllAudioFromStopDontRestart();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
			m_updateStep = kStep_Input;
			return;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UpdateNavigationAnimation();
	UpdateCharacterAnimation();
}

// Jumps the selection straight to a node (touch / pointer), when it is open.
void cWorldTourSelectEvent::MoveDirectlyToNode(unsigned int target)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating())
	{
		return;
	}
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	if (target == WTBaseNodeInfo::kLink_None || chapter->m_nodes[target].m_unlocked == 0)
	{
		return;
	}
	const bool forward = chapter->m_nodes[target].m_gridX >= GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_gridX;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	if (forward)
	{
		::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
		const unsigned int to = GetAbsoluteIslandLocator(target);
		islands->AttachAssetsForNavigation(GetIslandLocator(9), to);
	}
	else
	{
		::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
		const unsigned int to = GetIslandLocator(9);
		islands->AttachAssetsForNavigation(GetAbsoluteIslandLocator(target), to);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(forward);
	// the node being left: its highlight goes off and its stars and lock are redrawn
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
		WTBaseNodeInfo* const node = &GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
		const int number = node->m_index + 1;
		char name[50];
		sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_GROUP_%d", number);
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("HILITE_ON_START");
			const unsigned int startHash = Hash("HILITE_ON_END");
			scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, false);
		}
		if (GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_islandType == Hash("Event"))
		{
			sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\STARS_NUMBER_%d", number);
			if (g_ASNProfile->m_allStarClass != 0)
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("4_OPTIONS"), Hash("4_OPTIONS"), PLAYBACK_LINEAR, true);
			}
			else
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, true);
			}
			const unsigned int earned = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_stars;
			for (unsigned int star = 0; star < 4; ++star)
			{
				sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_STAR_%d_%d", star + 1, number);
				{
					SceneManager* const scenes = ToolSceneManager();
					if (star >= earned)
					{
						scenes->PlayObjectAnimByHash(Hash(name), Hash("UNEARNED"), Hash("UNEARNED"), PLAYBACK_LINEAR, true);
					}
					else
					{
						scenes->PlayObjectAnimByHash(Hash(name), Hash("EARNED"), Hash("EARNED"), PLAYBACK_LINEAR, true);
					}
				}
				if (star == 3 && g_ASNProfile->m_allStarClass == 0)
				{
					ToolSceneManager()->HideObject(Hash(name), true);
					ToolSceneManager()->SetObjectLockState(Hash(name), true);
				}
				else
				{
					ToolSceneManager()->SetObjectLockState(Hash(name), false);
					{
						SceneManager* const scenes = ToolSceneManager();
						scenes->ShowObject(Hash(name), true);
					}
				}
			}
		}
		sprintf_s(name, 0x32, "EVENT_SELECT_NEW\\NODE_LOCK_%d", number);
		const bool locked = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]].m_unlocked == 0 ||
			!::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(
				cWorldTourChapterSelect::m_uiSelectedChapter,
				cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter], false);
		if (locked)
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int end = Hash("LOCKED");
				const unsigned int start = Hash("LOCKED");
				scenes->PlayObjectAnimByHash(Hash(name), start, end, PLAYBACK_LINEAR, true);
			}
		}
		else
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int end = Hash("UNLOCKED");
				const unsigned int start = Hash("UNLOCKED");
				scenes->PlayObjectAnimByHash(Hash(name), start, end, PLAYBACK_LINEAR, true);
			}
		}
		(void)chapter;
	}
	m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter] = target;
	Trigger2dMove(WTBaseNodeInfo::kLink_None);
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
}

// a node's touch area (0xFF00 + the node index): the selected node is pressed with "select", a
// neighbour with the button of its link, and any other node within a grid step is moved to directly
void cWorldTourSelectEvent::TouchMenu_AreaPressed(unsigned int id)
{
	const unsigned int group = id >> 8;
	const unsigned int index = id & 0xFF;
	if (group != 0xFF)
	{
		return;
	}
	const unsigned int selected = m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter];
	if (index == selected)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
		return;
	}
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	const unsigned int dx = static_cast<unsigned int>(static_cast<int>(chapter->m_nodes[selected].m_gridX) - static_cast<int>(chapter->m_nodes[index].m_gridX)) + 1;
	const unsigned int dy = static_cast<unsigned int>(static_cast<int>(chapter->m_nodes[selected].m_gridY) - static_cast<int>(chapter->m_nodes[index].m_gridY)) + 1;
	unsigned int buttons[4];
	buttons[0] = 2;
	buttons[1] = 4;
	buttons[2] = 8;
	buttons[3] = 0x10;
	if (dx <= 2 && dy <= 2)
	{
		for (unsigned int link = 0; link < 4; ++link)
		{
			if (index == chapter->m_nodes[selected].m_links[link] && chapter->m_nodes[selected].m_gridCodes[link] != WTBaseNodeInfo::kLink_None)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, buttons[link]);
				return;
			}
		}
		MoveDirectlyToNode(index);
	}
}
