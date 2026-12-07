// The player's licence: a card with the gamer tag and the three stickers on the front and the game's
// statistics on the rear; left / right flip it. Shown for another player of the lobby
// (SetLicenceType(true, lobby index)) the rear is the "versus" view, the master player's statistics
// beside the ones that player's machine sent (requested in the constructor). {Y} (local only) opens the
// sticker grid.
// Members (names are guesses): go back, open the sticker grid next, the front is shown, a flip is
// playing, a float (zeroed), twenty CSizedStringGen texts (the front's gamer tag, then the rear's: gamer
// tag, completion, stars, characters, stickers, grand prix, mods, staff ghosts, time played, then the
// same nine for the other player), the scenes were built, the mouse menu helper, the touch menu helper,
// the area list, the single-touch tracker, and the other player's licence data (0x40 bytes: completion,
// characters, stars, stickers, grand prix won, mods, staff ghosts, favourite character picture, time
// played, and the characters / stickers / mods / ghosts there are). The constructor allocates a zeroed
// block for it, replaced (never freed) by the network's copy when it arrives.
// The embedded helpers are built by the constructors the headers call: cTouchMenuHelper::cTouchMenuHelper
// (the mouse helper) and cMouseMenuHelper::cMouseMenuHelper (the touch helper), as in cFriendsMenu.
#include "cLicence.h"
#include "cLicenceStickerGrid.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cButtonBar.h"
#include "cTouchMenuHelper.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "cASNProfile.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"

#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "AnnouncerShoutHashes.h"

#include <new>
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

bool cLicence::m_bTriggeredLicence;                                         // cLicence::m_bTriggeredLicence

bool cLicence::m_bIsNetworkEntry;                                           // 0x00BE0459
unsigned int cLicence::m_uiIndex;                                           // 0x00BE045C
bool g_cLicence_bNoLicence = true;                                          // 0x00BA4AC0  cleared while a licence screen exists

namespace
{
	// Guessed: the names. The scene's steps in m_updateStep: the licence built and triggered on, waiting for it, taking input.
	enum
	{
		kStep_Build = 0,
		kStep_Opening = 1,
		kStep_Input = 2
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kNumTexts = 20;

	// the texts
	enum
	{
		kText_FrontName = 0,
		kText_Name,
		kText_Completion,
		kText_Stars,
		kText_Characters,
		kText_Stickers,
		kText_GrandPrix,
		kText_Mods,
		kText_Ghosts,
		kText_TimePlayed,
		kText_OtherName,
		kText_OtherCompletion,
		kText_OtherStars,
		kText_OtherCharacters,
		kText_OtherStickers,
		kText_OtherGrandPrix,
		kText_OtherMods,
		kText_OtherGhosts,
		kText_OtherTimePlayed
	};

	const unsigned int kCompletion_FirstThreshold = 14;   // five weights: B, A, S, star, three stars

	const unsigned int kNumDlcStickers = 20;
	const unsigned int kTextSize = 0x32;
	const float kUnknownValue = -1.0f;
}

void cLicence::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		if (m_built)
		{
			if (!m_openStickers)
			{
				// the background stays for the sticker grid
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int off = Hash("OFF");
				const unsigned int on = Hash("ON");
				scenes->PlayObjectAnimByHash(Hash("LICENCEBKG\\BKG"), on, off, PLAYBACK_LINEAR, true);
			}
			m_touchHelper.Stop(false);
			m_areas.ResetAreaStates();
			m_mouseHelper.Stop();
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int off = Hash("OFF");
			const unsigned int on = Hash("ON");
			scenes->PlayObjectAnimByHash(Hash("LICENCE\\MAINGROUP"), on, off, PLAYBACK_LINEAR, true);
		}
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("LICENCE\\MAINGROUP")) || !m_built)
		{
			NextState();
		}
	}
}

