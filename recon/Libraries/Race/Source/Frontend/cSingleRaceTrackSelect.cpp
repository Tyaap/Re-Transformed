// The single race track selection: the grid of the ten grand prix trophies (ALT_GP_SELECT, an eleventh
// cell for the unlocked DLC tracks when there are any), then the four tracks of the chosen one
// (ALT_TRACK_SELECT) with the track's island shown in 3D. The statics m_uiSelectedSR / m_uiSelectedSRTrack
// hold the highlighted cells. Update step: 0 the grid, 1 switching to the tracks, 2 waiting for the
// transition, 3 the tracks, 4 back to the grid, 5 waiting for the transition. A flag is set when the screen
// is left backwards; the idle time (the announcer repeats the prompt after 30 seconds), the name of the
// group whose animation ends the screen and the track whose island is shown are kept.
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cButtonBar.h"
#include "cCareerMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cPartyPlayTrackSelect.h"
#include "cSingleRaceDiffSelect.h"
#include "cSingleRaceTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "GPEventInfo.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SumoPlatform/Common/SumoFriendList.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "cASNProfile.h"
#include "cCharacterSelectMulti.h"
#include "cMiniLeaderboard.h"
#include "HotLapGhostData.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SumoNetOnlineId.h"
#include "TimeAttackBoardCache.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	enum
	{
		kStep_Grid = 0,
		kStep_ToTracks = 1,
		kStep_TracksTransition = 2,
		kStep_Tracks = 3,
		kStep_ToGrid = 4,
		kStep_GridTransition = 5
	};
}

unsigned int cSingleRaceTrackSelect::m_uiSelectedSR;  // 0x00C53710
unsigned int cSingleRaceTrackSelect::m_uiSelectedSRTrack;  // 0x00C53714

cSingleRaceTrackSelect::cSingleRaceTrackSelect()
{
	m_idleTime = 0.0f;
	m_goBack = 0;
	m_pShownTrack = 0;
}

// on to the difficulty selection, or back to the career menu
void cSingleRaceTrackSelect::Finish()
{
	if (m_goBack != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 0;
		cCareerMenu* const scene = new cCareerMenu();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCareerMenu", scene, 3);
		return;
	}
	// (the DLC cell and the grand prix build the same scene)
	if (m_uiSelectedSR != kDlcGP)
	{
		cSingleRaceDiffSelect* const scene = new cSingleRaceDiffSelect();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cSingleRaceDiffSelect", scene, 3);
	}
	else
	{
		cSingleRaceDiffSelect* const scene = new cSingleRaceDiffSelect();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cSingleRaceDiffSelect", scene, 3);
	}
}

