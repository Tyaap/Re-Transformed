#include "Libraries/Race/Source/GameDatabase.h"
#include "User.h"
#include <stdio.h>
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include <vector>
#include "Libraries/Race/Source/Racer.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "GameDataLoader.h"

#include "Experience.h"
#include "Progress.h"
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "Libraries/StatManager/Common/Source/StatSimple.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeApp.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the tutorials' names by index (their icon and screen names)
extern const char g_User_TutorialNames[32][32] =
{
	"ACCELERATING", "PICK_UPS", "DRIFTING", "DRIFT_BOOST_1", "BOOST", "HOT_ROD", "ICE_CANNON", "RC_CAR",
	"TWISTER", "SWARM", "GLOVE", "BLOWFISH", "FIREWORK", "BLOCKING", "STUNTS_LAND", "DRIFT_CHALLENGE_101",
	"TRAFFIC_ATTACK_101", "TRAFFIC_ATTACK_LINKS", "BOOST_CHALLENGE_101", "PURSUIT_101", "VERSUS_101",
	"VERSUS_BEAT_PLAYER", "CAPTURE_THE_CHAO_101", "CAPTURE_THE_CHAO_RETURN", "BATTLE_101", "BATTLE_GHOST",
	"HOT_LAP_WT", "BATTLE_RACE", "NEAR_MISS_BOOST", "TEAM_WEAPON_SLOT", "HOT_LAP_WT", "EVASION_AIR"
};    // 0x00A03E30

namespace
{
	const unsigned int kTutorial_KeyframeTick = 0x60B3298Du;
}

// A race's finish moves the player's ratings: last to first of the field is -1 .. 1, and that moves it less the more
// games have been played (down to a minimum after the falloff games). Once settled, the weighted rating moves by the
// latest game's weight only. Both ratings stay in 0 .. 100.

void User::RecordFinishPosition(unsigned char position, unsigned char count)
{
	// -1 for first place through 1 for last
	const float result = count > 1 ? static_cast<float>(position) * (1.0f / static_cast<float>(count - 1)) * 2.0f - 1.0f : -1.0f;
	const float step = (::stFrontEndExposedGlobals::GetInstance()->m_maxVariancePerGame - ::stFrontEndExposedGlobals::GetInstance()->m_minMaxVariancePerGame) / static_cast<float>(::stFrontEndExposedGlobals::GetInstance()->m_varianceFalloffGames);
	const float change = (::stFrontEndExposedGlobals::GetInstance()->m_maxVariancePerGame - static_cast<float>(m_ratedGames) * step) * result;
	const int played = m_ratedGames + 1;
	const int falloff = static_cast<int>(::stFrontEndExposedGlobals::GetInstance()->m_varianceFalloffGames);
	m_ratedGames = static_cast<unsigned char>(played < falloff ? played : falloff);
	const float weight = m_ratedGames < ::stFrontEndExposedGlobals::GetInstance()->m_varianceFalloffGames ? 1.0f : ::stFrontEndExposedGlobals::GetInstance()->m_latestGameWeighting;
	const int weighted = static_cast<unsigned char>(change * weight + static_cast<float>(m_rating));
	m_weightedRating = static_cast<signed char>(weighted >= 100 ? 100 : (weighted > 0 ? weighted : 0));
	const int rating = static_cast<unsigned char>(change + static_cast<float>(m_rating));
	m_rating = static_cast<signed char>(rating >= 100 ? 100 : (rating > 0 ? rating : 0));
}

// The fruit machine: a gift forced on the racer (the machine counts as a gift, and the item is
// applied with challenge 1), and the challenge a won challenge machine gives with its item.

void User::ForceFruitMachineGift(Racer* racer, int item)
{
	m_fruitMachine = kFruitMachine_Gift;
	RaceHandler::ApplyFruitMachineEffect(racer, item, 1);
}

// The racer of this user and the matchmaking played flags (bits 0x20-0x22 of the progress set;
// the profile keeps the saved copy, and the menus read that one).
// the first active racer this user drives (none: null)
Racer* User::FindMyRacer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0 && racer->m_pUser != 0 && racer->m_pUser == this)
			{
				return racer;
			}
		}
	}
	return 0;
}

// a 64 bit set of what the user has played: the bit set
void User::SetPlayedFlag(unsigned char bit)
{
	m_progressFlags |= static_cast<unsigned __int64>(1) << bit;
}

