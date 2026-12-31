// The party play track selection for the modes raced over a grand prix's tracks: first a grid of the ten
// grand prix trophies (ALT_GP_SELECT, five plus their mirrored versions, and an eleventh cell for the
// unlocked DLC tracks when there are any), then the four tracks of the chosen one (ALT_TRACK_SELECT; for
// the DLC cell every DLC track twice, normal and mirrored).
// The statics m_uiSelectedGP / m_uiSelectedGPTrack hold the highlighted cells. Update step: 0 the trophy
// grid, 1 switching to the tracks, 2 the tracks, 3 back to the grid, 10 a pop-up. A flag is set to go back
// to the network type choice (by the lost connection pop-up), another when the screen is left backwards,
// the name of the group whose animation ends the screen is kept, and the idle time (the announcer repeats
// the prompt after 30 seconds).
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cPartyPlayChooseNetType.h"
#include "cPartyPlayDiffSelect.h"
#include "cPartyPlayGameModeSelect.h"
#include "cPartyPlayTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "GPEventInfo.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SumoPlatform/Common/SumoFriendList.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cASNProfile.h"
#include "cCareerMenu.h"
#include "cCharacterSelectMulti.h"
#include "cLobby.h"
#include "cMiniLeaderboard.h"
#include "HotLapGhostData.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SumoNetOnlineId.h"
#include "TimeAttackBoardCache.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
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
		kStep_Tracks = 2,
		kStep_ToGrid = 3
	};
}

unsigned int cPartyPlayTrackSelect::m_uiSelectedGP;  // 0x00C529C8
unsigned int cPartyPlayTrackSelect::m_uiSelectedGPTrack;  // 0x00C529CC

// the lost connection pop-up's callback: leave to the net type selection
void cPartyPlayTrackSelect_NotOnlineCallback(void* data, int)  // 0x0086ABD0 folded with cPartyPlayDiffSelect_NotOnlineCallback on PC
{
	if (data != 0)
	{
		cPartyPlayTrackSelect* const scene = static_cast<cPartyPlayTrackSelect*>(data);
		scene->m_backToNetType = true;
		scene->NextState();
	}
}

cPartyPlayTrackSelect::cPartyPlayTrackSelect()
{
	m_idleTime = 0.0f;
	m_backToNetType = 0;
	m_goBack = 0;
}

// on to the difficulty selection, or back
void cPartyPlayTrackSelect::Finish()
{
	if (m_backToNetType != 0)
	{
		cPartyPlayChooseNetType* const scene = new cPartyPlayChooseNetType();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayChooseNetType", scene, 3);
	}
	else if (m_goBack != 0)
	{
		cPartyPlayGameModeSelect* const scene = new cPartyPlayGameModeSelect();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayGameModeSelect", scene, 3);
	}
	else
	{
		cPartyPlayDiffSelect* const scene = new cPartyPlayDiffSelect();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayDiffSelect", scene, 3);
	}
}