// the highlighted track's record
TrackInfo* cSingleRaceTrackSelect::GetSelectedTrack()
{
	if (m_uiSelectedSR == kDlcGP)
	{
		// (here the DLC cells count once per track)
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		if (tracks.size() == 0)  // not in the original: the test
		{
			return 0;
		}
		unsigned int index = tracks.size() - 1;
		if (m_uiSelectedSRTrack < index)
		{
			index = m_uiSelectedSRTrack;
		}
		return GameDatabase::GetTrack(tracks[index]->m_nameHash);
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const gp = gps[m_uiSelectedSR];
	// (the grand prix lists the first seaside hill; the single race one is the second)
	if (static_cast<unsigned int>(gp->m_events[m_uiSelectedSRTrack].m_track) == Hash("seasidehill"))
	{
		gp->m_events[m_uiSelectedSRTrack].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	return GameDatabase::GetTrack(static_cast<unsigned int>(gp->m_events[m_uiSelectedSRTrack].m_track));
}

// hides the info and time attack objects, the track options 5 to 8 and the track icons 1 to 4
void cSingleRaceTrackSelect::HideAllTrackStuff()
{
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\PARTYPLAY_INFO"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TIME_ATTACK_ONLINE"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TIME_ATTACK_STATS"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_5"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_6"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_7"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_8"), true);
	char name[50];
	for (int i = 1; i <= 4; ++i)
	{
		sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_FIRST_ICON_%d", i);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_PROGRESS_ICON_%d", i);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
}

// whether a grand prix's track (or its mirrored version) is unlocked
int cSingleRaceTrackSelect::IsTrackSelectable(unsigned int gp, unsigned int track)
{
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const cup = gps[gp];
	const unsigned int index = track;
	if (static_cast<unsigned int>(cup->m_events[index].m_track) == Hash("seasidehill"))
	{
		cup->m_events[index].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	TrackInfo* const record = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[index].m_track));
	if (record == 0)
	{
		return 0;
	}
	return (!cup->m_events[index].m_mirrored ? record->m_unlocked : record->m_mirrorUnlocked) != 0 ? 1 : 0;
}

// whether any of a grand prix's tracks (or mirrored tracks) is unlocked
int cSingleRaceTrackSelect::IsGPSelectable(unsigned int gp)
{
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	const GPInfo* const cup = gps[gp];
	for (unsigned int track = 0; track < kTracksPerGP; ++track)
	{
		unsigned int hash = static_cast<unsigned int>(cup->m_events[track].m_track);
		hash = hash == Hash("seasidehill") ? Hash("seasidehill2") : hash;
		const TrackInfo* const record = GameDatabase::GetTrack(hash);
		if (record != 0 && (!cup->m_events[track].m_mirrored ? record->m_unlocked : record->m_mirrorUnlocked) != 0)
		{
			return 1;
		}
	}
	return 0;
}

// fills the four track cells of the highlighted grand prix, in the trophy grid's preview
// (gpScene) or on the track selection: names, icons, locks and "new" notifications
void cSingleRaceTrackSelect::OverrideTrackTextures(bool gpScene)
{
	const char* const titleFormat = gpScene ? "ALT_GP_SELECT\\TRACK_TITLE_TEXT_%d" : "ALT_TRACK_SELECT\\TRACK_TITLE_TEXT_%d";
	const char* const iconFormat = gpScene ? "ALT_GP_SELECT\\TRACK_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_ICON_%d";
	const char* const firstFormat = gpScene ? "ALT_GP_SELECT\\TRACK_FIRST_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_FIRST_ICON_%d";
	char name[50];
	const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
	if (m_uiSelectedSR == kDlcGP)
	{
		const unsigned int cells = tracks.size() * 2;
		for (unsigned int cell = 1; cell <= kTracksPerGP; ++cell)
		{
			if (cell - 1 >= cells)
			{
				sprintf_s(name, sizeof(name), gpScene ? "ALT_GP_SELECT\\TRACK_OPTION_%d" : "ALT_TRACK_SELECT\\TRACK_OPTION_%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
				continue;
			}
			TrackInfo* const track = tracks[(cell - 1) >> 1];
			const bool mirrored = ((cell - 1) & 1) != 0;
			sprintf_s(name, sizeof(name), titleFormat, cell);
			ToolSceneManager()->ChangeTextObjectString(Hash(name), Hash(track->m_pSumoToolRefString), Hash("BUTTON_BAR"));
			sprintf_s(name, sizeof(name), iconFormat, cell);
			if (mirrored)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), static_cast<unsigned int>(track->m_dLCTrackImageMirrorHash));
			}
			else
			{
				ToolSceneManager()->SetNewTexture(Hash(name), static_cast<unsigned int>(track->m_trackImageHash));
			}
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION_%d_LOCKED", cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), firstFormat, cell);
			const bool isNew = mirrored ? track->m_mirrorUnlocked != 0 && track->m_mirrorNew != 0
				: track->m_unlocked != 0 && track->m_new != 0;
			if (isNew)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash(name), true);
			}
		}
		return;
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPEventInfo* slot = gps[m_uiSelectedSR]->m_events;
	for (unsigned int cell = 1; cell <= kTracksPerGP; ++cell, ++slot)
	{
		sprintf_s(name, sizeof(name), titleFormat, cell);
		ToolSceneManager()->ChangeTextObjectString(Hash(name), static_cast<unsigned int>(slot->m_trackNameHash),
			Hash("BUTTON_BAR"));
		sprintf_s(name, sizeof(name), iconFormat, cell);
		ToolSceneManager()->SetNewTexture(Hash(name), static_cast<unsigned int>(slot->m_trackImageHash));
		if (IsTrackSelectable(m_uiSelectedSR, cell - 1) == 0)
		{
			if (!gpScene)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Track_LockedGlass.tga"));
			}
			else
			{
				ToolSceneManager()->HideObject(Hash(name), true);
				sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION_%d_LOCKED", cell);
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
		}
		else if (gpScene)
		{
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION_%d_LOCKED", cell);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		sprintf_s(name, sizeof(name), firstFormat, cell);
		TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(slot->m_track));
		bool isNew = false;
		if (track != 0)
		{
			isNew = !slot->m_mirrored
				? track->m_unlocked != 0 && track->m_new != 0
				: track->m_mirrorUnlocked != 0 && track->m_mirrorNew != 0;
		}
		if (isNew)
		{
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
			ToolSceneManager()->ShowObject(Hash(name), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(name), true);
		}
	}
}