// the played flags 0x20-0x22 cleared, the rest kept
void User::ClearMatchmakingPlayedFlags()
{
	m_progressFlags &= ~(static_cast<unsigned __int64>(7) << 0x20);
}

// the first matchmaking played flag the saved profile has set (0x20 / 0x21 / 0x22; none: 0)
unsigned char User::GetMatchmakingPlayedFlag() const
{
	const unsigned __int64 flags = g_ASNProfile->m_progressFlags;
	if ((flags & (static_cast<unsigned __int64>(1) << 0x20)) != 0)
	{
		return 0x20;
	}
	if ((flags & (static_cast<unsigned __int64>(1) << 0x21)) != 0)
	{
		return 0x21;
	}
	if ((flags & (static_cast<unsigned __int64>(1) << 0x22)) != 0)
	{
		return 0x22;
	}
	return 0;
}

int User::HasPassedTutorial(unsigned char tutorial)
{
	if (tutorial < 0x20 && (m_progressFlags & (static_cast<unsigned __int64>(1) << tutorial)) == 0)
	{
		return 0;
	}
	return 1;
}

unsigned int User::GetTutorialIcon()
{
	char name[128];
	sprintf_s(name, sizeof(name), "TUTORIAL_ICONS_%s\\TUTORIAL_ICONS", g_User_TutorialNames[m_tutorialIndex]);
	return Hash(name);
}

unsigned int User::GetTutorialTick()
{
	char name[128];
	sprintf_s(name, sizeof(name), "TUTORIAL_ICONS_%s\\TICK", g_User_TutorialNames[m_tutorialIndex]);
	return Hash(name);
}

void User::ShowTutIcon()
{
	SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	if (scenes == 0 || scenes->IsSceneCreated(m_tutorialScene) == 0)
	{
		return;
	}
	scenes->ShowScene(m_tutorialScene);
	char name[128];
	sprintf_s(name, sizeof(name), "TUTORIAL_ICONS_%s\\TICK", g_User_TutorialNames[m_tutorialIndex]);
	scenes->HideObject(Hash(name), true);
}

void User::HideTutIcon()
{
	SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	if (scenes != 0 && scenes->IsSceneCreated(m_tutorialScene) != 0)
	{
		scenes->HideScene(m_tutorialScene);
	}
}

// Deactivating the active tutorial: at once (no time given, in a race) it goes (the active slot
// -1, a 10 s cool down, the hide state 5), its icon goes and the racer's tutorial message hides;
// a time given only starts its count down when none is running. Destroying the icon kills its
// scene and unloads the interface resources once nothing is loading (state 0); while loading,
// state 5 becomes 6.

void User::DestroyTutIcon()
{
	if (!GameDataLoader::IsLoadingDynamicUIResources())
	{
		SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		if (scenes != 0)
		{
			if (scenes->IsSceneCreated(m_tutorialScene) != 0)
			{
				scenes->KillScene(m_tutorialScene);
			}
			GameDataLoader::RemoveDynamicUIResources();
			m_tutorialState = UserTutorialState_None;
		}
	}
	else if (m_tutorialState == UserTutorialState_Removed)
	{
		m_tutorialState = UserTutorialState_RemoveWhenLoaded;
	}
}

void User::SetFruitMachineChallengeSuccess(int success)
{
	m_challengeSuccess = success;
}

void User::Initialise(unsigned int stats)
{
	m_experience.Reset();
	m_unknown650 = 0;
	m_progress.Reset();
	m_ratedGames = 0;
	m_weightedRating = static_cast<unsigned char>(static_cast<int>(::stFrontEndExposedGlobals::GetInstance()->m_initialRating));
	const unsigned char second = static_cast<unsigned char>(static_cast<int>(::stFrontEndExposedGlobals::GetInstance()->m_initialRating));
	m_tutorialTime = 0.0f;
	m_rating = second;
	m_tutorialCooldown = 0.0f;
	m_tutorialFlags = 0;
	m_tutorialPassTime = 0.0f;
	m_tutorialShown = -1;
	m_unknownAC4 = 0;
	m_challengeSuccess = 0;
	m_fruitMachineIndex = 0xFF;
	m_retryEvent = -1;
	m_retryCount = 0;
	m_tutorialState = UserTutorialState_None;
	m_fruitMachineMode = kFruitMachineMode_None;
	m_tutorialReset = 0;
	m_tutorialsEnabled = 0;
	if (stats != 0)
	{
		const int count = static_cast<int>(m_stats.m_stats.GetSize());
		for (int i = 0; i < count; ++i)
		{
			Stat_Base* const stat = m_stats.GetByIndex(static_cast<unsigned int>(i));
			if (stat != 0)
			{
				static_cast<StatSimple*>(stat)->m_params.m_value = 0;
			}
		}
		m_progressFlags = 0;
	}
	const unsigned int ticks = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds;
	m_random.Seed(static_cast<unsigned int>(static_cast<__int64>((static_cast<float>(ticks) + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction) * 1000.0f)));
	m_novicePilot = 1;
	m_tutorialSound = SlAudio_Wwise::GetIDFromString("Play_HUD_MSG_Popup");
	m_allStarPoints = 0;
}