void cLicence::ClearData()
{
	ToolSceneManager()->KillScene(Hash("LICENCE"));
	if (m_openStickers && !SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
	{
		return;
	}
	ToolSceneManager()->KillScene(Hash("LICENCEBKG"));
}

void cLicence::Finish()
{
	if (m_openStickers)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicenceStickerGrid", new ::cLicenceStickerGrid(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_fruitMachineActive = 0;
	m_bTriggeredLicence = false;
}

// the badge of the player's (0) or the other player's (1) completion
void cLicence::ChangeLicenceBadge(unsigned int player)
{
	char large[52];
	char badge[52];
	float completion = FeGameDatabaseHelpers::GetGameCompletePercentage();
	if (player == 1)
	{
		completion = m_pOpponent->m_complete;
	}
	const GameCompleteInfo* const info = GameDatabase::GetGameCompleteInfo();
	bool hasLarge = false;
	sprintf_s(badge, kTextSize, "LICENCE\\STAR_BACK");
	if (!m_front)
	{
		if (!m_bIsNetworkEntry)
		{
			sprintf_s(badge, kTextSize, "LICENCE\\STAR_BACK_REAR");
			hasLarge = true;
			sprintf_s(large, kTextSize, "LICENCE\\LICENCE_ICON_LARGE");
		}
		else
		{
			sprintf_s(badge, kTextSize, player == 0 ? "LICENCE\\STAR_BACK_REAR_VERSUS_P1" : "LICENCE\\STAR_BACK_REAR_VERSUS_P2");
		}
	}
	const float* const thresholds = &info->m_values[kCompletion_FirstThreshold];
	if (completion < thresholds[0])
	{
		ToolSceneManager()->SetNewTexture(Hash(badge), Hash("License_Badge_C.tga"));
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\LICENCE_BACKER"), Hash("License_C.tga"));
		if (hasLarge)
		{
			ToolSceneManager()->SetNewTexture(Hash(large), Hash("License_Badge_C.tga"));
		}
	}
	if (completion >= thresholds[0] && completion < thresholds[1])
	{
		ToolSceneManager()->SetNewTexture(Hash(badge), Hash("License_Badge_B.tga"));
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\LICENCE_BACKER"), Hash("License_B.tga"));
		if (hasLarge)
		{
			ToolSceneManager()->SetNewTexture(Hash(large), Hash("License_Badge_B.tga"));
		}
	}
	if (completion >= thresholds[1] && completion < thresholds[2])
	{
		ToolSceneManager()->SetNewTexture(Hash(badge), Hash("License_Badge_A.tga"));
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\LICENCE_BACKER"), Hash("License_A.tga"));
		if (hasLarge)
		{
			ToolSceneManager()->SetNewTexture(Hash(large), Hash("License_Badge_A.tga"));
		}
	}
	if (completion >= thresholds[2] && completion < thresholds[3])
	{
		ToolSceneManager()->SetNewTexture(Hash(badge), Hash("License_Badge_S.tga"));
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\LICENCE_BACKER"), Hash("License_S.tga"));
		if (hasLarge)
		{
			ToolSceneManager()->SetNewTexture(Hash(large), Hash("License_Badge_S.tga"));
		}
	}
	if (completion >= thresholds[3] && completion < thresholds[4])
	{
		ToolSceneManager()->SetNewTexture(Hash(badge), Hash("License_Badge_Star.tga"));
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\LICENCE_BACKER"), Hash("License_Star.tga"));
		if (hasLarge)
		{
			ToolSceneManager()->SetNewTexture(Hash(large), Hash("License_Badge_Star.tga"));
		}
	}
	if (completion >= thresholds[4])
	{
		ToolSceneManager()->SetNewTexture(Hash(badge), Hash("License_Badge_3Star.tga"));
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\LICENCE_BACKER"), Hash("License_3Star.tga"));
		if (hasLarge)
		{
			ToolSceneManager()->SetNewTexture(Hash(large), Hash("License_Badge_3Star.tga"));
		}
	}
}

void cLicence::SetLicenceType(bool networkEntry, unsigned int index)
{
	m_bIsNetworkEntry = networkEntry;
	m_uiIndex = index;
}

void cLicence::OverrideData()
{
	// the front: gamer tag and stickers
	if (!m_bIsNetworkEntry)
	{
		strcpy_s(m_texts[kText_FrontName]->m_pBuffer, kTextSize, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAMERTAG_TEXT"), m_texts[kText_FrontName]);
		for (int i = 0; i < 3; ++i)
		{
			const unsigned int sticker = g_ASNProfile->m_stickers[i];
			char object[52];
			char texture[52];
			// the DLC stickers are always awarded
			if ((sticker < kNumStickers && GameManager::ms_pSE_RTTI_SINGLETON->IsStickerAwardedByIndex(GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice), sticker) != 0)
				|| sticker - kNumStickers <= kNumDlcStickers - 1)
			{
				sprintf_s(object, kTextSize, "LICENCE\\STICKER_PANNEL_%d", i + 1);
				sprintf_s(texture, kTextSize, "PH_Large_%d.tga", sticker + 1);
				ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture), Hash("LICENCE"));
			}
			else
			{
				sprintf_s(object, kTextSize, "LICENCE\\STICKER_PANNEL_%d", i + 1);
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("PH_Large_Empty.tga"), Hash("LICENCE"));
			}
		}
	}
	else
	{
		strcpy_s(m_texts[kText_FrontName]->m_pBuffer, kTextSize, Network_LobbyGetName(m_uiIndex));
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAMERTAG_TEXT"), m_texts[kText_FrontName]);
		int stickers[3];
		Network_LobbyGetStickers(m_uiIndex, stickers[0], stickers[1], stickers[2]);
		for (int i = 0; i < 3; ++i)
		{
			const unsigned int sticker = static_cast<unsigned int>(stickers[i]);
			char object[52];
			char texture[52];
			if (sticker < kNumStickers + kNumDlcStickers)
			{
				sprintf_s(object, kTextSize, "LICENCE\\STICKER_PANNEL_%d", i + 1);
				sprintf_s(texture, kTextSize, "PH_Large_%d.tga", sticker + 1);
				ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture), Hash("LICENCE"));
			}
			else
			{
				sprintf_s(object, kTextSize, "LICENCE\\STICKER_PANNEL_%d", i + 1);
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("PH_Large_Empty.tga"), Hash("LICENCE"));
			}
		}
	}

	// the rear
	if (!m_bIsNetworkEntry)
	{
			strcpy_s(m_texts[kText_Name]->m_pBuffer, kTextSize, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAMER_TAG_REAR"), m_texts[kText_Name]);
			FeGameDatabaseHelpers::GetGameCompletePercentageString(m_texts[kText_Completion]->m_pBuffer, kUnknownValue);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAME_COMPLETE_INFO"), m_texts[kText_Completion]);
			FeGameDatabaseHelpers::GetStarsEarnedString(m_texts[kText_Stars]->m_pBuffer, 99);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STARS_EARNED_INFO"), m_texts[kText_Stars]);
			FeGameDatabaseHelpers::GetNumCharactersUnlockedString(m_texts[kText_Characters]->m_pBuffer, 99, 0);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\CHARACTER_INFO"), m_texts[kText_Characters]);
			::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
			int awarded = GameManager::ms_pSE_RTTI_SINGLETON->CountAwardedStickers(user);
			int total;
			if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0)
			{
				total = kNumStickers;
			}
			else
			{
				total = kNumStickers + kNumDlcStickers;
				awarded += kNumDlcStickers;
			}
			sprintf_s(m_texts[kText_Stickers]->m_pBuffer, kTextSize, "%d/%d", awarded, total);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STICKERS_INFO"), m_texts[kText_Stickers]);
			FeGameDatabaseHelpers::GetNumGpsWonString(m_texts[kText_GrandPrix]->m_pBuffer);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GP_INFO"), m_texts[kText_GrandPrix]);
			FeGameDatabaseHelpers::GetModsWonString(m_texts[kText_Mods]->m_pBuffer);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\MODS_EARNED_INFO"), m_texts[kText_Mods]);
			FeGameDatabaseHelpers::GetStaffGhostsBeatenString(m_texts[kText_Ghosts]->m_pBuffer, 99, 0);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STAFF_GHOSTS_BEATEN_INFO"), m_texts[kText_Ghosts]);
			FeGameDatabaseHelpers::GetTimePlayedString(m_texts[kText_TimePlayed]->m_pBuffer, kUnknownValue);
			ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\TIME_PLAYED_INFO"), m_texts[kText_TimePlayed]);
			unsigned int favourite = static_cast<unsigned int>(FeGameDatabaseHelpers::GetFavouriteCharacterHash());
			SceneManager* scenes = ToolSceneManager();
			if (favourite != 0)
			{
				scenes->ShowObject(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO"), true);
				ToolSceneManager()->SetNewTexture(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO"), favourite, Hash("MENUSCENE"));
			}
			else
			{
				scenes->HideObject(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO"), true);
			}
		return;
	}
	const FeLicenceInfo* const other = m_pOpponent;
	if (other == 0)
	{
		return;
	}
		strcpy_s(m_texts[kText_Name]->m_pBuffer, kTextSize, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAMER_TAG_REAR_VERSUS_P1"), m_texts[kText_Name]);
		FeGameDatabaseHelpers::GetGameCompletePercentageString(m_texts[kText_Completion]->m_pBuffer, kUnknownValue);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAME_COMPLETE_INFO_P1"), m_texts[kText_Completion]);
		FeGameDatabaseHelpers::GetStarsEarnedString(m_texts[kText_Stars]->m_pBuffer, 99);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STARS_EARNED_INFO_P1"), m_texts[kText_Stars]);
		FeGameDatabaseHelpers::GetNumCharactersUnlockedString(m_texts[kText_Characters]->m_pBuffer, 99, 0);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\CHARACTER_INFO_P1"), m_texts[kText_Characters]);
		::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
		int awarded = GameManager::ms_pSE_RTTI_SINGLETON->CountAwardedStickers(user);
		int total;
		if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0)
		{
			total = kNumStickers;
		}
		else
		{
			total = kNumStickers + kNumDlcStickers;
			awarded += kNumDlcStickers;
		}
		sprintf_s(m_texts[kText_Stickers]->m_pBuffer, kTextSize, "%d/%d", awarded, total);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STICKERS_INFO_P1"), m_texts[kText_Stickers]);
		FeGameDatabaseHelpers::GetNumGpsWonString(m_texts[kText_GrandPrix]->m_pBuffer);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GP_INFO_P1"), m_texts[kText_GrandPrix]);
		FeGameDatabaseHelpers::GetModsWonString(m_texts[kText_Mods]->m_pBuffer);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\MODS_EARNED_INFO_P1"), m_texts[kText_Mods]);
		FeGameDatabaseHelpers::GetStaffGhostsBeatenString(m_texts[kText_Ghosts]->m_pBuffer, 99, 0);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STAFF_GHOSTS_BEATEN_INFO_P1"), m_texts[kText_Ghosts]);
		FeGameDatabaseHelpers::GetTimePlayedString(m_texts[kText_TimePlayed]->m_pBuffer, kUnknownValue);
		ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\TIME_PLAYED_INFO_P1"), m_texts[kText_TimePlayed]);
		unsigned int favourite = static_cast<unsigned int>(FeGameDatabaseHelpers::GetFavouriteCharacterHash());
		SceneManager* scenes = ToolSceneManager();
		if (favourite != 0)
		{
			scenes->ShowObject(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO_P1"), true);
			ToolSceneManager()->SetNewTexture(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO_P1"), favourite, Hash("MENUSCENE"));
		}
		else
		{
			scenes->HideObject(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO_P1"), true);
		}
	strcpy_s(m_texts[kText_OtherName]->m_pBuffer, kTextSize, Network_LobbyGetName(m_uiIndex));
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAMER_TAG_REAR_VERSUS_P2"), m_texts[kText_OtherName]);
	FeGameDatabaseHelpers::GetGameCompletePercentageString(m_texts[kText_OtherCompletion]->m_pBuffer, other->m_complete);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GAME_COMPLETE_INFO_P2"), m_texts[kText_OtherCompletion]);
	FeGameDatabaseHelpers::GetStarsEarnedString(m_texts[kText_OtherStars]->m_pBuffer, other->m_stars);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STARS_EARNED_INFO_P2"), m_texts[kText_OtherStars]);
	FeGameDatabaseHelpers::GetNumCharactersUnlockedString(m_texts[kText_OtherCharacters]->m_pBuffer, other->m_charactersUnlocked, other->m_numCharacters);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\CHARACTER_INFO_P2"), m_texts[kText_OtherCharacters]);
	sprintf_s(m_texts[kText_OtherStickers]->m_pBuffer, kTextSize, "%d/%d", other->m_stickersAwarded, other->m_maxStickers);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STICKERS_INFO_P2"), m_texts[kText_OtherStickers]);
	sprintf_s(m_texts[kText_OtherGrandPrix]->m_pBuffer, kTextSize, "%d/%d", other->m_gpsWon, FeGameDatabaseHelpers::GetMaxGpsWon());
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\GP_INFO_P2"), m_texts[kText_OtherGrandPrix]);
	sprintf_s(m_texts[kText_OtherMods]->m_pBuffer, kTextSize, "%d/%d", other->m_modsWon, other->m_maxMods);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\MODS_EARNED_INFO_P2"), m_texts[kText_OtherMods]);
	FeGameDatabaseHelpers::GetStaffGhostsBeatenString(m_texts[kText_OtherGhosts]->m_pBuffer, other->m_staffGhostsBeaten, other->m_maxStaffGhosts);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\STAFF_GHOSTS_BEATEN_INFO_P2"), m_texts[kText_OtherGhosts]);
	FeGameDatabaseHelpers::GetTimePlayedString(m_texts[kText_OtherTimePlayed]->m_pBuffer, other->m_timePlayed);
	ToolSceneManager()->ChangeTextObjectString(Hash("LICENCE\\TIME_PLAYED_INFO_P2"), m_texts[kText_OtherTimePlayed]);
	favourite = other->m_favouriteCharacter;
	scenes = ToolSceneManager();
	if (favourite != 0)
	{
		scenes->ShowObject(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO_P2"), true);
		ToolSceneManager()->SetNewTexture(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO_P2"), favourite, Hash("MENUSCENE"));
	}
	else
	{
		scenes->HideObject(Hash("LICENCE\\FAVEOURITE_CHARACTER_INFO_P2"), true);
	}
}

cLicence::~cLicence()
{
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		delete m_texts[i];
	}
	g_cLicence_bNoLicence = true;
	// the members go after: the area list, the touch helper and the mouse helper
}

// shows the side of the card in view; 'entering' plays it coming on, else the flip's second half
void cLicence::SetupLicenceView(bool entering)
{
	const char* const start = entering ? "ANIM_ON_START" : "LEFT_OFF_END";
	const char* const end = entering ? "ANIM_ON_END" : "LEFT_OFF_START";
	if (m_front)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCE\\LICENCE_FRONT"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		ToolSceneManager()->ShowObject(Hash("LICENCE\\LICENCE_FRONT"), true);
		if (m_bIsNetworkEntry)
		{
			ToolSceneManager()->HideObject(Hash("LICENCE\\STICKERSTEXT"), true);
		}
		ToolSceneManager()->HideObject(Hash("LICENCE\\LICENCE_REAR"), true);
		ToolSceneManager()->HideObject(Hash("LICENCE\\LICENCE_VERSUS"), true);
	}
	else if (m_bIsNetworkEntry)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCE\\LICENCE_VERSUS"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		ToolSceneManager()->HideObject(Hash("LICENCE\\LICENCE_FRONT"), true);
		ToolSceneManager()->HideObject(Hash("LICENCE\\LICENCE_REAR"), true);
		ToolSceneManager()->ShowObject(Hash("LICENCE\\LICENCE_VERSUS"), true);
		ToolSceneManager()->HideObject(Hash("LICENCE\\STICKERSTEXT_1"), true);
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCE\\LICENCE_REAR"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		ToolSceneManager()->HideObject(Hash("LICENCE\\LICENCE_FRONT"), true);
		ToolSceneManager()->ShowObject(Hash("LICENCE\\LICENCE_REAR"), true);
		ToolSceneManager()->HideObject(Hash("LICENCE\\LICENCE_VERSUS"), true);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LICENCE\\STICKERSTEXT"), 0, 0, 0, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LICENCE\\STICKERSTEXT_0"), 0, 0, 0, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LICENCE\\STICKERSTEXT_1"), 0, 0, 0, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LICENCE\\BACKTEXT"), 0, 0, 0, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LICENCE\\BACKTEXT_0"), 0, 0, 0, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LICENCE\\BACKTEXT_1"), 0, 0, 0, false);
	OverrideData();
	ChangeLicenceBadge(0);
	if (m_bIsNetworkEntry)
	{
		ChangeLicenceBadge(1);
	}
}

cLicence::cLicence()
{
	m_built = 0;
	g_cLicence_bNoLicence = false;
	m_unknown24 = 0.0f;
	m_goBack = 0;
	m_openStickers = 0;
	m_front = 1;
	m_flipping = 0;
	cLicence::m_bTriggeredLicence = true;
	m_pOpponent = new FeLicenceInfo();
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		m_texts[i] = new CSizedStringGen(kTextSize);
	}
	if (cLicence::m_bIsNetworkEntry && Network_IsJoinedGame())
	{
		Network_LobbyRequestLicence(cLicence::m_uiIndex);
	}
}