// the trophy grid's notifications: the DLC cell counts its new tracks, a grand prix shows an
// exclamation mark when new
void cSingleRaceTrackSelect::HideAllGpStuff()
{
	ToolSceneManager()->ShowObject(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), true);
	ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\PARTYPLAY_INFO"), true);
	ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\TIME_ATTACK_STATS"), true);
	char name[50];
	if (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() == 0)
	{
		ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\OPTION11"), true);
	}
	else
	{
		ToolSceneManager()->ShowObject(Hash("ALT_GP_SELECT\\OPTION11"), true);
		const unsigned int count = FeGameDatabaseHelpers::GetAllUnlockedNewDLCTracks().size();
		if (count == 0)
		{
			ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\FIRST_ICON11"), true);
		}
		else if (count == 1)
		{
			ToolSceneManager()->SetNewTexture(Hash("ALT_GP_SELECT\\FIRST_ICON11"), Hash("Notification_ExclamationMark.tga"));
		}
		else if (count <= 9)
		{
			sprintf_s(name, sizeof(name), "Notification_%d.tga", count);
			ToolSceneManager()->SetNewTexture(Hash("ALT_GP_SELECT\\FIRST_ICON11"), Hash(name));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash("ALT_GP_SELECT\\FIRST_ICON11"), Hash("Notification_9Plus.tga"));
		}
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	char icon[50];
	for (unsigned int gp = 0; gp < kNumGPs; ++gp)
	{
		sprintf_s(icon, sizeof(icon), "ALT_GP_SELECT\\FIRST_ICON%d", gp + 1);
		if (FeGameDatabaseHelpers::IsGPUnlockedByIndex(gp) && FeGameDatabaseHelpers::IsGPNewByIndex(gp) != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(icon), Hash("Notification_ExclamationMark.tga"));
			ToolSceneManager()->ShowObject(Hash(icon), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(icon), true);
		}
		if (gp < 4)
		{
			sprintf_s(icon, sizeof(icon), "ALT_GP_SELECT\\TRACK_PROGRESS_ICON_%d", gp + 1);
			ToolSceneManager()->HideObject(Hash(icon), true);
		}
	}
	OverrideTrackTextures(true);
}

// the highlighted track (or its mirrored version) is no longer new
void cSingleRaceTrackSelect::SetTrackNewToFalse()
{
	if (m_uiSelectedSR == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		// not in the original: the test of the index
		TrackInfo* const track = (m_uiSelectedSRTrack >> 1) < tracks.size() ? tracks[m_uiSelectedSRTrack >> 1] : 0;
		if (track != 0)
		{
			if ((m_uiSelectedSRTrack & 1) == 0)
			{
				if (track->m_new)
				{
					track->m_new = false;
				}
			}
			else if (track->m_mirrorNew)
			{
				track->m_mirrorNew = false;
			}
		}
		return;
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const gp = gps[m_uiSelectedSR];
	if (static_cast<unsigned int>(gp->m_events[m_uiSelectedSRTrack].m_track) == Hash("seasidehill"))
	{
		gp->m_events[m_uiSelectedSRTrack].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(gp->m_events[m_uiSelectedSRTrack].m_track));
	if (track != 0)
	{
		if (!gp->m_events[m_uiSelectedSRTrack].m_mirrored)
		{
			if (track->m_new)
			{
				track->m_new = false;
			}
		}
		else if (track->m_mirrorNew)
		{
			track->m_mirrorNew = false;
		}
	}
}

// swings the 3D view from the island shown to the highlighted track's (forward or back)
void cSingleRaceTrackSelect::AttachIslands(bool forward)
{
	TrackInfo* const track = GetSelectedTrack();
	if (track == 0 || m_pShownTrack == 0)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	const unsigned int from = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(m_pShownTrack->m_pDisplayName);
	const unsigned int to = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(track->m_pDisplayName);
	if (forward)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(from, to);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(to, from);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(forward);
	m_pShownTrack = track;
}

// shows the highlighted track's island alone
void cSingleRaceTrackSelect::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayFrontEndShotCamera();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	TrackInfo* const track = GetSelectedTrack();
	if (track == 0)
	{
		return;
	}
	const unsigned int asset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(track->m_pDisplayName);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(asset, c3dManager::kNoAsset);
	m_pShownTrack = track;
}