void User::SetTutorialState(int tutorial, unsigned int passed)
{
	if (m_tutorialsEnabled == 0)
	{
		return;
	}
	if (passed == 0)
	{
		m_progressFlags &= ~(static_cast<unsigned __int64>(1) << tutorial);
		return;
	}
	m_progressFlags |= static_cast<unsigned __int64>(1) << tutorial;
	if (tutorial == m_tutorialShown && m_tutorialState != UserTutorialState_Passed)
	{
		m_tutorialState = UserTutorialState_Passed;
		m_tutorialPassTime = 2.0f;
		SceneManager* const scene = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		if (scene != 0)
		{
			scene->SetToKeyframe(GetTutorialIcon(), kTutorial_KeyframeTick, true);
			scene->ShowObject(GetTutorialTick(), true);
		}
		const unsigned int sound = SlAudio_Wwise::GetIDFromString("Play_HUD_MSG_Tut_Success");
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(sound, 0, 0);
	}
}

void User::DeactivateTutorial(int tutorial, float time)
{
	if (m_tutorialShown != tutorial)
	{
		return;
	}
	if (time > 0.0f)
	{
		if (m_tutorialTime == 0.0f)
		{
			m_tutorialTime = time;
		}
		return;
	}
	Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
	if (gameType != 0)
	{
		m_tutorialShown = -1;
		m_tutorialCooldown = 10.0f;
		m_tutorialState = UserTutorialState_Removed;
		DestroyTutIcon();
		const Racer* const racer = FindMyRacer();
		if (racer != 0)
		{
			gameType->HideTutorialMessageText(racer->m_index);
		}
	}
}

// UpdateTutorials, each frame: the shown tutorial's time runs down (then it is deactivated, or
// set to state 1 when it was activated with flags), as does the cool down. A tutorial waiting
// to show (state 1) shows once the interface resources are in: its tip text (or "PlaceHolder")
// goes on the HUD for the racer, its icon scene ("TUTORIAL_ICONS_<name>") is created and its icon
// animates with the tick hidden. A passed one (state 4) is removed when its pass time runs out
// (state 5); state 6 removes the icon once resources are in, and a finished race removes it.
void User::UpdateTutorials()
{
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	const char active = m_tutorialShown;
	if (active != -1 && m_tutorialTime > 0.0f)
	{
		const float time = m_tutorialTime - frameTime;
		m_tutorialTime = time;
		if (time <= 0.0f)
		{
			if (m_tutorialFlags != 0)
			{
				SetTutorialState(active, 1);
			}
			else
			{
				DeactivateTutorial(active, 0.0f);
			}
		}
	}
	if (m_tutorialCooldown > 0.0f)
	{
		m_tutorialCooldown -= frameTime;
	}
	const UserTutorialState state = m_tutorialState;
	if (state == UserTutorialState_Waiting)
	{
		if (GameDataLoader::IsLoadedDynamicUIResources())
		{
			unsigned char buffer[256];
			unsigned char* const tip = reinterpret_cast<unsigned char*>(GameManager::ms_pSE_RTTI_SINGLETON->GetTutorialString(static_cast<unsigned char>(m_tutorialShown), 0));
			if (tip != 0)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->ReplaceTipText(buffer, tip);
			}
			else
			{
				char placeholder[32] = "PlaceHolder";
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->ReplaceTipText(buffer, reinterpret_cast<unsigned char*>(placeholder));
			}
			Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
			if (gameType != 0)
			{
				m_tutorialState = UserTutorialState_Shown;
				const Racer* const racer = FindMyRacer();
				if (racer != 0)
				{
					gameType->ShowTutorialText(reinterpret_cast<const char*>(buffer), 9999.0f, racer->m_index);
				}
			}
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			if (scenes != 0)
			{
				char name[64];
				sprintf_s(name, sizeof(name), "TUTORIAL_ICONS_%s", g_User_TutorialNames[m_tutorialIndex]);
				m_tutorialScene = Hash(name);
				if (!scenes->IsSceneCreated(m_tutorialScene))
				{
					scenes->CreateScene(m_tutorialScene, true, 0);
				}
				if (scenes->IsSceneCreated(m_tutorialScene))
				{
					scenes->PlayObjectAnimByHash(GetTutorialIcon(), HUDHash_ANIM_START, HUDHash_KEYFRAME_1, kTutorial_KeyframeTick,
						PLAYBACK_LINEAR, -1, true);
					scenes->HideObject(GetTutorialTick(), true);
				}
			}
		}
	}
	else if (state == UserTutorialState_Passed)
	{
		const float time = m_tutorialPassTime - frameTime;
		m_tutorialPassTime = time;
		if (time <= 0.0f)
		{
			m_tutorialShown = -1;
			Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
			if (gameType != 0)
			{
				const Racer* const racer = FindMyRacer();
				if (racer != 0)
				{
					m_tutorialShown = -1;
					m_tutorialCooldown = 10.0f;
					m_tutorialState = UserTutorialState_Removed;
					DestroyTutIcon();
					gameType->HideTutorialMessageText(racer->m_index);
				}
			}
		}
	}
	else if (state == UserTutorialState_RemoveWhenLoaded && GameDataLoader::IsLoadedDynamicUIResources())
	{
		DestroyTutIcon();
	}
	const Racer* const racer = FindMyRacer();
	if (racer != 0 && (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing || RaceHandler::GetIsFinished(racer->m_index)) &&
		(m_tutorialState == UserTutorialState_Shown || m_tutorialState == UserTutorialState_Waiting))
	{
		DestroyTutIcon();
	}
}