void cLicence::Update()
{
	char object[52];
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(::cFrontEndManager::kNetMode_Lobby, true) != ::cFrontEndManager::kNetFlow_Continue || !m_bTriggeredLicence)
	{
		NextState();
		return;
	}
	if (m_updateStep == kStep_Build)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_fruitMachineActive = 1;
		if (m_bIsNetworkEntry && Network_IsJoinedGame())
		{
			// wait for the other player's licence
			if (Network_IsLicenceReceived())
			{
				m_pOpponent = Network_GetReceivedLicence();
			}
			else
			{
				if (Network_IsLicenceError())
				{
					m_goBack = 1;
					NextState();
				}
				return;
			}
		}
		ToolSceneManager()->CreateScene(Hash("LICENCE"), true, 0);
		if (!ToolSceneManager()->IsSceneCreated(Hash("LICENCEBKG")))
		{
			ToolSceneManager()->CreateScene(Hash("LICENCEBKG"), true, 0);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCEBKG\\BKG"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCE\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		SetupLicenceView(true);
		Announcer::PlayAnnouncerShout(HASH_License, 0, 0, 2000);
		::cTouchAreaList* const areas = &m_areas;
		areas->Clear();
		areas->AddArea(Hash("LICENCE\\ARROW_POINTER_LEFT"), ::cFrontEndManager::Button_Left, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("LICENCE\\ARROW_POINTER_RIGHT"), ::cFrontEndManager::Button_Right, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("LICENCE\\BUTTON_POINTER_RIGHT"), ::cFrontEndManager::Button_Cancel, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("LICENCE\\BUTTON_POINTER_LEFT"), ::cFrontEndManager::Button_Y, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		m_mouseHelper.m_pListener = this;
		m_mouseHelper.m_pAreas = areas;
		m_mouseHelper.SetDefaultMouse();
		::cTouchMenuHelper* const touch = &m_touchHelper;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->m_pTracker = &m_tracker;
		touch->m_pAreas = areas;
		touch->Start();
		m_built = 1;
		m_updateStep = kStep_Opening;
		return;
	}

	if (m_updateStep == kStep_Opening)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("LICENCE\\MAINGROUP")))
		{
			m_updateStep = kStep_Input;
		}
	}
	if (m_updateStep != kStep_Input)
	{
		return;
	}
	// the first half of a flip ended: show the other side
	if (m_flipping)
	{
		if (!m_front)
		{
			sprintf_s(object, kTextSize, m_bIsNetworkEntry ? "LICENCE\\LICENCE_VERSUS" : "LICENCE\\LICENCE_REAR");
			if (GetSceneManager()->IsObjectAnimFinished(Hash(object)) != 0)
			{
				m_flipping = 0;
				m_front = !m_front;
				SetupLicenceView(false);
				return;
			}
		}
		else if (GetSceneManager()->IsObjectAnimFinished(Hash("LICENCE\\LICENCE_FRONT")) != 0)
		{
			m_front = !m_front;
			m_flipping = 0;
			SetupLicenceView(false);
			return;
		}
	}
	m_touchHelper.Update(true);
	// (the integer 1 means "update even with a popup up")
	m_mouseHelper.Update(1);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (buttons & ::cFrontEndManager::Button_Cancel)
	{
		PlaySound(kSound_Back, OutputRouting_Main);
		m_goBack = 1;
		NextState();
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Right)
	{
		if (GetSceneManager()->IsObjectAnimFinished(Hash("LICENCE\\LICENCE_FRONT")) != 0 && m_front)
		{
			PlaySound(kSound_LargePaneOn, OutputRouting_Main);
			const unsigned int end = Hash("LEFT_OFF_END");
			const unsigned int start = Hash("LEFT_OFF_START");
			const unsigned int hash = Hash("LICENCE\\LICENCE_FRONT");
			GetSceneManager()->PlayObjectAnimByHash(hash, start, end, PLAYBACK_LINEAR, true);
			m_flipping = 1;
		}
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Left)
	{
		sprintf_s(object, kTextSize, m_bIsNetworkEntry ? "LICENCE\\LICENCE_VERSUS" : "LICENCE\\LICENCE_REAR");
		if (GetSceneManager()->IsObjectAnimFinished(Hash(object)) != 0 && !m_front)
		{
			const unsigned int end = Hash("LEFT_OFF_END");
			const unsigned int start = Hash("LEFT_OFF_START");
			const unsigned int hash = Hash(object);
			GetSceneManager()->PlayObjectAnimByHash(hash, start, end, PLAYBACK_LINEAR, true);
			PlaySound(kSound_LargePaneOff, OutputRouting_Main);
			m_flipping = 1;
		}
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Y) == 0 || m_bIsNetworkEntry)
	{
		return;
	}
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_New_Sticker", 0, 0);
	m_openStickers = 1;
	NextState();
}