// the highlighted track (or its mirrored version) is no longer new
void cPartyPlayTrackSelect::SetTrackNewToFalse()
{
	if (m_uiSelectedGP == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		// not in the original: the test of the index
		TrackInfo* const track = (m_uiSelectedGPTrack >> 1) < tracks.size() ? tracks[m_uiSelectedGPTrack >> 1] : 0;
		if (track != 0)
		{
			if ((m_uiSelectedGPTrack & 1) == 0)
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
	GPInfo* const gp = gps[m_uiSelectedGP];
	// (the grand prix lists the first seaside hill; the party play one is the second)
	if (gp->m_events[m_uiSelectedGPTrack].m_track == Hash("seasidehill"))
	{
		gp->m_events[m_uiSelectedGPTrack].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	TrackInfo* const track = GameDatabase::GetTrack(gp->m_events[m_uiSelectedGPTrack].m_track);
	if (track != 0)
	{
		if (!gp->m_events[m_uiSelectedGPTrack].m_mirrored)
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

// the highlighted track's record
TrackInfo* cPartyPlayTrackSelect::GetSelectedTrack()
{
	if (m_uiSelectedGP == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		return (m_uiSelectedGPTrack >> 1) < tracks.size() ? tracks[m_uiSelectedGPTrack >> 1] : 0;  // not in the original: the test of the index
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const gp = gps[m_uiSelectedGP];
	if (gp->m_events[m_uiSelectedGPTrack].m_track == Hash("seasidehill"))
	{
		gp->m_events[m_uiSelectedGPTrack].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	return GameDatabase::GetTrack(gp->m_events[m_uiSelectedGPTrack].m_track);
}

// whether a grand prix's track (or its mirrored version) is unlocked
int cPartyPlayTrackSelect::IsTrackSelectable(unsigned int gp, unsigned int track)
{
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const cup = gps[gp];
	const unsigned int index = track;
	if (cup->m_events[index].m_track == Hash("seasidehill"))
	{
		cup->m_events[index].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	TrackInfo* const record = GameDatabase::GetTrack(cup->m_events[index].m_track);
	if (record == 0)
	{
		return 0;
	}
	return (!cup->m_events[index].m_mirrored ? record->m_unlocked : record->m_mirrorUnlocked) != 0 ? 1 : 0;
}

// whether any of a grand prix's tracks (or mirrored tracks) is unlocked
int cPartyPlayTrackSelect::IsGPSelectable(unsigned int gp)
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
void cPartyPlayTrackSelect::OverrideTrackTextures(bool gpScene)
{
	const char* const titleFormat = gpScene ? "ALT_GP_SELECT\\TRACK_TITLE_TEXT_%d" : "ALT_TRACK_SELECT\\TRACK_TITLE_TEXT_%d";
	const char* const iconFormat = gpScene ? "ALT_GP_SELECT\\TRACK_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_ICON_%d";
	const char* const firstFormat = gpScene ? "ALT_GP_SELECT\\TRACK_FIRST_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_FIRST_ICON_%d";
	char name[50];
	if (m_uiSelectedGP == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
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
			ToolSceneManager()->SetNewTexture(Hash(name), static_cast<unsigned int>(mirrored ? track->m_dLCTrackImageMirrorHash : track->m_trackImageHash));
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
	GPEventInfo* slot = gps[m_uiSelectedGP]->m_events;
	for (unsigned int cell = 1; cell <= kTracksPerGP; ++cell, ++slot)
	{
		sprintf_s(name, sizeof(name), titleFormat, cell);
		ToolSceneManager()->ChangeTextObjectString(Hash(name), static_cast<unsigned int>(slot->m_trackNameHash),
			Hash("BUTTON_BAR"));
		sprintf_s(name, sizeof(name), iconFormat, cell);
		ToolSceneManager()->SetNewTexture(Hash(name), static_cast<unsigned int>(slot->m_trackImageHash));
		if (IsTrackSelectable(m_uiSelectedGP, cell - 1) == 0)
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
		if (track == 0)
		{
			continue;
		}
		const bool isNew = !slot->m_mirrored
			? track->m_unlocked != 0 && track->m_new != 0
			: track->m_mirrorUnlocked != 0 && track->m_mirrorNew != 0;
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
void cPartyPlayTrackSelect::HideAllGpStuff()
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
		const char* texture = 0;
		if (FeGameDatabaseHelpers::IsGPUnlockedByIndex(gp) && FeGameDatabaseHelpers::IsGPNewByIndex(gp) != 0)
		{
			texture = "Notification_ExclamationMark.tga";
		}
		else if (gps[gp]->m_bestPositions[3] == 0)
		{
			texture = "Notification_Maxed.tga";
		}
		if (texture != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(icon), Hash(texture));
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

// moves the trophy grid highlighter (2 / 4 the other row or the DLC cell, 8 left, 0x10 right,
// wrapping inside the row of five; 0 just redraws it)
void cPartyPlayTrackSelect::Navigate(unsigned int direction)
{
	unsigned int pos = m_uiSelectedGP;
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
		if (m_uiSelectedGP != kDlcGP)
		{
			// the highlighted grand prix is no longer new
			const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
			GPInfo* const gp = gps[m_uiSelectedGP];
			if (gp->m_new)
			{
				gp->m_new = false;
			}
		}
	}
	m_uiSelectedGP = pos;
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
			if (option == m_uiSelectedGP)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON_END"), Hash("ON_END"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == m_uiSelectedGP)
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

// the trophies (locked ones get the lock picture), then the highlighted grand prix's tracks
void cPartyPlayTrackSelect::OverrideTrophyTextures()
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

void cPartyPlayTrackSelect::PreUpdate()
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
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("PARTYPLAY"), Hash("SUBHEADER_PARTYPLAYTRACKSELECT"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		unsigned int cells = kNumGPs;
		if (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0)
		{
			cells = kNumGPs + 1;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		// the trophy cells (ids 0..), the track cells (ids 0x100..) and the middle back area
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_GP_SELECT\\BACKER%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, cells, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_TRACK_SELECT\\TRACK_BACK_%d"), 0x100, 1,
			::cTouchMenuArea::AreaType_Touch, 4, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("ALT_GP_SELECT\\MIDD_BACK"),
			::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cMouseMenuHelper* const mouse = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
		mouse->m_pListener = this;
		mouse->Start();
		cTouchMenuHelper* const touch = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->Start();
		cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		const unsigned int licence = Hash("LICENCE");
		const unsigned int back = Hash("BACK");
		const unsigned int select = Hash("SELECT");
		bar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
		bar->TriggerOn(false, true, true, true, 0, 0);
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

void cPartyPlayTrackSelect::Update()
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
	if (m_updateStep != cFrontEndScene::kStep_PopUp)
	{
		if (cLicence::m_bTriggeredLicence || m_state != kSceneState_Update)
		{
			return;
		}
		if (!cPartyPlayChooseNetType::m_bIsLocal && !PartyManager::IsNetworkAvailableForAll(false) &&
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), cPartyPlayTrackSelect_NotOnlineCallback, this, -1, 0,
				0, -1, 0) != 0)
		{
			m_updateStep = cFrontEndScene::kStep_PopUp;
			return;
		}
	}

	// the trophy grid
	if (m_updateStep == kStep_Grid)
	{
		bool resetIdle = true;
		if ((buttons & cFrontEndManager::Button_Accept) != 0)
		{
			if (m_uiSelectedGP == kDlcGP)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				m_uiSelectedGPTrack = 0;
				Navigate(0);
				m_updateStep = kStep_ToTracks;
			}
			else if (IsGPSelectable(m_uiSelectedGP) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				Navigate(0);
				m_updateStep = kStep_ToTracks;
			}
			else
			{
				resetIdle = false;
			}
		}
		else if ((buttons & cFrontEndManager::Button_Cancel) != 0)
		{
			m_goBack = 1;
			PlaySound(kSound_Back, OutputRouting_Main);
			NextState();
		}
		else if ((buttons & cFrontEndManager::Button_Right) != 0)
		{
			if (m_uiSelectedGP != kDlcGP)
			{
				Navigate(cFrontEndManager::Button_Right);
			}
		}
		else if ((buttons & cFrontEndManager::Button_Left) != 0)
		{
			if (m_uiSelectedGP != kDlcGP)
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

	// the trophy grid has gone: on to the track selection
	if (m_updateStep == kStep_ToTracks)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP")))
		{
			ToolSceneManager()->KillScene(Hash("ALT_GP_SELECT"));
			ToolSceneManager()->CreateScene(Hash("ALT_TRACK_SELECT"), true, 0);
			OverrideTrackTextures(false);
			HideAllTrackStuff();
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\MAINGROUP"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			const unsigned int pos = m_uiSelectedGPTrack;
			if ((m_uiSelectedGP != kDlcGP || pos + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2))
			{
				m_uiSelectedGPTrack = pos;
				char name[50];
				sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
				for (unsigned int option = 0; option < kTracksPerGP; ++option)
				{
					sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
					if (option == m_uiSelectedGPTrack)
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
			m_updateStep = kStep_Tracks;
		}
	}

	// the track selection
	if (m_updateStep == kStep_Tracks)
	{
		const unsigned int pos = m_uiSelectedGPTrack;
		if ((buttons & cFrontEndManager::Button_Accept) != 0)
		{
			if (m_uiSelectedGP == kDlcGP)
			{
				SetTrackNewToFalse();
				const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
				if ((m_uiSelectedGPTrack >> 1) >= tracks.size())  // not in the original: the test of the index
				{
					return;
				}
				TrackInfo* const track = tracks[m_uiSelectedGPTrack >> 1];
				cLobby::m_PartyTrack = track;
				bool mirrored;
				if ((m_uiSelectedGPTrack & 1) != 0)
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored = true;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound =
						Announcer::PlayAnnouncerShout(track->m_announcerNameMirrorHash, 0, 0, 2000);
					mirrored = true;
				}
				else
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored = false;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound =
						Announcer::PlayAnnouncerShout(track->m_announcerNameHash, 0, 0, 2000);
					mirrored = false;
				}
				cLobby::m_PartyPlayEvent =
					FeGameDatabaseHelpers::GetPartyPlayEventForGameModeAndTrack(cPartyPlayGameModeSelect::m_uiModeSelectedHash, cLobby::m_PartyTrack->m_nameHash, mirrored);
				PlaySound(kSound_Select, OutputRouting_Main);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 1;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pDlcTrack = track;
				NextState();
				m_idleTime = 0.0f;
			}
			else if (IsTrackSelectable(m_uiSelectedGP, m_uiSelectedGPTrack) != 0)
			{
				SetTrackNewToFalse();
				PlaySound(kSound_Select, OutputRouting_Main);
				const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
				GPEventInfo* const slot = &gps[m_uiSelectedGP]->m_events[m_uiSelectedGPTrack];
				unsigned int hash = static_cast<unsigned int>(slot->m_track);
				if (hash == Hash("seasidehill"))
				{
					hash = Hash("seasidehill2");
				}
				TrackInfo* const track = GameDatabase::GetTrack(hash);
				if (track != 0)
				{
					const unsigned int shout = !slot->m_mirrored ? track->m_announcerNameHash : track->m_announcerNameMirrorHash;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound = Announcer::PlayAnnouncerShout(shout, 0, 0, 2000);
				}
				cLobby::m_PartyTrack = GameDatabase::GetTrack(hash);
				cLobby::m_PartyPlayEvent = FeGameDatabaseHelpers::GetPartyPlayEventForGameModeAndTrack(
					cPartyPlayGameModeSelect::m_uiModeSelectedHash, cLobby::m_PartyTrack->m_nameHash, slot->m_mirrored);
				NextState();
				m_idleTime = 0.0f;
			}
		}
		else
		{
			bool resetIdle = true;
			// the track cells are two rows of two: 2 up, 4 down, 8 left, 0x10 right
			unsigned int target = pos;
			const char* start = 0;
			const char* end = 0;
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				// back to the trophy grid
				SetTrackNewToFalse();
				PlaySound(kSound_Back, OutputRouting_Main);
				::GetSceneManager()->KillScene(Hash("ALT_TRACK_SELECT"));
				::GetSceneManager()->CreateScene(Hash("ALT_GP_SELECT"), true, 0);
				::GetSceneManager()->KillScene(Hash("POINTER_AREA"));
				::GetSceneManager()->ChangeTextObjectString(Hash("ALT_GP_SELECT\\TITLE_11"), Hash("WII_DLC_INFO"));
				OverrideTrophyTextures();
				HideAllGpStuff();
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				::GetSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"),
					Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
				Navigate(0);
				m_updateStep = kStep_ToGrid;
			}
			else if ((buttons & cFrontEndManager::Button_Right) != 0)
			{
				if (pos != 1 && pos != 3)
				{
					target = pos + 1;
					start = "SELECT_LEFT_START";
					end = "SELECT_LEFT_END";
				}
			}
			else if ((buttons & cFrontEndManager::Button_Left) != 0)
			{
				if (pos != 0 && pos != 2)
				{
					target = pos - 1;
					start = "SELECT_RIGHT_START";
					end = "SELECT_RIGHT_END";
				}
			}
			else if ((buttons & cFrontEndManager::Button_Up) != 0)
			{
				if (pos > 1)
				{
					target = pos - 2;
					start = "SELECT_DOWN_START";
					end = "SELECT_DOWN_END";
				}
			}
			else if ((buttons & cFrontEndManager::Button_Down) != 0)
			{
				if (pos < 2)
				{
					target = pos + 2;
					start = "START_UP_START";
					end = "START_UP_END";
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
			if (start != 0 && (m_uiSelectedGP != kDlcGP || target + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2))
			{
				SetTrackNewToFalse();
				m_uiSelectedGPTrack = target;
				char name[50];
				sprintf_s(name, sizeof(name), "POS_%d", target + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
				for (unsigned int option = 0; option < kTracksPerGP; ++option)
				{
					sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
					if (option == m_uiSelectedGPTrack)
					{
						ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
					}
					else
					{
						ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
					}
				}
				PlaySound(kSound_Navigate, OutputRouting_Main);
				OverrideTrackTextures(false);
			}
			if (resetIdle)
			{
				m_idleTime = 0.0f;
			}
		}
	}

	// back on the trophy grid
	if (m_updateStep == kStep_ToGrid)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP")))
		{
			Navigate(0);
			m_updateStep = kStep_Grid;
		}
	}
}

// area ids: 0.. the trophy cells, 0x100.. the track cells; ids 0x200.. set the highlighted track
void cPartyPlayTrackSelect::TouchMenu_AreaPressed(unsigned int area)
{
	const unsigned int kind = area >> 8;
	const unsigned int index = area & 0xFF;
	if (kind == 0)
	{
		if (m_updateStep != kStep_Grid)
		{
			return;
		}
		if (m_uiSelectedGP == index)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
			return;
		}
		m_uiSelectedGP = index;
		Navigate(0);
	}
	else if (kind == 1)
	{
		if (m_updateStep != kStep_Tracks)
		{
			return;
		}
		if (m_uiSelectedGPTrack == index)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
			return;
		}
		const bool selectable = m_uiSelectedGP == kDlcGP ? index <FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2 : IsTrackSelectable(m_uiSelectedGP, index) != 0;
		if (!selectable)
		{
			return;
		}
		if (m_uiSelectedGP == kDlcGP)
		{
			m_uiSelectedGPTrack = index;
			if (!(m_uiSelectedGP != kDlcGP || index + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2))
			{
				return;
			}
		}
		m_uiSelectedGPTrack = index;
		char name[50];
		sprintf_s(name, sizeof(name), "POS_%d", index + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
		for (unsigned int option = 0; option < kTracksPerGP; ++option)
		{
			sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
			if (option == m_uiSelectedGPTrack)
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
	else if (kind == 2 && m_updateStep == kStep_Grid)
	{
		m_uiSelectedGPTrack = index;
	}
}

void cPartyPlayTrackSelect::PostUpdate()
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
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
			const unsigned int pos = m_uiSelectedGPTrack;
			if ((m_uiSelectedGP != kDlcGP || pos + 1 <= FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2))
			{
				m_uiSelectedGPTrack = pos;
				char name[50];
				sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
				for (unsigned int option = 0; option < kTracksPerGP; ++option)
				{
					sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
					if (option == m_uiSelectedGPTrack)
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
void cPartyPlayTrackSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("ALT_GP_SELECT"));
	ToolSceneManager()->KillScene(Hash("ALT_TRACK_SELECT"));
	ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
}

cPartyPlayTrackSelect::~cPartyPlayTrackSelect()
{
}

// hides what the track selection scene only uses on the other track selection screens
void cPartyPlayTrackSelect::HideAllTrackStuff()
{
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\PARTYPLAY_INFO"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TIME_ATTACK_ONLINE"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TIME_ATTACK_STATS"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_5"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_6"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_7"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_8"), true);
	char name[50];
	for (int i = 0; i < 4; ++i)
	{
		sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_FIRST_ICON_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_PROGRESS_ICON_%d", i + 1);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
}