int UserControlOptions::GetActiveAltControl()
{
	int control = m_altControl;
	if (RaceHandler::m_pWorld != 0 && RaceHandler::GetNumLocalHumanRacers() != 1)
	{
		control = kAltControl_Pad;
	}
	if (SeApp::ms_pSingleton->FindCommandLineArg("tilt") != 0)
	{
		control = kAltControl_Tilt;
	}
	else if (SeApp::ms_pSingleton->FindCommandLineArg("touch") != 0)
	{
		control = kAltControl_Touch;
	}
	if (control == kAltControl_Tilt)
	{
		if (!IsTiltSensorAvailable())
		{
			return kAltControl_Pad;
		}
	}
	else if (control == kAltControl_Touch && !IsTouchScreenAvailable())
	{
		return kAltControl_Pad;
	}
	return control;
}

// a pending tutorial reset clears the tutorial flag when the game manager has
// tutorials switched off; the tutorials then update
void User::Update()
{
	if (m_tutorialsEnabled == 0)
	{
		return;
	}
	if (m_tutorialReset != 0)
	{
		m_tutorialReset = 0;
		if (GameManager::ms_pSE_RTTI_SINGLETON != 0 &&
			GameManager::ms_pSE_RTTI_SINGLETON->m_tutorialsOff != 0)
		{
			m_tutorialsEnabled = 0;
		}
	}
	UpdateTutorials();
}

int User::GetFruitMachineType()
{
	m_fruitMachine = kFruitMachine_None;
	const float time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction +
		static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds);
	m_random.Seed(static_cast<unsigned int>(time * 1000.0f));
	if (GetGameMode() == eGameMode_Online || GetGameMode() == eGameMode_PartyPlay || GetGameMode() == eGameMode_GrandPrix || GetGameMode() == eGameMode_SingleRace || GetGameMode() == eGameMode_WorldTour)
	{
		const unsigned char roll = static_cast<unsigned char>(static_cast<unsigned char>(m_random.genrand_u32()) % 100);
		const float giftScale = (::stFrontEndExposedGlobals::GetInstance()->m_maxChanceOfGift - ::stFrontEndExposedGlobals::GetInstance()->m_minChanceOfGift) *
			(static_cast<int>(m_weightedRating) / 100.0f);
		const float fruitChance = (::stFrontEndExposedGlobals::GetInstance()->m_minChanceOfGift + giftScale) * g_ASNProfile->m_fruitLuck;
		const float challengeScale = (::stFrontEndExposedGlobals::GetInstance()->m_maxChanceOfChallenge - ::stFrontEndExposedGlobals::GetInstance()->m_minChanceOfChallenge) *
			((100.0f - static_cast<int>(m_weightedRating)) / 100.0f);
		const float draw = static_cast<float>(roll);
		const float goldChance = (::stFrontEndExposedGlobals::GetInstance()->m_minChanceOfChallenge + challengeScale) * g_ASNProfile->m_fruitLuck;
		if (draw < fruitChance + goldChance)
		{
			m_fruitMachine = fruitChance > draw ? kFruitMachine_Gift : kFruitMachine_Challenge;
		}
	}
	if ((GetGameMode() == eGameMode_Online && m_challengeSuccess != 0) ||
		(GetGameMode() == eGameMode_PartyPlay && m_challengeSuccess != 0))
	{
		m_fruitMachine = kFruitMachine_Gift;
	}
	m_challengeSuccess = 0;
	return static_cast<int>(m_fruitMachine);
}