// the trophies (locked ones get the lock picture), then the highlighted grand prix's tracks
void cSingleRaceTrackSelect::OverrideTrophyTextures()
{
	char object[50];
	char texture[50];
	for (unsigned int gp = 0; gp < 5; ++gp)
	{
		sprintf_s(object, sizeof(object), "ALT_GP_SELECT\\TROPHY%d", gp + 1);
		sprintf_s(texture, sizeof(texture), "Trophy_GP%d.tga", gp + 1);
		ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture));
		if (IsGPSelectable(gp) == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("Trophy_Locked.tga"));
		}
		sprintf_s(object, sizeof(object), "ALT_GP_SELECT\\TROPHY%d", gp + 6);
		sprintf_s(texture, sizeof(texture), "Trophy_GP%d_Mirror.tga", gp + 1);
		ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture));
		if (IsGPSelectable(gp + 5) == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("Trophy_Locked.tga"));
		}
	}
	OverrideTrackTextures(true);
}

// moves the trophy grid highlighter (2 / 4 the other row or the DLC cell, 8 left, 0x10 right,
// wrapping inside the row of five; 0 just redraws it)
void cSingleRaceTrackSelect::Navigate(unsigned int direction)
{
	unsigned int pos = m_uiSelectedSR;
	if (direction != 0)
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Up:
			if (pos <= 4)
			{
				pos = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0 ? kDlcGP : pos + 5;
			}
			else
			{
				pos = pos == kDlcGP ? 7 : pos - 5;
			}
			break;
		case cFrontEndManager::Button_Down:
			if (pos <= 4)
			{
				pos += 5;
			}
			else if (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() == 0)
			{
				pos -= 5;
			}
			else
			{
				pos = pos != kDlcGP ? kDlcGP : 2;
			}
			break;
		case cFrontEndManager::Button_Left:
			if (pos == kDlcGP)
			{
				return;
			}
			pos = pos == 0 ? 4 : (pos == 5 ? 9 : pos - 1);
			break;
		case cFrontEndManager::Button_Right:
			if (pos == kDlcGP)
			{
				return;
			}
			pos = pos == 4 ? 0 : (pos == 9 ? 5 : pos + 1);
			break;
		}
		if (m_uiSelectedSR != kDlcGP)
		{
			// the highlighted grand prix is no longer new
			const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
			GPInfo* const gp = gps[m_uiSelectedSR];
			if (gp->m_new)
			{
				gp->m_new = false;
			}
		}
	}
	m_uiSelectedSR = pos;
	char name[50];
	sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
	// the highlight animation of a direction, played on an object
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, false);
	}
	else
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, false);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, false);
			break;
		case cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, false);
			break;
		case cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, false);
			break;
		}
	}
	const unsigned int cells = (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0 ? kNumGPs + 1 : kNumGPs);
	for (unsigned int option = 0; option < cells; ++option)
	{
		sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION%d", option + 1);
		if (direction == 0)
		{
			if (option == m_uiSelectedSR)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON_END"), Hash("ON_END"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == m_uiSelectedSR)
		{
			switch (direction)
			{
			case cFrontEndManager::Button_Left:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Right:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Down:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Up:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
				break;
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON_END"), Hash("ON_END"), PLAYBACK_LINEAR, true);
		}
	}
	if (direction != 0)
	{
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
	HideAllGpStuff();
}

void cSingleRaceTrackSelect::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 0;
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		ToolSceneManager()->CreateScene(Hash("ALT_GP_SELECT"), true, 0);
		OverrideTrophyTextures();
		HideAllGpStuff();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->ChangeTextObjectString(Hash("ALT_GP_SELECT\\TITLE_11"), Hash("WII_DLC_INFO"));
		Navigate(0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("SINGLE_RACE"), Hash("SUBHEADER_SINGLERACETRACKSELECT"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		const unsigned int cells = (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0 ? kNumGPs + 1 : kNumGPs);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		// the trophy cells (ids 0..), the track cells (ids 0x100.., added twice), the middle back
		// area and the 3D view's pointer area
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_GP_SELECT\\BACKER%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, cells, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_TRACK_SELECT\\TRACK_BACK_%d"), 0x100, 1,
			::cTouchMenuArea::AreaType_Touch, kTracksPerGP, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_TRACK_SELECT\\TRACK_BACK_%d"), 0x100, 1,
			::cTouchMenuArea::AreaType_Touch, kTracksPerGP, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("ALT_GP_SELECT\\MIDD_BACK"),
			::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"),
			::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		const unsigned int licence = Hash("LICENCE");
		const unsigned int back = Hash("BACK");
		const unsigned int select = Hash("SELECT");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\MAINGROUP")) && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			Announcer::PlayAnnouncerShout(HASH_Track_Select, 0, 0, 2000);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			NextState();
		}
	}
}

void cSingleRaceTrackSelect::Update()
{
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

	// the trophy grid
	if (m_updateStep == kStep_Grid)
	{
		if ((buttons & cFrontEndManager::Button_Accept) != 0)
		{
			if (m_uiSelectedSR == kDlcGP || IsGPSelectable(m_uiSelectedSR) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				if (m_uiSelectedSR == kDlcGP)
				{
					m_uiSelectedSRTrack = 0;
				}
				Navigate(0);
				m_idleTime = 0.0f;
				m_updateStep = kStep_ToTracks;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
			}
		}
		else
		{
			bool resetIdle = true;
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				m_goBack = 1;
				PlaySound(kSound_Back, OutputRouting_Main);
				NextState();
			}
			else if ((buttons & cFrontEndManager::Button_Right) != 0)
			{
				if (m_uiSelectedSR != kDlcGP)
				{
					Navigate(cFrontEndManager::Button_Right);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Left) != 0)
			{
				if (m_uiSelectedSR != kDlcGP)
				{
					Navigate(cFrontEndManager::Button_Left);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Up) != 0)
			{
				Navigate(cFrontEndManager::Button_Up);
			}
			else if ((buttons & cFrontEndManager::Button_Down) != 0)
			{
				Navigate(cFrontEndManager::Button_Down);
			}
			else if ((buttons & cFrontEndManager::Button_Y) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				cLicence::SetLicenceType(false, 0);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
			else
			{
				m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
				if (!(m_idleTime > kIdlePromptTime))
				{
					resetIdle = false;
				}
				else
				{
					Announcer::PlayAnnouncerShout(HASH_Track_Select, 0, 0, 2000);
				}
			}
			if (resetIdle)
			{
				m_idleTime = 0.0f;
			}
		}
	}

	// the trophy grid has gone: on to the track selection and its island
	if (m_updateStep == kStep_ToTracks)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP")))
		{
			ToolSceneManager()->KillScene(Hash("ALT_GP_SELECT"));
			ToolSceneManager()->CreateScene(Hash("ALT_TRACK_SELECT"), true, 0);
			ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
			OverrideTrackTextures(false);
			HideAllTrackStuff();
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\MAINGROUP"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			const unsigned int pos = m_uiSelectedSRTrack;
			if (m_uiSelectedSR != kDlcGP || pos + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
			{
				m_uiSelectedSRTrack = pos;
				char name[50];
				sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
				for (unsigned int option = 0; option < kTracksPerGP; ++option)
				{
					sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
					if (option == m_uiSelectedSRTrack)
					{
						ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
					}
					else
					{
						ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
					}
				}
				OverrideTrackTextures(false);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
			Setup3dScene();
			m_updateStep = kStep_TracksTransition;
		}
	}
	if (m_updateStep == kStep_TracksTransition && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		m_updateStep = kStep_Tracks;
	}

	// the track selection
	if (m_updateStep == kStep_Tracks)
	{
		const unsigned int pos = m_uiSelectedSRTrack;
		if ((buttons & cFrontEndManager::Button_Accept) != 0)
		{
			if (m_uiSelectedSR == kDlcGP)
			{
				const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
				if ((m_uiSelectedSRTrack >> 1) >= tracks.size())  // not in the original: the test of the index
				{
					return;
				}
				TrackInfo* const track = tracks[m_uiSelectedSRTrack >> 1];
				if ((m_uiSelectedSRTrack & 1) != 0)
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored = true;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound =
						Announcer::PlayAnnouncerShout(track->m_announcerNameMirrorHash, 0, 0, 2000);
				}
				else
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored = false;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound =
						Announcer::PlayAnnouncerShout(track->m_announcerNameHash, 0, 0, 2000);
				}
				PlaySound(kSound_Select, OutputRouting_Main);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 1;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pDlcTrack = track;
				SetTrackNewToFalse();
				NextState();
				m_idleTime = 0.0f;
			}
			else if (IsTrackSelectable(m_uiSelectedSR, m_uiSelectedSRTrack) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				SetTrackNewToFalse();
				const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
				GPEventInfo* const slot = &gps[m_uiSelectedSR]->m_events[m_uiSelectedSRTrack];
				if (static_cast<unsigned int>(slot->m_track) == Hash("seasidehill"))
				{
					slot->m_track = static_cast<int>(Hash("seasidehill2"));
				}
				TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(slot->m_track));
				if (track != 0)
				{
					const unsigned int shout = !slot->m_mirrored ? track->m_announcerNameHash : track->m_announcerNameMirrorHash;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound = Announcer::PlayAnnouncerShout(shout, 0, 0, 2000);
				}
				NextState();
				m_idleTime = 0.0f;
			}
		}
		else
		{
			bool resetIdle = true;
			// the track cells are two rows of two: left and right move one cell, up and down move between the rows;
			// moving right / down swings the islands forward, left / up back
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				// back to the trophy grid
				SetTrackNewToFalse();
				PlaySound(kSound_Back, OutputRouting_Main);
				ToolSceneManager()->KillScene(Hash("ALT_TRACK_SELECT"));
				ToolSceneManager()->CreateScene(Hash("ALT_GP_SELECT"), true, 0);
				ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
				OverrideTrophyTextures();
				HideAllGpStuff();
				ToolSceneManager()->ChangeTextObjectString(Hash("ALT_GP_SELECT\\TITLE_11"), Hash("WII_DLC_INFO"));
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"),
					Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
				Navigate(0);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
				m_updateStep = kStep_ToGrid;
			}
			else if ((buttons & cFrontEndManager::Button_Right) != 0)
			{
				if (pos != 1 && pos != 3)
				{
					if (m_uiSelectedSR != kDlcGP || pos + 2 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
					{
						SetTrackNewToFalse();
						m_uiSelectedSRTrack = pos + 1;
						char name[50];
						sprintf_s(name, sizeof(name), "POS_%d", pos + 2);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
						for (unsigned int option = 0; option < kTracksPerGP; ++option)
						{
							sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
							if (option == m_uiSelectedSRTrack)
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
							}
							else
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
							}
						}
						PlaySound(kSound_Navigate, OutputRouting_Main);
						OverrideTrackTextures(false);
					}
					if (m_uiSelectedSR != kDlcGP)
					{
						AttachIslands(true);
					}
				}
			}
			else if ((buttons & cFrontEndManager::Button_Left) != 0)
			{
				if (pos != 0 && pos != 2)
				{
					if (m_uiSelectedSR != kDlcGP || pos <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
					{
						SetTrackNewToFalse();
						m_uiSelectedSRTrack = pos - 1;
						char name[50];
						sprintf_s(name, sizeof(name), "POS_%d", pos);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("SELECT_RIGHT_START"),
							Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
						for (unsigned int option = 0; option < kTracksPerGP; ++option)
						{
							sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
							if (option == m_uiSelectedSRTrack)
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
							}
							else
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
							}
						}
						PlaySound(kSound_Navigate, OutputRouting_Main);
						OverrideTrackTextures(false);
					}
					if (m_uiSelectedSR != kDlcGP)
					{
						AttachIslands(false);
					}
				}
			}
			else if ((buttons & cFrontEndManager::Button_Up) != 0)
			{
				if (pos > 1)
				{
					if (m_uiSelectedSR != kDlcGP || pos - 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
					{
						SetTrackNewToFalse();
						m_uiSelectedSRTrack = pos - 2;
						char name[50];
						sprintf_s(name, sizeof(name), "POS_%d", pos - 1);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
						for (unsigned int option = 0; option < kTracksPerGP; ++option)
						{
							sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
							if (option == m_uiSelectedSRTrack)
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
							}
							else
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
							}
						}
						PlaySound(kSound_Navigate, OutputRouting_Main);
						OverrideTrackTextures(false);
					}
					if (m_uiSelectedSR != kDlcGP)
					{
						AttachIslands(false);
					}
				}
			}
			else if ((buttons & cFrontEndManager::Button_Down) != 0)
			{
				if (pos < 2)
				{
					if (m_uiSelectedSR != kDlcGP || pos + 3 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
					{
						SetTrackNewToFalse();
						m_uiSelectedSRTrack = pos + 2;
						char name[50];
						sprintf_s(name, sizeof(name), "POS_%d", pos + 3);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
						ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_START"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
						for (unsigned int option = 0; option < kTracksPerGP; ++option)
						{
							sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
							if (option == m_uiSelectedSRTrack)
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("START_UP_START"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
							}
							else
							{
								ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
							}
						}
						PlaySound(kSound_Navigate, OutputRouting_Main);
						OverrideTrackTextures(false);
					}
					if (m_uiSelectedSR != kDlcGP)
					{
						AttachIslands(true);
					}
				}
			}
			else if ((buttons & cFrontEndManager::Button_Y) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
			else
			{
				m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
				if (!(m_idleTime > kIdlePromptTime))
				{
					resetIdle = false;
				}
				else
				{
					Announcer::PlayAnnouncerShout(HASH_Track_Select, 0, 0, 2000);
				}
			}
			if (resetIdle)
			{
				m_idleTime = 0.0f;
			}
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UpdateNavigationAnimation();
	}

	// back on the trophy grid
	if (m_updateStep == kStep_ToGrid)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP")))
		{
			Navigate(0);
			m_updateStep = kStep_GridTransition;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
	}
	if (m_updateStep == kStep_GridTransition && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		m_updateStep = kStep_Grid;
	}
}