int User::ActivateTutorial(int tutorial, float time, unsigned int flags)
{
	if (m_tutorialsEnabled == 0 || m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad || m_tutorialCooldown > 0.0f)
	{
		return 1;
	}
	if (g_GameConfig.m_replayMode == EReplayMode_Playing || g_GameConfig.m_replayMode == EReplayMode_Recording || RaceHandler::GetNumLocalHumanRacers() > 1)
	{
		return 1;
	}
	const Racer* const racer = FindMyRacer();
	if (racer != 0 && (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing || RaceHandler::GetIsFinished(racer->m_index)))
	{
		return 1;
	}
	if (m_tutorialShown != -1)
	{
		if (m_tutorialShown == tutorial && time > 0.0f)
		{
			const float longest = m_tutorialTime > time ? m_tutorialTime : time;
			m_tutorialTime = longest;
		}
		return 0;
	}
	SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	if (scenes == 0 || scenes->IsSceneCreated(m_tutorialScene) != 0 || GameDataLoader::IsLoadingDynamicUIResources())
	{
		return 1;
	}
	m_tutorialTime = time;
	m_tutorialShown = static_cast<char>(tutorial);
	m_tutorialIndex = tutorial;
	m_tutorialFlags = flags;
	m_tutorialState = UserTutorialState_Waiting;
	char path[256];
	sprintf_s(path, sizeof(path), "ui\\frontend\\tutorials\\%s", g_User_TutorialNames[tutorial]);
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(m_tutorialSound, 0, 0);
	GameDataLoader::AddDynamicUIResource(path, ::eResourceType_SumoTool);
	GameDataLoader::StartLoadDynamicUIResources();
	return 1;
}

// A new user: the control options' defaults (rumble and pilot aid on, button layout 2), no stats
// (a grow step of 1), the seed 0x12345678, no device; then Initialise(1), no retry event and the
// fruit machine mode 10.
User::User()
{
	m_controlOptions.m_invertStunts = 0;
	m_controlOptions.m_invertFlight = 0;
	m_controlOptions.m_flightAssist = 0;
	m_controlOptions.m_tiltOn = 0;
	m_controlOptions.m_advanced = 0;
	m_controlOptions.m_altControl = UserControlOptions::kAltControl_Pad;
	m_controlOptions.m_buttonPosition = UserControlOptions::kButtonPosition_Low;
	m_controlOptions.m_rumble = 1;
	m_controlOptions.m_pilotAid = 1;
	m_device = 0xFFFFFFFF;
	Initialise(1);
	m_retryEvent = -1;
	m_retryCount = 0;
	m_allStarPoints = 0;
	m_fruitMachineMode = kFruitMachineMode_None;
	m_tutorialIndex = 0;
}

// The destructor is the stat array's (its storage freed unless borrowed, then emptied).

User::~User()
{
}

void User::UpdateProgressionAwards()
{
	if (g_ASNProfile == 0 || cFrontEndManager::m_bIsCheatOn != 0)
	{
		return;
	}
	const int stars = FeGameDatabaseHelpers::GetStarsEarned();
	const Racer* const racer = FindMyRacer();
	if (racer != 0)
	{
		const int index = racer->m_index;
		if (RaceHandler::m_pGameType->Succeeded(index) != 0
			&& GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Meteor Strike") <= stars)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Meteor Strike", 1, 0);
			if (GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Star Phantasy") <= stars)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Star Phantasy", 1, 0);
				if (GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("All Stars") <= stars)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "All Stars", 1, 0);
				}
			}
		}
	}
	FeGameDatabaseHelpers::GetUnlockedWTChapters();
	char bonanza[14] = "Bonanza Bros!";
	if (FeGameDatabaseHelpers::GetModsWon() >= FeGameDatabaseHelpers::GetMaxModsWon())
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, bonanza, 1, 0);
	}
	if (FeGameDatabaseHelpers::IsWTChapterCompleted(4))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "De Rol Le Credits", 1, 0);
	}
	const float complete = FeGameDatabaseHelpers::GetGameCompletePercentage();
	if (static_cast<double>(complete) >= static_cast<double>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Rank B")))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Rank B", 1, 0);
	}
	if (static_cast<double>(complete) >= static_cast<double>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Rank A")))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Rank A", 1, 0);
	}
	if (static_cast<double>(complete) >= static_cast<double>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Rank S")))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Rank S", 1, 0);
	}
	if (static_cast<double>(complete) >= static_cast<double>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("SEGA All Star")))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "SEGA All Star", 1, 0);
	}
	if (static_cast<double>(complete) >= static_cast<double>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("SEGA Super Star")))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "SEGA Super Star", 1, 0);
	}
	unsigned int played;
	{
		const ::std::vector<TrackInfo* > normal = FeGameDatabaseHelpers::GetPlayedNoneArenaTracks(true);
		const ::std::vector<TrackInfo* > mirrored = FeGameDatabaseHelpers::GetPlayedMirroredNoneArenaTracks(true);
		played = static_cast<unsigned int>(mirrored.size() + 5 + normal.size());
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Nomad") <= static_cast<int>(played))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Nomad", 1, 0);
	}
	if (g_GameConfig.m_numLocal > 3)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "House Party Of The Dead", 1, 0);
	}
	int fantasy = 0;
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetUnlockedGPs();
	const int count = static_cast<int>(gps.size());
	bool victoryLane = true;
	bool gale = true;
	bool hero = true;
	for (int i = 0; i < count; ++i)
	{
		const GPInfo* const gp = gps[i];
		bool counted = false;
		for (int medal = 0; medal < 4; ++medal)
		{
			if (gp->m_bestPositions[medal] == 0)
			{
				if (!counted)
				{
					counted = true;
					++fantasy;
				}
				if (medal == 2)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "You're Doing Great!", 1, 0);
				}
				else if (medal == 3)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "The King Of Speed", 1, 0);
				}
			}
		}
		if (victoryLane || gale)
		{
			if (g_ASNProfile->m_allStarClass == 0)
			{
				victoryLane = false;
				gale = false;
			}
			else
			{
				const unsigned int expert = static_cast<unsigned int>(gp->m_bestPositions[3]);
				if (expert != 1)
				{
					victoryLane = false;
				}
				if (expert > 3)
				{
					gale = false;
				}
			}
		}
		if (hero && static_cast<unsigned int>(gp->m_bestPositions[3]) > 3 && static_cast<unsigned int>(gp->m_bestPositions[2]) > 3
			&& static_cast<unsigned int>(gp->m_bestPositions[1]) > 3 && static_cast<unsigned int>(gp->m_bestPositions[0]) > 3)
		{
			hero = false;
		}
		if (gps.size() < 10)
		{
			victoryLane = false;
			hero = false;
		}
	}
	victoryLane = ::cProgressUnlockHelpers::HaveWeCompletedAllGpsInExpert();
	gale = ::cProgressUnlockHelpers::HaveWePassedAllGpsInExpert();
	if (static_cast<unsigned int>(count) >= 6)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Holosseum", 1, 0);
	}
	if (fantasy > 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Welcome To The Fantasy Zone", 1, 0);
	}
	if (victoryLane)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Welcome To Victory Lane", 1, 0);
	}
	if (gale)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Gale Racer", 1, 0);
	}
	if (hero)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Racing Hero", 1, 0);
	}
	const unsigned int unlocked = static_cast<unsigned int>(FeGameDatabaseHelpers::GetAllUnlockedCharacters(false, true).size());
	const unsigned int all = static_cast<unsigned int>(FeGameDatabaseHelpers::GetAllCharacters(false, true).size());
	if (static_cast<int>(all) <= static_cast<int>(unlocked))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(this, "Takes AGES", 1, 0);
	}
}

int User::GetFruitMachineChallenge() const
{
	if (m_fruitMachine == kFruitMachine_Challenge)
	{
		return m_fruitMachineChallenge;
	}
	return 0;
}