// area ids: 0.. the trophy cells, 0x100.. the track cells; ids 0x200.. set the highlighted track
void cSingleRaceTrackSelect::TouchMenu_AreaPressed(unsigned int area)
{
	const unsigned int kind = area >> 8;
	const unsigned int index = area & 0xFF;
	if (kind == 0)
	{
		if (m_updateStep != kStep_Grid)
		{
			return;
		}
		if (m_uiSelectedSR == index)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
			return;
		}
		m_uiSelectedSR = index;
		Navigate(0);
		return;
	}
	if (kind != 1)
	{
		if (kind == 2 && m_updateStep == kStep_Grid)
		{
			m_uiSelectedSRTrack = index;
		}
		return;
	}
	if (m_updateStep != kStep_Tracks)
	{
		return;
	}
	if (m_uiSelectedSRTrack == index)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
		return;
	}
	const bool selectable = m_uiSelectedSR == kDlcGP ? index <FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2 : IsTrackSelectable(m_uiSelectedSR, index) != 0;
	if (!selectable)
	{
		return;
	}
	if (m_uiSelectedSR == kDlcGP)
	{
		m_uiSelectedSRTrack = index;
	}
	if (m_uiSelectedSR != kDlcGP || index + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
	{
		m_uiSelectedSRTrack = index;
		char name[50];
		sprintf_s(name, sizeof(name), "POS_%d", index + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
		for (unsigned int option = 0; option < kTracksPerGP; ++option)
		{
			sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
			if (option == m_uiSelectedSRTrack)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
			}
		}
		OverrideTrackTextures(false);
	}
	if (m_uiSelectedSR != kDlcGP)
	{
		AttachIslands(true);
	}
}

void cSingleRaceTrackSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_goBack);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		char* const group = m_endGroup;
		if (m_goBack == 0)
		{
			sprintf_s(group, sizeof(m_endGroup), "ALT_TRACK_SELECT\\MAINGROUP");
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
			const unsigned int pos = m_uiSelectedSRTrack;
			if (m_uiSelectedSR != kDlcGP || pos + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
			{
				m_uiSelectedSRTrack = pos;
				char name[50];
				sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
				for (unsigned int option = 0; option < kTracksPerGP; ++option)
				{
					sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
					if (option == m_uiSelectedSRTrack)
					{
						ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
					}
					else
					{
						ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
					}
				}
				OverrideTrackTextures(false);
			}
		}
		else
		{
			sprintf_s(group, sizeof(m_endGroup), "ALT_GP_SELECT\\MAINGROUP");
			ToolSceneManager()->PlayObjectAnimByHash(Hash(group), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
			Navigate(0);
		}
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash(m_endGroup)) && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

// 0x00872900 folded into cTimeAttackSelect::ClearData on PC (identical code)
void cSingleRaceTrackSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("ALT_GP_SELECT"));
	ToolSceneManager()->KillScene(Hash("ALT_TRACK_SELECT"));
	ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
}

cSingleRaceTrackSelect::~cSingleRaceTrackSelect()
{
}
