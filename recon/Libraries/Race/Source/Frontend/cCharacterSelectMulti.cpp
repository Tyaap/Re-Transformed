#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "cButtonBar.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cPartyPlayChooseNetType.h"
#include "cPartyPlayGameModeSelect.h"
#include "SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "cTouchAreaList.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/RacingGame/cCharacterLoader.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cMainMenuScene.h"
#include "cStartGame.h"
#include "cLobby.h"
#include "cSingleRaceDiffSelect.h"
#include "cWorldTourEventDetailsAndDiffSelect.h"
#include "cGrandPrixDiffSelect.h"
#include "cTimeAttackSelect.h"
#include "cPartyPlayDiffSelect.h"
#include "cPartyPlayNoneGPTrackSelect.h"
#include "cTouchMenuHelper.h"
#include "cMouseMenuHelper.h"
#include "cLicence.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeCamera.h"
#include "cPartyMenu.h"
#include "cWorldTourSelectEvent.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <vector>
#include <stdio.h>
#include <string.h>
#include <new>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input.
	enum
	{
		kStep_Input = 0
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: the pointer area killed, five frames to settle, its parts
	// triggered off, waiting for them.
	enum
	{
		kPostStep_Begin = 0,
		kPostStep_Settle = 1,
		kPostStep_Close = 2,
		kPostStep_Closing = 3
	};

	const unsigned int kNoPad = 0xFFFFF;

	const unsigned int kSlots = 5;
	const unsigned int kFullRoster = 35;
	const unsigned int kRandomCells = 14;
}

unsigned char g_cCharacterSelectMulti_selectionChanged[5];  // 0x00C51BB8
unsigned int g_cCharacterSelectMulti_numCharacterCells;  // 0x00C51BC4
std::vector<RacerInfo*> cCharacterSelectMulti::m_unlockedchars;  // 0x00C51C08  the unlocked RacerInfos

unsigned int cCharacterSelectMulti::m_uiSelectedMod[5];  // 0x00C51B90

// The grid
std::vector<RacerInfo*> g_cCharacterSelectMulti_gridCells;  // 0x00C51C18  the cells of the grid

unsigned int cCharacterSelectMulti::m_uiSelectedChar[5];  // 0x00C51BA4

bool g_s_bNeverInitialised = true;  // 0x00BA21A0  s_bNeverInitialised
char g_cCharacterSelectMulti_secondaryScene[] = "CHARACTER_SELECT";  // 0x00BA21A4  the second screen's scene name
char g_cCharacterSelectMulti_noScene[] = "XX";  // 0x00BA21B8  the scene name of a player without a scene
unsigned int g_cCharacterSelectMulti_lastRacer;  // 0x00C51BC0  the data base's last racer

unsigned int cCharacterSelectMulti::GetNumSelectingPlayers()
{
	int count = PartyManager::CountMemberNum();
	// in a party mini game one player uses the secondary screen and does not pick
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
	{
		--count;
	}
	return count;
}

int cCharacterSelectMulti::GetNumScreens()
{
	if (GetNumSelectingPlayers() != 1
		&& !(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		&& IsDRCPlayerInParty())
	{
		return 2;
	}
	return 1;
}

int cCharacterSelectMulti::HasSwitchFinished()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
	{
		return static_cast<int>(SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad);
	}
	return static_cast<int>(kNoPad);
}

void cCharacterSelectMulti::FillOutOldPlayerArray()
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_oldPads[i] = 99;
		if (i <PartyManager::CountMemberNum())
		{
			m_oldPads[i] = PartyManager::GetPadIndexByCount(i);
		}
	}
}

// the pad of the member that was not there when FillOutOldPlayerArray last ran
unsigned int cCharacterSelectMulti::FindNewPlayerPadIndex()
{
	unsigned int result = 0;
	for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(i);
		bool found = false;
		for (int slot = 0; slot < 4; ++slot)
		{
			if (pad == m_oldPads[slot])
			{
				found = true;
			}
		}
		if (!found)
		{
			result = pad;
		}
	}
	return result;
}

// The announcer names the mod: the standard one, the stat mods by their kind (the super variants alike) and
// the sixth (pack) mod by its pack.
void cCharacterSelectMulti::PlayModAudio(unsigned int mod, RacerInfo* racer)
{
	if (mod == 0)
	{
		Announcer::PlayAnnouncerShout(HASH_Mod_Standard, 0, 0, 2000);
		return;
	}
	if (mod - 1 <= 4)
	{
		const unsigned int kind = mod == 1 ? racer->m_challengeMod : racer->m_levelUpMods[mod - 2];
		if (kind == Hash("Balanced") || kind == Hash("BalancedSuper"))
		{
			Announcer::PlayAnnouncerShout(HASH_Mod_Balanced, 0, 0, 2000);
		}
		if (kind == Hash("Acceleration") || kind == Hash("AccelerationSuper"))
		{
			Announcer::PlayAnnouncerShout(HASH_Mod_Acceleration, 0, 0, 2000);
		}
		if (kind == Hash("Handling") || kind == Hash("HandlingSuper"))
		{
			Announcer::PlayAnnouncerShout(HASH_Mod_Handling, 0, 0, 2000);
		}
		if (kind == Hash("Speed") || kind == Hash("SpeedSuper"))
		{
			Announcer::PlayAnnouncerShout(HASH_Mod_Speed, 0, 0, 2000);
		}
		if (kind == Hash("Boost") || kind == Hash("BoostSuper"))
		{
			Announcer::PlayAnnouncerShout(HASH_Mod_Boost, 0, 0, 2000);
		}
	}
	if (mod == 6)
	{
		const unsigned int pack = racer->m_superMod;
		if (pack == Hash("SaturnPackMod"))
		{
			Announcer::PlayAnnouncerShout(HASH_Saturn_Mod, 0, 0, 2000);
		}
		if (pack == Hash("ArcadePackMod"))
		{
			Announcer::PlayAnnouncerShout(HASH_Arcade_Mod, 0, 0, 2000);
		}
		if (pack == Hash("GenesisPackMod"))
		{
			Announcer::PlayAnnouncerShout(HASH_Genesis_Mod, 0, 0, 2000);
		}
		if (pack == Hash("AllStarsPackMod"))
		{
			Announcer::PlayAnnouncerShout(HASH_VIP_Mod, 0, 0, 2000);
		}
		if (pack == Hash("DreamcastPackMod"))
		{
			Announcer::PlayAnnouncerShout(HASH_Dreamcast_Mod, 0, 0, 2000);
		}
		if (pack == Hash("AgesPackMod"))
		{
			Announcer::PlayAnnouncerShout(HASH_AGES_Mod, 0, 0, 2000);
		}
	}
}

bool cCharacterSelectMulti::IsMainGroupAnimFinished()
{
	char name[100];
	sprintf_s(name, sizeof(name), "%s\\MAINGROUP", m_sceneName);
	if (ToolSceneManager()->IsObjectAnimFinished(Hash(name)) == 0)
	{
		return false;
	}
	PartyManager::CountMemberNum();
	return true;
}

bool cCharacterSelectMulti::IsOnRandomSlot(unsigned int pad)
{
	if (g_cCharacterSelectMulti_numCharacterCells == kFullRoster)
	{
		return false;
	}
	return g_cCharacterSelectMulti_numCharacterCells <= m_uiSelectedChar[pad];
}

int cCharacterSelectMulti::GetRandomSlotWidth()
{
	if (g_cCharacterSelectMulti_numCharacterCells < 30)
	{
		return 30 - static_cast<int>(g_cCharacterSelectMulti_numCharacterCells);
	}
	return static_cast<int>(kFullRoster) - static_cast<int>(g_cCharacterSelectMulti_numCharacterCells);
}

bool cCharacterSelectMulti::DoesPlayerNeedToPick(unsigned int pad)
{
	return pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
		cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad);
}

void cCharacterSelectMulti::GetPlayerScreenInfo(unsigned int pad, char** sceneName, unsigned int& screen, bool& secondary,
	unsigned int& loaderSlot)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		// the mini game's secondary screen player: no scene
		*sceneName = g_cCharacterSelectMulti_noScene;
		screen = 0xFFFF;
		secondary = true;
		loaderSlot = 5;
		return;
	}
	if (pad == (m_useSecondaryPad != 0 ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		*sceneName = g_cCharacterSelectMulti_secondaryScene;
		screen = 0;
		secondary = true;
		loaderSlot = 0;
		return;
	}

	*sceneName = m_sceneName;
	secondary = false;
	if (GetNumSelectingPlayers() == 1)
	{
		screen = 0;
		loaderSlot = 0;
		return;
	}
	screen = pad;
	loaderSlot = pad + 1;
}

bool cCharacterSelectMulti::IsCharacterMii(unsigned int cell)
{
	return (cCharacterSelectMulti::m_unlockedchars[cell] != 0 && cCharacterSelectMulti::m_unlockedchars[cell]->m_hash == Hash("mii")) ? 1 : 0;
}

bool cCharacterSelectMulti::IsCharacterAvailable(unsigned int cell)
{
	if (cCharacterSelectMulti::m_unlockedchars.size() <= cell)
	{
		return 0;
	}
	if (cCharacterSelectMulti::m_unlockedchars[cell] != 0 && cCharacterSelectMulti::m_unlockedchars[cell]->m_hash == Hash("avatar"))
	{
		return 1;
	}

	// online: the host's rules decide
	if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ||
		(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && !cPartyPlayGameModeSelect::m_bModeIsMinigame)) &&
		!cPartyPlayChooseNetType::m_bIsLocal && Network_IsJoinedGame() && cell < cCharacterSelectMulti::m_unlockedchars.size())
	{
		if (IsCharacterMii(cell) != 0)
		{
			return 0;
		}
		if (!Network_IsCharacterAvailable(cCharacterSelectMulti::m_unlockedchars[cell]->m_networkId))
		{
			return 0;
		}
	}

	// the mini games built around a character do not offer that character
	if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame) &&
		cPartyPlayGameModeSelect::m_uiModeSelectedHash == Hash("Shinobi") &&
		(cCharacterSelectMulti::m_unlockedchars[cell] != 0 && cCharacterSelectMulti::m_unlockedchars[cell]->m_hash == Hash("joemusashi")))
	{
		return 0;
	}
	if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame) &&
		cPartyPlayGameModeSelect::m_uiModeSelectedHash == Hash("BillyHatcher") &&
		(cCharacterSelectMulti::m_unlockedchars[cell] != 0 && cCharacterSelectMulti::m_unlockedchars[cell]->m_hash == Hash("aiai")))
	{
		return 0;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_TimeAttack &&
		(cCharacterSelectMulti::m_unlockedchars[cell] != 0 && cCharacterSelectMulti::m_unlockedchars[cell]->m_hash == Hash("mii")))
	{
		return 0;
	}

	// taken by a player who has confirmed it
	for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
	{
		if (m_uiSelectedChar[PartyManager::GetPadIndexByCount(i)] == cell)
		{
			if (m_confirmed[(PartyManager::GetPadIndexByCount(i))] != 0)
			{
				return 0;
			}
			if (m_choosingMod[(PartyManager::GetPadIndexByCount(i))] != 0)
			{
				return 0;
			}
			if (m_choosingMod[(PartyManager::GetPadIndexByCount(i))] != 0)
			{
				return 0;
			}
		}
	}
	return 1;
}

// The progress bars of the grid: full for the characters that can be picked.
void cCharacterSelectMulti::SortOutSelctability()
{
	const unsigned int screens = GetNumScreens();
	const unsigned int available = Hash("POS_2");
	const unsigned int unavailable = Hash("POS_1");
	for (unsigned int screen = 0; screen < screens; ++screen)
	{
		const char* const scene = screen == 0 ? m_sceneName : g_cCharacterSelectMulti_secondaryScene;
		for (unsigned int cell = 0; cell < cCharacterSelectMulti::m_unlockedchars.size(); ++cell)
		{
			char name[100];
			sprintf_s(name, sizeof(name), "%s\\PROGRESS_%d", scene, cell);
			if (IsCharacterAvailable(cell))
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), available, available, PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), unavailable, unavailable, PLAYBACK_LINEAR, true);
			}
		}
	}
}

// Loads the pad's picked character into its loader (a locked cell shows "Locked", the random slot
// "Random"), with the pad's user id for the Mii.
void cCharacterSelectMulti::ShowCharacter(int pad)
{
	char* scene;
	unsigned int screen;
	bool secondary;
	unsigned int loaderSlot;
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	const SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetUser(pad);
	const unsigned int cell = m_uiSelectedChar[pad];
	const unsigned int userId = user->m_pImpl->m_pad;
	const char* name;
	if (cell < cCharacterSelectMulti::m_unlockedchars.size())
	{
		name = cCharacterSelectMulti::m_unlockedchars[cell]->m_pName;
	}
	else if (g_cCharacterSelectMulti_numCharacterCells == kFullRoster || cell < g_cCharacterSelectMulti_numCharacterCells)
	{
		name = "Locked";
	}
	else
	{
		name = "Random";
	}
	m_pLoaders[loaderSlot]->TriggerLoad(Hash(name), loaderSlot, userId);
}

void cCharacterSelectMulti::ClearData()
{
	const unsigned int numMembers = PartyManager::CountMemberNum();
	for (unsigned int i = 0; i < numMembers; ++i)
	{
		const unsigned int numUnlocked = cCharacterSelectMulti::m_unlockedchars.size();
		if (m_uiSelectedChar[PartyManager::GetPadIndexByCount(i)] < numUnlocked)
		{
			RacerInfo* const info = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[PartyManager::GetPadIndexByCount(i)]];
			if (info != 0)
			{
				info->m_new = false;
			}
		}
	}

	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	scenes->KillScene(Hash(m_sceneName));
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	if (GetNumScreens() == 2)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
		ToolSceneManager()->KillScene(Hash(g_cCharacterSelectMulti_secondaryScene));
		ToolSceneManager()->KillScene(Hash("GRADS_WIIU"));
	}
}

// flashes the stat pips a newly highlighted mod changes (from the old mod's values to the new)
void cCharacterSelectMulti::FlashMods(RacerInfo* racer, RacerModsInfo* oldMod, RacerModsInfo* newMod, unsigned int pad)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	char* sceneName;
	unsigned int screen;
	bool secondary;
	unsigned int unused;
	GetPlayerScreenInfo(pad, &sceneName, screen, secondary, unused);
	const unsigned int modBits[7] = { RacerInfo::kMod_Default, RacerInfo::kMod_Challenge, RacerInfo::kMod_LevelUp1,
		RacerInfo::kMod_LevelUp2, RacerInfo::kMod_LevelUp3, RacerInfo::kMod_LevelUp4, RacerInfo::kMod_Super };
	if ((racer->m_unlockedMods & modBits[m_uiSelectedMod[pad]]) == 0)
	{
		return;
	}
	char name[100];
	// one stat bar: a bar that becomes full fades in, the pips up to the higher of the two values flash
	// (the sixth pip only when it is not the faded-in full bar)
	{
		const int change = newMod->m_speed - oldMod->m_speed;
		const int total = racer->m_speed + newMod->m_speed;
		if (change != 0 && total == 6)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_SPEED_%d_GROUP", sceneName, screen + 1, total);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("FADE_END"), Hash("FADE_END"), PLAYBACK_LINEAR, true);
		}
		for (int pip = 1;; ++pip)
		{
			const int last = change > 0 ? racer->m_speed + change + oldMod->m_speed : total;
			if (last < pip)
			{
				break;
			}
			if (pip != 6 || total != 6)
			{
				sprintf_s(name, sizeof(name), "%s\\P%d_SPEED_%d_GROUP", sceneName, screen + 1, pip);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_2"), Hash("KEYFRAME_2"), PLAYBACK_LINEAR, true);
			}
		}
	}
	{
		const int change = newMod->m_acceleration - oldMod->m_acceleration;
		const int total = racer->m_acceleration + newMod->m_acceleration;
		if (change != 0 && total == 6)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_ACC_%d_GROUP", sceneName, screen + 1, total);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("FADE_END"), Hash("FADE_END"), PLAYBACK_LINEAR, true);
		}
		for (int pip = 1;; ++pip)
		{
			const int last = change > 0 ? racer->m_acceleration + change + oldMod->m_acceleration : total;
			if (last < pip)
			{
				break;
			}
			if (pip != 6 || total != 6)
			{
				sprintf_s(name, sizeof(name), "%s\\P%d_ACC_%d_GROUP", sceneName, screen + 1, pip);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_2"), Hash("KEYFRAME_2"), PLAYBACK_LINEAR, true);
			}
		}
	}
	{
		const int change = newMod->m_handling - oldMod->m_handling;
		const int total = racer->m_handling + newMod->m_handling;
		if (change != 0 && total == 6)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_HAND_%d_GROUP", sceneName, screen + 1, total);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("FADE_END"), Hash("FADE_END"), PLAYBACK_LINEAR, true);
		}
		for (int pip = 1;; ++pip)
		{
			const int last = change > 0 ? racer->m_handling + change + oldMod->m_handling : total;
			if (last < pip)
			{
				break;
			}
			if (pip != 6 || total != 6)
			{
				sprintf_s(name, sizeof(name), "%s\\P%d_HAND_%d_GROUP", sceneName, screen + 1, pip);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_2"), Hash("KEYFRAME_2"), PLAYBACK_LINEAR, true);
			}
		}
	}
	{
		const int change = newMod->m_boost - oldMod->m_boost;
		const int total = racer->m_boost + newMod->m_boost;
		if (change != 0 && total == 6)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_BOOST_%d_GROUP", sceneName, screen + 1, total);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("FADE_END"), Hash("FADE_END"), PLAYBACK_LINEAR, true);
		}
		for (int pip = 1;; ++pip)
		{
			const int last = change > 0 ? racer->m_boost + change + oldMod->m_boost : total;
			if (last < pip)
			{
				break;
			}
			if (pip != 6 || total != 6)
			{
				sprintf_s(name, sizeof(name), "%s\\P%d_BOOST_%d_GROUP", sceneName, screen + 1, pip);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_2"), Hash("KEYFRAME_2"), PLAYBACK_LINEAR, true);
			}
		}
	}
	{
		const int change = newMod->m_allStar - oldMod->m_allStar;
		const int total = racer->m_allStar + newMod->m_allStar;
		if (change != 0 && total == 6)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_STAR_%d_GROUP", sceneName, screen + 1, total);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("FADE_END"), Hash("FADE_END"), PLAYBACK_LINEAR, true);
		}
		for (int pip = 1;; ++pip)
		{
			const int last = change > 0 ? racer->m_allStar + change + oldMod->m_allStar : total;
			if (last < pip)
			{
				break;
			}
			if (pip != 6 || total != 6)
			{
				sprintf_s(name, sizeof(name), "%s\\P%d_STAR_%d_GROUP", sceneName, screen + 1, pip);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_2"), Hash("KEYFRAME_2"), PLAYBACK_LINEAR, true);
			}
		}
	}
}

// the seven mod pips of a player's panel: on for every mod the highlighted racer has
void cCharacterSelectMulti::FixUpPips(unsigned int pad)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	char* sceneName;
	unsigned int screen;
	bool secondary;
	unsigned int unused;
	GetPlayerScreenInfo(pad, &sceneName, screen, secondary, unused);
	if (PartyManager::CountMemberNum() == 1)
	{
		screen = 0;
	}
	const unsigned int cell = m_uiSelectedChar[pad];
	const RacerInfo* const info =
		(g_cCharacterSelectMulti_numCharacterCells == kFullRoster || cell < g_cCharacterSelectMulti_numCharacterCells) ? cCharacterSelectMulti::m_unlockedchars[cell] : 0;
	char name[100];
	if (info != 0)
	{
		// one mod pip: lit when the character has the mod
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_1", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 1))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_2", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 2))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_3", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 4))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_4", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 8))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_5", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 0x10))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_6", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 0x20))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_7", sceneName, screen + 1);
		if (FeGameDatabaseHelpers::HasCharacterGotMod(info->m_hash, 0x40))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
	}
	else
	{
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_1", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_2", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_3", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_4", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_5", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_6", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_PIP_7", sceneName, screen + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("OFF"), PLAYBACK_LINEAR, true);
	}
}

int cCharacterSelectMulti::FindVirtualGamepadPad()
{
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const int pad = PartyManager::GetPadIndexByCount(member);
		SlInputDevice* const gamepad = g_InputDevicesByPad[pad];
		if (gamepad == 0)
		{
			continue;
		}
		if (_stricmp("SlGamepadVirtual_Platform", gamepad->GetClassName()) != 0 &&
			_stricmp("SlGamepadMenu_Platform", gamepad->GetClassName()) != 0)
		{
			continue;
		}
		if (gamepad->GetType() == SlInputDeviceType_Keyboard)
		{
			return pad;
		}
	}
	return -1;
}

void cCharacterSelectMulti::Finish()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_sceneActive = 0;
	if (m_backingOut == 0)
	{
		// everybody ready
		if (cPartyMenu::m_bQuitPartyMenu)
		{
			cPartyMenu::m_bQuitPartyMenu = false;
			cPartyMenu::m_bCheckPartyMinigamePlayers = false;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
			return;
		}
		const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
		if (mode != eFrontEndMode_PartyPlay && mode != eFrontEndMode_Online)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cStartGame", new ::cStartGame(), 3);
			return;
		}
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_networkErrorShown) != 0 && cLobby::m_bFromLobby)
		{
			cLobby::m_bFromLobby = false;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
			return;
		}
		if (mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cStartGame", new ::cStartGame(), 3);
			return;
		}
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_networkInGame) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cStartGame", new ::cStartGame(), 3);
			return;
		}
		// online: the members' characters go to the party, then back to the lobby
		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			int character;
			if (g_cCharacterSelectMulti_numCharacterCells == kFullRoster ||
				m_uiSelectedChar[PartyManager::GetPadIndexByCount(member)] < g_cCharacterSelectMulti_numCharacterCells)
			{
				character = m_uiSelectedChar[PartyManager::GetPadIndexByCount(member)];
			}
			else
			{
				character = -1;
			}
			PartyManager::SetMemberCharacter(PartyManager::GetPadIndexByCount(member), character);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
		return;
	}

	// backed out
	switch (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode)
	{
	case eFrontEndMode_SingleRace:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cSingleRaceDiffSelect", new ::cSingleRaceDiffSelect(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		break;
	case eFrontEndMode_WorldTour:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourEventDetailsAndDiffSelect",
			new cWorldTourEventDetailsAndDiffSelect(), 3);
		cWorldTourSelectEvent::m_bResetAssets = true;
		break;
	case eFrontEndMode_GrandPrix:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cGrandPrixDiffSelect", new ::cGrandPrixDiffSelect(), 3);
		break;
	case eFrontEndMode_TimeAttack:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cTimeAttackSelect", new ::cTimeAttackSelect(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		break;
	case eFrontEndMode_Online:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		break;
	case eFrontEndMode_PartyPlay:
		if (cLobby::m_bFromLobby)
		{
			cLobby::m_bFromLobby = false;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
		}
		else if (!cPartyPlayGameModeSelect::m_bModeIsMinigame)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayDiffSelect", new ::cPartyPlayDiffSelect(), 3);
		}
		else
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayNoneGPTrackSelect", new ::cPartyPlayNoneGPTrackSelect(), 3);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		break;
	}
	// a virtual (keyboard / mouse) pad other than the master's switches the master gamepad's cursor flag
	const int virtualPad = FindVirtualGamepadPad();
	if (virtualPad != static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) && virtualPad >= 0 &&
		g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice] != 0)
	{
		static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice])->m_subPadActive[1] = 1;
	}
}

// Left (8) / right (0x10) through the character's owned mods (indices 0 .. 6).
void cCharacterSelectMulti::SelectMod(unsigned int pad, unsigned int direction)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	char* scene;
	unsigned int screen;
	bool secondary;
	unsigned int loaderSlot;
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	if (GetNumSelectingPlayers() == 1)
	{
		screen = 0;
	}
	if (direction == 0)
	{
		return;
	}
	unsigned int* const mod = &cCharacterSelectMulti::m_uiSelectedMod[pad];
	const unsigned int previous = *mod;
	char name[100];
	char start[30];
	char end[30];
	if (direction == 8)
	{
		if (previous == 0)
		{
			return;
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_MOD_GROUP", scene, screen + 1);
		GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("LEFT_SELECT_START"), Hash("SWITCH_LEFT"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, screen + 1);
		sprintf_s(start, sizeof(start), "POS_%d_START", *mod);
		sprintf_s(end, sizeof(end), "POS_%d_END", *mod);
		GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		m_switchedRight[pad] = 0;           // switched to the left
		m_padBusy[pad] = 1;
		--*mod;
		const RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]];
		if (!FeGameDatabaseHelpers::HasCharacterGotModIndex(racer->m_hash, *mod))
		{
			for (;;)
			{
				--*mod;
				if (*mod > 6)
				{
					// wrapped below the first mod: the last owned one
					*mod = 6;
					while (!FeGameDatabaseHelpers::HasCharacterGotModIndex(racer->m_hash, *mod))
					{
						--*mod;
					}
					break;
				}
				if (FeGameDatabaseHelpers::HasCharacterGotModIndex(racer->m_hash, *mod))
				{
					break;
				}
			}
		}
		FixUpPips(pad);
	}
	else
	{
		if (direction != 0x10 || previous >= 6)
		{
			return;
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_MOD_GROUP", scene, screen + 1);
		GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("RIGHT_SELECT_START"), Hash("SWITCH_RIGHT"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, screen + 1);
		sprintf_s(start, sizeof(start), "POS_%d_START", *mod + 1);
		sprintf_s(end, sizeof(end), "POS_%d_END", *mod + 1);
		GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		m_switchedRight[pad] = 1;           // switched to the right
		m_padBusy[pad] = 1;
		++*mod;
		const RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]];
		while (!FeGameDatabaseHelpers::HasCharacterGotModIndex(racer->m_hash, *mod))
		{
			++*mod;
			if (*mod > 6)
			{
				*mod = previous;
				break;
			}
		}
		FixUpPips(pad);
		if (*mod == previous)
		{
			return;
		}
	}
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
}

// Resets the stat bars' flash objects, then flashes the bars the selected mod changes.
void cCharacterSelectMulti::TriggerFlash(unsigned int pad)
{
	char* scene;
	unsigned int screen;
	bool secondary;
	unsigned int loaderSlot;
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	RacerInfo* racer = 0;
	if (g_cCharacterSelectMulti_numCharacterCells == kFullRoster || m_uiSelectedChar[pad] < g_cCharacterSelectMulti_numCharacterCells)
	{
		racer = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]];
	}
	const int player = screen + 1;
	for (int level = 1; level <= 6; ++level)
	{
		char name[100];
		sprintf_s(name, sizeof(name), "%s\\P%d_SPEED_%d_FLASH", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_ACC_%d_FLASH", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_HAND_%d_FLASH", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_BOOST_%d_FLASH", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_STAR_%d_FLASH", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_SPEED_%d_GROUP", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_ACC_%d_GROUP", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_HAND_%d_GROUP", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_BOOST_%d_GROUP", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_STAR_%d_GROUP", scene, player, level);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
	}
	if (racer == 0)
	{
		return;
	}
	// the mods per selection index: the default, the challenge mod, the four level-up mods and the super mod last
	RacerModsInfo* mods[7];
	mods[0] = GameDatabase::GetRacerModsInfo(racer->m_defaultMod);
	mods[1] = GameDatabase::GetRacerModsInfo(racer->m_challengeMod);
	mods[2] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[0]);
	mods[3] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[1]);
	mods[4] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[2]);
	mods[5] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[3]);
	mods[6] = GameDatabase::GetRacerModsInfo(racer->m_superMod);
	FlashMods(racer, mods[0], mods[m_uiSelectedMod[pad]], pad);
}

// The character loaders follow the layout: each member's loader gets the secondary-screen flag
// and the scene's character node.
void cCharacterSelectMulti::CharactersLayoutChange()
{
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		char* scene;
		unsigned int screen;
		bool secondary;
		unsigned int loaderSlot;
		GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
		const SePtr<SeWindowNode> node = m_characterNode;
		cCharacterLoader* const loader = m_pLoaders[loaderSlot];
		loader->m_secondary = secondary;
		loader->m_window = node;
	}
}

// Fills the 35 cells of the grid: the unlocked characters' icons (with the maxed / new badges), the locked
// ones, the empty cells, and the wide random slot (moved and given a touch area) after the last character.
void cCharacterSelectMulti::SetUpGrid()
{
	char name[100];
	const unsigned int screens = GetNumScreens();
	for (unsigned int screen = 0; screen < screens; ++screen)
	{
		const char* const scene = screen == 0 ? m_sceneName : g_cCharacterSelectMulti_secondaryScene;
		for (unsigned int cell = 0; cell < cCharacterSelectMulti::m_unlockedchars.size(); ++cell)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_STATE_%d", scene, cell);
			ToolSceneManager()->SetNewTexture(Hash(name), cCharacterSelectMulti::m_unlockedchars[cell]->m_charSelectIconHash);
			sprintf_s(name, sizeof(name), "%s\\CHAR_GLOW_%d", scene, cell);
			ToolSceneManager()->SetNewTexture(Hash(name), cCharacterSelectMulti::m_unlockedchars[cell]->m_charSelectIconGlowHash);
			sprintf_s(name, sizeof(name), "%s\\MAXED_ICON_%d", scene, cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			if (cCharacterSelectMulti::m_unlockedchars[cell]->m_unlockedMods == RacerInfo::kMod_All)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_Maxed.tga"));
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			const RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[cell];
			if (racer->m_unlocked && racer->m_new)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\PROGRESS_%d", scene, cell);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, true);
		}

		const std::vector<RacerInfo*> locked = FeGameDatabaseHelpers::GetLockedCharacters(true);
		for (unsigned int cell = cCharacterSelectMulti::m_unlockedchars.size(); cell < cCharacterSelectMulti::m_unlockedchars.size() + locked.size(); ++cell)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_STATE_%d", scene, cell);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Locked_Normal.tga"));
			sprintf_s(name, sizeof(name), "%s\\CHAR_GLOW_%d", scene, cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\MAXED_ICON_%d", scene, cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			ToolSceneManager()->HideObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_STATE_%d", cell);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Locked_Normal.tga"));
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_GLOW_%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\MAXED_ICON_%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
			}
		}
		for (unsigned int cell = static_cast<unsigned int>(locked.size()) + cCharacterSelectMulti::m_unlockedchars.size(); cell < kFullRoster; ++cell)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_STATE_%d", scene, cell);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Locked_Normal.tga"));
			sprintf_s(name, sizeof(name), "%s\\CHAR_GLOW_%d", scene, cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\MAXED_ICON_%d", scene, cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_STATE_%d", cell);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Locked_Normal.tga"));
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_GLOW_%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\MAXED_ICON_%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
			}
		}

		g_cCharacterSelectMulti_numCharacterCells = g_cCharacterSelectMulti_gridCells.size();
		sprintf_s(name, sizeof(name), "%s\\CHAR_TOP_2_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_TOP_3_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_2_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_3_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_4_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_5_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_EXTRA_4_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\CHAR_EXTRA_5_COL_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
		if (m_useSecondaryPad != 0)
		{
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_TOP_2_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_TOP_3_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_2_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_3_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_4_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_5_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_EXTRA_4_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_EXTRA_5_COL_MOVE");
			ToolSceneManager()->HideObject(Hash(name), true);
		}

		// the random slot takes the rest of the grid: its frame and its button
		switch (g_cCharacterSelectMulti_numCharacterCells)
		{
		case 22:
			sprintf_s(name, sizeof(name), "%s\\CHAR_TOP_3_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_TOP_3_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_TOP_3_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_TOP_3_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 23:
			sprintf_s(name, sizeof(name), "%s\\CHAR_TOP_2_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_TOP_2_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_TOP_2_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_TOP_2_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 25:
			sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_5_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_5_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_BOTTOM_5_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_BOTTOM_5_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 26:
			sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_4_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_4_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_BOTTOM_4_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_BOTTOM_4_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 27:
			sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_3_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_3_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_BOTTOM_3_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_BOTTOM_3_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 28:
			sprintf_s(name, sizeof(name), "%s\\CHAR_BOTTOM_2_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_BOTTOM_2_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_BOTTOM_2_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_BOTTOM_2_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 30:
			sprintf_s(name, sizeof(name), "%s\\CHAR_EXTRA_5_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_EXTRA_5_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_EXTRA_5_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_EXTRA_5_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		case 31:
			sprintf_s(name, sizeof(name), "%s\\CHAR_EXTRA_4_COL_MOVE", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_EXTRA_4_COL_MOVE");
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), "%s\\BUTTON_EXTRA_4_COL_SPEC", scene);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\BUTTON_EXTRA_4_COL_SPEC");
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash(name), g_cCharacterSelectMulti_numCharacterCells,
				::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			break;
		}

		// the cells the random slot covers are hidden (a single random cell keeps its own)
		unsigned int cell = g_cCharacterSelectMulti_numCharacterCells;
		if (cell == 24 || cell == 29 || cell == 34)
		{
			cell = g_cCharacterSelectMulti_numCharacterCells + 1;
		}
		for (; cell < kFullRoster; ++cell)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_%d_MOVE", scene, cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			if (m_useSecondaryPad != 0)
			{
				sprintf_s(name, sizeof(name), "CHARACTER_SELECT\\CHAR_%d_MOVE", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
			}
		}
		const unsigned int cells = g_cCharacterSelectMulti_numCharacterCells;
		if (cells == 24)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_STATE_24", scene);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Random_IconSmall.tga"));
		}
		else if (cells == 29)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_STATE_29", scene);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Random_IconSmall.tga"));
		}
		else if (cells == 34)
		{
			sprintf_s(name, sizeof(name), "%s\\CHAR_STATE_34", scene);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Random_IconSmall.tga"));
		}
	}
}

// Shows the pad's character panel: the name, the mod level and the stat bars (the base mods' values plus
// the racer's bonuses), the unlock text for a locked character, or the "join" prompt for an empty pad.
void cCharacterSelectMulti::UpdateStats(unsigned int pad, bool fromCurrent, bool jump, bool showJoin)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	const bool onRandom = g_cCharacterSelectMulti_numCharacterCells != kFullRoster &&
		g_cCharacterSelectMulti_numCharacterCells <= m_uiSelectedChar[pad];
	char* scene;
	unsigned int screen;
	bool secondary;
	unsigned int loaderSlot;
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	if (PartyManager::CountMemberNum() == 1)
	{
		screen = 0;
	}
	const int player = screen + 1;
	char name[100];
	const std::vector<RacerInfo*> unlocked = FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(true);
	const std::vector<RacerInfo*> locked = FeGameDatabaseHelpers::GetLockedCharacters(true);
	const unsigned int selected = m_uiSelectedChar[pad];

	if (unlocked.size() <= selected && !onRandom)  // (size() - 1 < in the original)
	{
		// a locked character: its unlock text
		sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, player);
		ToolSceneManager()->ShowObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_GROUP", scene, player);
		ToolSceneManager()->HideObject(Hash(name), true);
		if (secondary || GetNumSelectingPlayers() == 1)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_LEVEL", scene, player);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_TITLE", scene, player);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P%d_LEVEL_TEXT", scene, player);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_STATS", scene, player);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\P%d_UNLOCK_TEXT", scene, player);
		RacerInfo* const racer = locked[selected - unlocked.size()];
		SceneManager* const sceneManager = ToolSceneManager();
		sceneManager->ChangeTextObjectString(Hash(name), racer->m_unlockText);
		ToolSceneManager()->ShowObject(Hash(name), true);
		return;
	}

	if (showJoin && !secondary && GetNumSelectingPlayers() != 1)
	{
		// nobody on this pad yet: the join prompt
		sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, player);
		ToolSceneManager()->ShowObject(Hash(name), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_START"), Hash("MOD_ON_START"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_UNLOCK_TEXT", scene, player);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_GROUP", scene, player);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\P%d_STATS", scene, player);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\P%d_JOIN_GROUP", scene, player);
		ToolSceneManager()->ShowObject(Hash(name), true);
		SceneManager* const playScenes = ToolSceneManager();
		const unsigned int loopEnd = Hash("JOIN_LOOP_END");
		const unsigned int loopStart = Hash("JOIN_LOOP_START");
		const unsigned int start = Hash("JOIN_LOOP_START");
		playScenes->PlayObjectAnimByHash(Hash(name), start, loopStart, loopEnd, PLAYBACK_LINEAR, -1, true);
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ||
			(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal))
		{
			const unsigned int hash = Hash(name);
			GetSceneManager()->HideObject(hash, true);
		}
		return;
	}

	if (m_shownPlayers <PartyManager::CountMemberNum())
	{
		sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, player);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_START"), Hash("MOD_ON_START"), PLAYBACK_LINEAR, true);
	}

	// the title: the character's name or "random character"
	const RacerInfo* racer;
	char title[50];
	if (onRandom)
	{
		racer = 0;
		SceneManager* const scenes = ToolSceneManager();
		sprintf_s(title, sizeof(title), "%s", scenes->GetTextString(Hash(scene), Hash("RANDOM_CHARACTER")));
	}
	else
	{
		racer = unlocked[selected];
		strncpy_s(title, sizeof(title), racer->m_pDisplayName, sizeof(title));
	}
	CSizedStringGen* const titleText = m_pTitleTexts[pad];
	sprintf_s(titleText->m_pBuffer, 50, "%s", title);
	sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_TITLE", scene, player);
	ToolSceneManager()->ChangeTextObjectString(Hash(name), titleText);
	sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, player);
	ToolSceneManager()->ShowObject(Hash(name), true);
	sprintf_s(name, sizeof(name), "%s\\P%d_HALF_UNLOCK_TEXT", scene, player);
	ToolSceneManager()->HideObject(Hash(name), true);
	sprintf_s(name, sizeof(name), "%s\\P%d_UNLOCK_TEXT", scene, player);
	ToolSceneManager()->HideObject(Hash(name), true);

	// the mod pips
	sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, player);
	const unsigned int mod = m_uiSelectedMod[pad];
	char start[50];
	char end[50];
	sprintf_s(start, sizeof(start), "POS_%d_START", mod + 1);
	sprintf_s(end, sizeof(end), "POS_%d_END", mod + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
	FixUpPips(pad);

	sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_LEVEL", scene, player);
	CSizedStringGen* const levelText = m_pLevelTexts[pad];
	if (racer == 0)
	{
		// random: no level and empty bars
		sprintf_s(levelText->m_pBuffer, 50, "");
		ToolSceneManager()->ChangeTextObjectString(Hash(name), levelText);
		sprintf_s(name, sizeof(name), "%s\\P%d_LEVEL_TEXT", scene, player);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "%s\\P%d_SPEED_GROUP", scene, player);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_ACC_GROUP", scene, player);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_BOOST_GROUP", scene, player);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_HAND_GROUP", scene, player);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
		sprintf_s(name, sizeof(name), "%s\\P%d_STAR_GROUP", scene, player);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
		return;
	}

	// the level: the highest mod the character has (6 shows the star glyph)
	unsigned int level = 1;
	if (FeGameDatabaseHelpers::HasCharacterGotMod(racer->m_hash, 2))
	{
		level = 2;
	}
	if (FeGameDatabaseHelpers::HasCharacterGotMod(racer->m_hash, 4))
	{
		level = 3;
	}
	if (FeGameDatabaseHelpers::HasCharacterGotMod(racer->m_hash, 8))
	{
		level = 4;
	}
	if (FeGameDatabaseHelpers::HasCharacterGotMod(racer->m_hash, 0x10))
	{
		level = 5;
	}
	if (FeGameDatabaseHelpers::HasCharacterGotMod(racer->m_hash, 0x20))
	{
		level = 6;
	}
	sprintf_s(levelText->m_pBuffer, 50, "%d", level);
	if (level == 6)
	{
		sprintf_s(levelText->m_pBuffer, 50, "");
		levelText->m_pBuffer[0] = '\xEF';
		levelText->m_pBuffer[1] = '\x80';
		levelText->m_pBuffer[2] = '\x80';
		levelText->m_pBuffer[3] = 0;
	}
	ToolSceneManager()->ChangeTextObjectString(Hash(name), levelText);
	sprintf_s(name, sizeof(name), "%s\\P%d_LEVEL_TEXT", scene, player);
	ToolSceneManager()->ShowObject(Hash(name), true);

	// the selected mod's stats (the base mods for an unknown mod index)
	const RacerModsInfo* mods = GameDatabase::GetRacerModsInfo(static_cast<unsigned int>(racer->m_defaultMod));
	switch (mod)
	{
	case 1:
		mods = GameDatabase::GetRacerModsInfo(racer->m_challengeMod);
		break;
	case 2:
		mods = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[0]);
		break;
	case 3:
		mods = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[1]);
		break;
	case 4:
		mods = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[2]);
		break;
	case 5:
		mods = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[3]);
		break;
	case 6:
		mods = GameDatabase::GetRacerModsInfo(racer->m_superMod);
		break;
	}
	sprintf_s(name, sizeof(name), "%s\\P%d_SPEED_GROUP", scene, player);
	const int speed = static_cast<int>(mods->m_speed + racer->m_speed);
	if (fromCurrent)
	{
		sprintf_s(start, sizeof(start), "POS_%d_END", speed);
	}
	else
	{
		sprintf_s(start, sizeof(start), "POS_1_START");
	}
	sprintf_s(end, sizeof(end), "POS_%d_END", speed);
	if (speed == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
	}
	else
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash(end);
		const unsigned int startHash = jump ? Hash(end) : Hash(start);
		scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	sprintf_s(name, sizeof(name), "%s\\P%d_ACC_GROUP", scene, player);
	const int acceleration = static_cast<int>(mods->m_acceleration + racer->m_acceleration);
	if (fromCurrent)
	{
		sprintf_s(start, sizeof(start), "POS_%d_END", acceleration);
	}
	else
	{
		sprintf_s(start, sizeof(start), "POS_1_START");
	}
	sprintf_s(end, sizeof(end), "POS_%d_END", acceleration);
	if (acceleration == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
	}
	else
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash(end);
		const unsigned int startHash = jump ? Hash(end) : Hash(start);
		scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	sprintf_s(name, sizeof(name), "%s\\P%d_BOOST_GROUP", scene, player);
	const int boost = static_cast<int>(mods->m_boost + racer->m_boost);
	if (fromCurrent)
	{
		sprintf_s(start, sizeof(start), "POS_%d_END", boost);
	}
	else
	{
		sprintf_s(start, sizeof(start), "POS_1_START");
	}
	sprintf_s(end, sizeof(end), "POS_%d_END", boost);
	if (boost == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
	}
	else
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash(end);
		const unsigned int startHash = jump ? Hash(end) : Hash(start);
		scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	sprintf_s(name, sizeof(name), "%s\\P%d_HAND_GROUP", scene, player);
	const int handling = static_cast<int>(racer->m_handling + mods->m_handling);
	if (fromCurrent)
	{
		sprintf_s(start, sizeof(start), "POS_%d_END", handling);
	}
	else
	{
		sprintf_s(start, sizeof(start), "POS_1_START");
	}
	sprintf_s(end, sizeof(end), "POS_%d_END", handling);
	if (handling == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
	}
	else
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash(end);
		const unsigned int startHash = jump ? Hash(end) : Hash(start);
		scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	sprintf_s(name, sizeof(name), "%s\\P%d_STAR_GROUP", scene, player);
	const int allStar = static_cast<int>(mods->m_allStar + racer->m_allStar);
	if (fromCurrent)
	{
		sprintf_s(start, sizeof(start), "POS_%d_END", allStar);
	}
	else
	{
		sprintf_s(start, sizeof(start), "POS_1_START");
	}
	sprintf_s(end, sizeof(end), "POS_%d_END", allStar);
	if (allStar == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_1"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
	}
	else
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash(end);
		const unsigned int startHash = jump ? Hash(end) : Hash(start);
		scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
}

// The hash of the pad's racer, or 0 on a locked cell or the random slot.
int cCharacterSelectMulti::GetSelectedRacerHash(unsigned int pad)
{
	const unsigned int unlocked = static_cast<unsigned int>(FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(true).size());
	if (m_uiSelectedChar[pad] < unlocked)
	{
		return static_cast<int>(cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]]->m_hash);
	}
	return 0;
}

// A pad confirmed its mod: the player is ready (the panel shows the ready loop).
void cCharacterSelectMulti::ConfirmMod(unsigned int pad)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]];
	unsigned int* const mod = &cCharacterSelectMulti::m_uiSelectedMod[pad];
	if (!FeGameDatabaseHelpers::HasCharacterGotModIndex(racer->m_hash, *mod))
	{
		return;
	}
	char* scene;
	unsigned int screen;
	bool secondary;
	unsigned int loaderSlot;
	char name[100];
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	PlayModAudio(*mod, racer);
	m_confirmed[pad] = 1;
	if (GetNumSelectingPlayers() == 1)
	{
		sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
		char name2[100];
		sprintf_s(name2, sizeof(name2), "%s\\GRID_POS", scene);
		if (g_cCharacterSelectMulti_numCharacterCells >= 30)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
		}
		UpdateStats(pad, true, false, false);
		sprintf_s(name, sizeof(name), "%s\\P1_MOD_PIPS", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
	else
	{
		if (!secondary)
		{
			const int player = screen + 1;
			sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, player);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_START"), Hash("SELECT_END"), PLAYBACK_LINEAR, true);
			UpdateStats(pad, true, false, false);
			sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, player);
			char end[30];
			sprintf_s(end, sizeof(end), "POS_%d_END", *mod);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(end), Hash(end), PLAYBACK_LINEAR, true);
			sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, player);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_GROUP", scene, player);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("READY_LOOP_START"), Hash("READY_LOOP_START"),
				Hash("READY_LOOP_END"), PLAYBACK_LINEAR, -1, true);
		}
		else
		{
			UpdateStats(pad, true, false, false);
			sprintf_s(name, sizeof(name), "%s\\P1_ARROW_LEFT", scene);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P1_ARROW_LEFT_SELECT", scene);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P1_ARROW_RIGHT", scene);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P1_ARROW_RIGHT_SELECT", scene);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P1_MOD_PIPS", scene);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\P%d_TITLE_GROUP", scene, screen + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("READY_LOOP_START"), Hash("READY_LOOP_START"),
				Hash("READY_LOOP_END"), PLAYBACK_LINEAR, -1, true);
		}
	}
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
}

// the mod panel's touch areas: 1 / 2 previous / next mod, 3 confirm
void cCharacterSelectMulti::TouchMenu_AreaReleased(unsigned int area)
{
	if (m_updateStep != kStep_Input || m_touchBlocked != 0)
	{
		return;
	}
	const unsigned int group = area >> 8;
	unsigned int pad = cFrontEndManager::m_MasterPlayerDevice;
	if (m_useSecondaryPad != 0)
	{
		pad = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad;
	}
	if (group != 0 && m_choosingMod[pad] != 0 && m_confirmed[pad] == 0 &&
		m_padBusy[pad] == 0 && m_modConfirmed[pad] == 0)
	{
		if (group == 1 || group == 2)
		{
			SelectMod(pad, (group == 2 ? 8u : 0u) + 8);
		}
		else if (group == 3)
		{
			ConfirmMod(pad);
		}
	}
}

// Places the highlight frames of the pads: one frame per player, a split frame (2P / 3P / 4P
// variants, coloured per player) where several players picked the same cell, and the wide variants
// (_2_COL .. _5_COL) on the random slot. With animate the frames move to the picked cell.
void cCharacterSelectMulti::SortOutHighlighters(bool animate)
{
	// the players' colours: blue, pink, yellow, green, white
	const unsigned char red[5] = { 0x00, 0xFF, 0xFF, 0x00, 0xFF };
	const unsigned char green[5] = { 0xE3, 0x00, 0xE3, 0xFF, 0xFF };
	const unsigned char blue[5] = { 0xFF, 0xE3, 0x00, 0x00, 0xFF };
	char name[100];
	char object[100];
	char animation[100];
	char left[100];
	char positionAnimation[50];
	char third[100];
	char fourth[100];
	CurrentKeyFrameState* state;

	const unsigned int members = PartyManager::CountMemberNum();
	const unsigned int selecting = GetNumSelectingPlayers();

	// hide every highlight variant
	const unsigned int screens = GetNumScreens();
	for (unsigned int screen = 0; screen < screens; ++screen)
	{
		const char* const scene = screen == 0 ? m_sceneName : g_cCharacterSelectMulti_secondaryScene;
		for (unsigned int i = 1; i < 5; ++i)
		{
			sprintf_s(name, sizeof(name), "%s\\HILITE_P1_%d_POS", scene, i);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		for (unsigned int i = 1; i < 3; ++i)
		{
			sprintf_s(name, sizeof(name), "%s\\HILITE_P2_%d_POS", scene, i);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		for (unsigned int i = 3; i < 5; ++i)
		{
			sprintf_s(name, sizeof(name), "%s\\HILITE_P%d_POS", scene, i);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		for (int width = 2; width < 6; ++width)
		{
			sprintf_s(name, sizeof(name), "%s\\HILITE_P1_%d_COL", scene, width);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\HILITE_P2_%d_COL", scene, width);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\HILITE_P3_%d_COL", scene, width);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "%s\\HILITE_P4_%d_COL", scene, width);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
	}

	// per pad, the other pads on the same cell
	const unsigned int secondaryIndex = m_useSecondaryPad != 0 ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad;
	std::vector<unsigned int> sharers[5];
	for (unsigned int i = 0; i < members; ++i)
	{
		for (unsigned int j = 0; j < members; ++j)
		{
			if (j == i || j == secondaryIndex || i == secondaryIndex)
			{
				continue;
			}
			if (PartyManager::GetPadIndexByCount(i) == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				continue;
			}
			if (PartyManager::GetPadIndexByCount(j) == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				continue;
			}
			const unsigned int padJ = PartyManager::GetPadIndexByCount(j);
			const unsigned int padI = PartyManager::GetPadIndexByCount(i);
			if (m_uiSelectedChar[padI] == m_uiSelectedChar[padJ])
			{
				const unsigned int other = PartyManager::GetPadIndexByCount(j);
				sharers[PartyManager::GetPadIndexByCount(i)].push_back(other);
			}
		}
	}

	bool threePlaced = false;
	bool fourPlaced = false;
	bool secondPair = false;
	unsigned int firstPairMember = 0;
	int pairsPlaced = 0;
	for (unsigned int member = 0; member < members; ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
			cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
		{
			continue;
		}
		char* scene;
		unsigned int screen;
		bool secondary;
		unsigned int loaderSlot;
		GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
		char* const posName = m_posNames[pad];
		char* const hiliteName = m_hiliteNames[pad];
		const std::vector<unsigned int>& others = sharers[pad];
		const bool onRandom = g_cCharacterSelectMulti_numCharacterCells != kFullRoster &&
			g_cCharacterSelectMulti_numCharacterCells <= m_uiSelectedChar[pad];

		if (others.empty() || secondary)
		{
			// one player on the cell (the objects are numbered by player, from 1)
			const int playerNumber = screen + 1;
			sprintf_s(name, sizeof(name), "%s\\HILITE_P1_%d_POS", scene, playerNumber);
			sprintf_s(posName, 100, "%s", name);
			sprintf_s(hiliteName, 100, "%s\\HILITE_P1_%d", scene, playerNumber);
			ToolSceneManager()->ShowObject(Hash(name), false);
			ToolSceneManager()->ShowObject(Hash(hiliteName), true);
			if (onRandom && GetRandomSlotWidth() != 1)
			{
				sprintf_s(object, sizeof(object), "%s\\HILITE_P1_%d", scene, playerNumber);
				ToolSceneManager()->HideObject(Hash(object), true);
				switch (GetRandomSlotWidth())
				{
				case 2:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P1_2_COL", scene);
					if (selecting > 1 && !secondary)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P1_2_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P1_2_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_2_COL", scene);
					break;
				case 3:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P1_3_COL", scene);
					if (selecting > 1 && !secondary)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P1_3_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P1_3_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_3_COL", scene);
					break;
				case 4:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P1_4_COL", scene);
					if (selecting > 1 && !secondary)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P1_4_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P1_4_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_4_COL", scene);
					break;
				case 5:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P1_5_COL", scene);
					if (selecting > 1 && !secondary)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P1_5_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P1_5_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_5_COL", scene);
					break;
				}
				ToolSceneManager()->SetOverrideType(Hash(fourth), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(fourth));
				if (state != 0)
				{
					state->m_red = red[pad];
					state->m_green = green[pad];
					state->m_blue = blue[pad];
				}
				if (!animate)
				{
					continue;
				}
				sprintf_s(positionAnimation, sizeof(positionAnimation), "POS_%d", m_uiSelectedChar[pad]);
				if (!secondary && GetNumSelectingPlayers() > 1)
				{
					sprintf_s(positionAnimation, sizeof(positionAnimation), g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1"
						: g_cCharacterSelectMulti_numCharacterCells == 30 ? "POS_2"
						: "POS_3");
				}
				ToolSceneManager()->PlayObjectAnimByHash(Hash(posName), Hash(positionAnimation), Hash(positionAnimation), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(hiliteName), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				continue;
			}
			sprintf_s(object, sizeof(object), "%s\\HILITE_1P_%d", scene, playerNumber);
			ToolSceneManager()->SetOverrideType(Hash(object), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash(object));
			if (state != 0)
			{
				state->m_red = red[pad];
				state->m_green = green[pad];
				state->m_blue = blue[pad];
			}
			if (animate)
			{
				sprintf_s(positionAnimation, sizeof(positionAnimation), "POS_%d", m_uiSelectedChar[pad]);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(posName), Hash(positionAnimation), Hash(positionAnimation), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(hiliteName), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			}
			continue;
		}

		if (others.size() == 2)
		{
			if (threePlaced)
			{
				continue;
			}
			// three players on the cell
			const int width = onRandom ? GetRandomSlotWidth() : 1;
			if (width == 1)
			{
				sprintf_s(name, sizeof(name), "%s\\HILITE_P3_POS", scene);
				sprintf_s(posName, 100, "%s", name);
				sprintf_s(hiliteName, 100, "%s\\HILITE_P3", scene);
				ToolSceneManager()->ShowObject(Hash(name), true);
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_3P", scene);
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = red[pad];
					state->m_green = green[pad];
					state->m_blue = blue[pad];
				}
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_MID_3P", scene);
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = red[others[0]];
					state->m_green = green[others[0]];
					state->m_blue = blue[others[0]];
				}
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_3P", scene);
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = red[others[1]];
					state->m_green = green[others[1]];
					state->m_blue = blue[others[1]];
				}
			}
			else
			{
				switch (width)
				{
				case 2:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P3_2_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P3_2_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P3_2_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_3P_2_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_MID_3P_2_COL", scene);
					sprintf_s(third, sizeof(third), "%s\\HILITE_RIGHT_3P_2_COL", scene);
					break;
				case 3:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P3_3_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P3_3_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P3_3_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_3P_3_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_MID_3P_3_COL", scene);
					sprintf_s(third, sizeof(third), "%s\\HILITE_RIGHT_3P_3_COL", scene);
					break;
				case 4:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P3_4_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P3_4_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P3_4_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_3P_4_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_MID_3P_4_COL", scene);
					sprintf_s(third, sizeof(third), "%s\\HILITE_RIGHT_3P_4_COL", scene);
					break;
				case 5:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P3_5_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P3_5_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P3_5_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_3P_5_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_MID_3P_5_COL", scene);
					sprintf_s(third, sizeof(third), "%s\\HILITE_RIGHT_3P_5_COL", scene);
					break;
				}
				ToolSceneManager()->SetOverrideType(Hash(left), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(left));
				if (state != 0)
				{
					state->m_red = red[pad];
					state->m_green = green[pad];
					state->m_blue = blue[pad];
				}
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = red[others[0]];
					state->m_green = green[others[0]];
					state->m_blue = blue[others[0]];
				}
				ToolSceneManager()->SetOverrideType(Hash(third), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(third));
				if (state != 0)
				{
					state->m_red = red[others[1]];
					state->m_green = green[others[1]];
					state->m_blue = blue[others[1]];
				}
			}
			threePlaced = true;
			if (!animate)
			{
				continue;
			}
			sprintf_s(animation, 50, "POS_%d", cCharacterSelectMulti::m_uiSelectedChar[pad]);
			if (cCharacterSelectMulti::GetRandomSlotWidth() != 1 && IsOnRandomSlot(pad))
			{
				sprintf_s(animation, 50, g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1"
					: g_cCharacterSelectMulti_numCharacterCells == 30 ? "POS_2"
					: "POS_3");
			}
			ToolSceneManager()->PlayObjectAnimByHash(Hash(posName), Hash(animation), Hash(animation), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(hiliteName), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			continue;
		}

		if (others.size() == 3)
		{
			if (fourPlaced)
			{
				continue;
			}
			// four players on the cell: the quarters in the players' fixed colours
			const char* last;
			const int width = onRandom ? GetRandomSlotWidth() : 1;
			if (width == 1)
			{
				sprintf_s(name, sizeof(name), "%s\\HILITE_P4_POS", scene);
				sprintf_s(posName, 100, "%s", name);
				sprintf_s(hiliteName, 100, "%s\\HILITE_P4", scene);
				ToolSceneManager()->ShowObject(Hash(name), true);
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_TOP_4P", scene);
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = 0x00;
					state->m_green = 0xE3;
					state->m_blue = 0xFF;
				}
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_TOP_4P", scene);
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = 0xFF;
					state->m_green = 0x00;
					state->m_blue = 0xE3;
				}
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_BOTTOM_4P", scene);
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = 0xFF;
					state->m_green = 0xE3;
					state->m_blue = 0x00;
				}
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_BOTTOM_4P", scene);
				last = animation;
			}
			else
			{
				switch (width)
				{
				case 2:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P4_2_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P4_2_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P4_2_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(third, sizeof(third), "%s\\HILITE_LEFT_TOP_4P_2_COL", scene);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_BOTTOM_4P_2_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_TOP_4P_2_COL", scene);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_RIGHT_BOTTOM_4P_2_COL", scene);
					break;
				case 3:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P4_3_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P4_3_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P4_3_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(third, sizeof(third), "%s\\HILITE_LEFT_TOP_4P_3_COL", scene);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_BOTTOM_4P_3_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_TOP_4P_3_COL", scene);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_RIGHT_BOTTOM_4P_3_COL", scene);
					break;
				case 4:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P4_4_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P4_4_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P4_4_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(third, sizeof(third), "%s\\HILITE_LEFT_TOP_4P_4_COL", scene);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_BOTTOM_4P_4_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_TOP_4P_4_COL", scene);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_RIGHT_BOTTOM_4P_4_COL", scene);
					break;
				case 5:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P4_5_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P4_5_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P4_5_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(third, sizeof(third), "%s\\HILITE_LEFT_TOP_4P_5_COL", scene);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_BOTTOM_4P_5_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_TOP_4P_5_COL", scene);
					sprintf_s(fourth, sizeof(fourth), "%s\\HILITE_RIGHT_BOTTOM_4P_5_COL", scene);
					break;
				}
				ToolSceneManager()->SetOverrideType(Hash(third), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(third));
				if (state != 0)
				{
					state->m_red = 0x00;
					state->m_green = 0xE3;
					state->m_blue = 0xFF;
				}
				ToolSceneManager()->SetOverrideType(Hash(left), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(left));
				if (state != 0)
				{
					state->m_red = 0xFF;
					state->m_green = 0x00;
					state->m_blue = 0xE3;
				}
				ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(animation));
				if (state != 0)
				{
					state->m_red = 0xFF;
					state->m_green = 0xE3;
					state->m_blue = 0x00;
				}
				last = fourth;
			}
			ToolSceneManager()->SetOverrideType(Hash(last), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash(last));
			if (state != 0)
			{
				state->m_red = 0x00;
				state->m_green = 0xFF;
				state->m_blue = 0x00;
			}
			fourPlaced = true;
			if (!animate)
			{
				continue;
			}
			sprintf_s(positionAnimation, sizeof(positionAnimation), "POS_%d", m_uiSelectedChar[pad]);
			if (GetRandomSlotWidth() != 1 && onRandom)
			{
				sprintf_s(positionAnimation, sizeof(positionAnimation), g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1"
					: g_cCharacterSelectMulti_numCharacterCells == 30 ? "POS_2"
					: "POS_3");
			}
			ToolSceneManager()->PlayObjectAnimByHash(Hash(posName), Hash(positionAnimation), Hash(positionAnimation), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(hiliteName), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			continue;
		}

		if (others.size() != 1)
		{
			continue;
		}

		// two players on the cell
		if (secondPair)
		{
			if (others[0] == firstPairMember)
			{
				continue;
			}
			const char* rightName;
			const int width = onRandom ? GetRandomSlotWidth() : 1;
			if (width == 1)
			{
				sprintf_s(name, sizeof(name), "%s\\HILITE_P2_2_POS", scene);
				sprintf_s(posName, 100, "%s", name);
				sprintf_s(hiliteName, 100, "%s\\HILITE_P2_2", scene);
				ToolSceneManager()->ShowObject(Hash(name), true);
				sprintf_s(object, sizeof(object), "%s\\HILITE_LEFT_2P_2", scene);
				ToolSceneManager()->SetOverrideType(Hash(object), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(object));
				if (state != 0)
				{
					state->m_red = red[pad];
					state->m_green = green[pad];
					state->m_blue = blue[pad];
				}
				sprintf_s(object, sizeof(object), "%s\\HILITE_RIGHT_2P_2", scene);
				rightName = object;
			}
			else
			{
				switch (width)
				{
				case 2:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P2_2_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P2_2_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P2_2_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_2P_2_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_2P_2_COL", scene);
					break;
				case 3:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P2_3_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P2_3_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P2_3_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_2P_3_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_2P_3_COL", scene);
					break;
				case 4:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P2_4_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P2_4_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P2_4_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_2P_4_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_2P_4_COL", scene);
					break;
				case 5:
					sprintf_s(object, sizeof(object), "%s\\HILITE_P2_5_COL", scene);
					if (selecting > 1)
					{
						sprintf_s(posName, 100, "%s\\HILITE_P2_5_COL_POS", scene);
					}
					sprintf_s(hiliteName, 100, "%s\\HILITE_P2_5_COL", scene);
					ToolSceneManager()->ShowObject(Hash(object), true);
					sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_2P_5_COL", scene);
					sprintf_s(animation, sizeof(animation), "%s\\HILITE_RIGHT_2P_5_COL", scene);
					break;
				}
				ToolSceneManager()->SetOverrideType(Hash(left), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash(left));
				if (state != 0)
				{
					state->m_red = red[pad];
					state->m_green = green[pad];
					state->m_blue = blue[pad];
				}
				rightName = animation;
			}
			ToolSceneManager()->SetOverrideType(Hash(rightName), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash(rightName));
			if (state != 0)
			{
				state->m_red = red[others[0]];
				state->m_green = green[others[0]];
				state->m_blue = blue[others[0]];
			}
			if (!animate)
			{
				continue;
			}
			sprintf_s(animation, 50, "POS_%d", cCharacterSelectMulti::m_uiSelectedChar[pad]);
			if (cCharacterSelectMulti::GetRandomSlotWidth() != 1 && IsOnRandomSlot(pad))
			{
				sprintf_s(animation, 50, g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1"
					: g_cCharacterSelectMulti_numCharacterCells == 30 ? "POS_2"
					: "POS_3");
			}
			ToolSceneManager()->PlayObjectAnimByHash(Hash(posName), Hash(animation), Hash(animation), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(hiliteName), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			continue;
		}

		const int width = onRandom ? GetRandomSlotWidth() : 1;
		if (width == 1)
		{
			sprintf_s(name, sizeof(name), "%s\\HILITE_P2_1_POS", scene);
			sprintf_s(posName, 100, "%s", name);
			sprintf_s(hiliteName, 100, "%s\\HILITE_P2_1", scene);
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(left, sizeof(left), "%s\\HILITE_LEFT_2P_1", scene);
			ToolSceneManager()->SetOverrideType(Hash(left), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash(left));
			if (state != 0)
			{
				state->m_red = red[pad];
				state->m_green = green[pad];
				state->m_blue = blue[pad];
			}
			sprintf_s(left, sizeof(left), "%s\\HILITE_RIGHT_2P_1", scene);
		}
		else
		{
			switch (width)
			{
			case 2:
				sprintf_s(object, sizeof(object), "%s\\HILITE_P2_2_COL", scene);
				if (selecting > 1)
				{
					sprintf_s(posName, 100, "%s\\HILITE_P2_2_COL_POS", scene);
				}
				sprintf_s(hiliteName, 100, "%s\\HILITE_P2_2_COL", scene);
				ToolSceneManager()->ShowObject(Hash(object), true);
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_2P_2_COL", scene);
				sprintf_s(left, sizeof(left), "%s\\HILITE_RIGHT_2P_2_COL", scene);
				break;
			case 3:
				sprintf_s(object, sizeof(object), "%s\\HILITE_P2_3_COL", scene);
				if (selecting > 1)
				{
					sprintf_s(posName, 100, "%s\\HILITE_P2_3_COL_POS", scene);
				}
				sprintf_s(hiliteName, 100, "%s\\HILITE_P2_3_COL", scene);
				ToolSceneManager()->ShowObject(Hash(object), true);
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_2P_3_COL", scene);
				sprintf_s(left, sizeof(left), "%s\\HILITE_RIGHT_2P_3_COL", scene);
				break;
			case 4:
				sprintf_s(object, sizeof(object), "%s\\HILITE_P2_4_COL", scene);
				if (selecting > 1)
				{
					sprintf_s(posName, 100, "%s\\HILITE_P2_4_COL_POS", scene);
				}
				sprintf_s(hiliteName, 100, "%s\\HILITE_P2_4_COL", scene);
				ToolSceneManager()->ShowObject(Hash(object), true);
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_2P_4_COL", scene);
				sprintf_s(left, sizeof(left), "%s\\HILITE_RIGHT_2P_4_COL", scene);
				break;
			case 5:
				sprintf_s(object, sizeof(object), "%s\\HILITE_P2_5_COL", scene);
				if (selecting > 1)
				{
					sprintf_s(posName, 100, "%s\\HILITE_P2_5_COL_POS", scene);
				}
				sprintf_s(hiliteName, 100, "%s\\HILITE_P2_5_COL", scene);
				ToolSceneManager()->ShowObject(Hash(object), true);
				sprintf_s(animation, sizeof(animation), "%s\\HILITE_LEFT_2P_5_COL", scene);
				sprintf_s(left, sizeof(left), "%s\\HILITE_RIGHT_2P_5_COL", scene);
				break;
			}
			ToolSceneManager()->SetOverrideType(Hash(animation), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash(animation));
			if (state != 0)
			{
				state->m_red = red[pad];
				state->m_green = green[pad];
				state->m_blue = blue[pad];
			}
		}
		ToolSceneManager()->SetOverrideType(Hash(left), OverrideType_Colour);
		state = ToolSceneManager()->GetObjectState(Hash(left));
		if (state != 0)
		{
			state->m_red = red[others[0]];
			state->m_green = green[others[0]];
			state->m_blue = blue[others[0]];
		}
		if (animate)
		{
			sprintf_s(animation, 50, "POS_%d", m_uiSelectedChar[pad]);
			if (GetRandomSlotWidth() != 1 && onRandom)
			{
				sprintf_s(animation, 50, g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1"
					: g_cCharacterSelectMulti_numCharacterCells == 30 ? "POS_2"
					: "POS_3");
			}
			ToolSceneManager()->PlayObjectAnimByHash(Hash(posName), Hash(animation), Hash(animation), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(hiliteName), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
		}
		if (++pairsPlaced == 2)
		{
			secondPair = true;
		}
		firstPairMember = member;
	}
}

// Moves the pad's cursor on the 5 x 7 grid (wrapping; the random slot counts as one cell), then moves its
// highlight and replays the cells' cursor animations; with updateStats the stats panel follows.
void cCharacterSelectMulti::SetHighlighters(unsigned int pad, unsigned int direction, bool updateStats, bool showJoin)
{
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	const unsigned int start = m_uiSelectedChar[pad];
	unsigned int row = start / 5;
	unsigned int column = start % 5;
	for (;;)
	{
		if (direction == 0)
		{
			break;
		}
		switch (direction)
		{
		case cFrontEndManager::Button_Up:
			row = row == 0 ? 6 : row - 1;
			break;
		case cFrontEndManager::Button_Down:
			row = row == 6 ? 0 : row + 1;
			break;
		case cFrontEndManager::Button_Left:
			column = column == 0 ? 4 : column - 1;
			break;
		case cFrontEndManager::Button_Right:
			column = column == 4 ? 0 : column + 1;
			break;
		}
		const unsigned int cell = column + row * 5;
		// leaving a newly unlocked character clears its "new" badge
		if (!IsOnRandomSlot(pad) && m_uiSelectedChar[pad] < cCharacterSelectMulti::m_unlockedchars.size() &&
			cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]]->m_new)
		{
			cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]]->m_new = false;
			const unsigned int screens = GetNumScreens();
			for (unsigned int screen = 0; screen < screens; ++screen)
			{
				char name[100];
				sprintf_s(name, sizeof(name), "%s\\MAXED_ICON_%d", screen == 0 ? m_sceneName : g_cCharacterSelectMulti_secondaryScene,
					m_uiSelectedChar[pad]);
				ToolSceneManager()->HideObject(Hash(name), true);
			}
		}
		const unsigned int cells = g_cCharacterSelectMulti_numCharacterCells;
		m_uiSelectedChar[pad] = cell;
		if (cell < cells)
		{
			break;
		}
		// into the random slot: it is entered at its first cell (from outside it)
		if (cell < GetRandomSlotWidth() + cells && start != cells)
		{
			m_uiSelectedChar[pad] = cells;
			break;
		}
		if (cell <= cells)
		{
			break;
		}
	}

	SortOutHighlighters(true);
	char* scene;
	unsigned int screen;
	bool secondary = false;
	unsigned int loaderSlot;
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	char animation[50];
	sprintf_s(animation, sizeof(animation), "POS_%d", m_uiSelectedChar[pad]);
	if (!secondary && GetNumSelectingPlayers() > 1 && GetRandomSlotWidth() != 1 && IsOnRandomSlot(pad))
	{
		sprintf_s(animation, sizeof(animation), g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1"
			: g_cCharacterSelectMulti_numCharacterCells == 30 ? "POS_2"
			: "POS_3");
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash(m_posNames[pad]), Hash(animation), Hash(animation), PLAYBACK_LINEAR, true);
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(m_hiliteNames[pad]), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(m_hiliteNames[pad]), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(m_hiliteNames[pad]), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(m_hiliteNames[pad]), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(m_hiliteNames[pad]), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}

	// the cells' own cursor animations (the random slot's frame by its width)
	for (unsigned int cell = 0; cell < g_cCharacterSelectMulti_numCharacterCells + 1; ++cell)
	{
		bool occupied = false;
		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			if (m_uiSelectedChar[member] == cell)
			{
				occupied = true;
				break;
			}
		}
		char object[100];
		char flare[50];
		sprintf_s(object, 50, "%s\\CHAR_%d", scene, cell);
		sprintf_s(flare, sizeof(flare), "%s\\FLARE_%d", scene, cell);
		if (g_cCharacterSelectMulti_numCharacterCells <= cell)
		{
			const char* frame = 0;
			if (g_cCharacterSelectMulti_numCharacterCells < 30)
			{
				switch (GetRandomSlotWidth())
				{
				case 2:
					frame = "%s\\CHAR_TOP_2_COL";
					break;
				case 3:
					frame = "%s\\CHAR_TOP_3_COL";
					break;
				}
			}
			else
			{
				switch (GetRandomSlotWidth())
				{
				case 2:
					frame = "%s\\CHAR_BOTTOM_2_COL";
					break;
				case 3:
					frame = "%s\\CHAR_BOTTOM_3_COL";
					break;
				case 4:
					frame = "%s\\CHAR_BOTTOM_4_COL";
					break;
				case 5:
					frame = "%s\\CHAR_BOTTOM_5_COL";
					break;
				}
			}
			if (frame != 0)
			{
				sprintf_s(object, 50, frame, scene);
			}
		}
		const bool selected = cell == m_uiSelectedChar[pad];
		if (direction == 0 && selected)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			continue;
		}
		if (!selected)
		{
			if (!occupied)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("NO_HILITE"), Hash("NO_HILITE"), PLAYBACK_LINEAR, true);
			}
			continue;
		}
		if (cell < cCharacterSelectMulti::m_unlockedchars.size())
		{
			ToolSceneManager()->ShowObject(Hash(flare), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(flare), true);
		}
		switch (direction)
		{
		case cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}

	SortOutHighlighters(false);
	if (updateStats)
	{
		if (PartyManager::CountMemberNum() == 1)
		{
			UpdateStats(PartyManager::GetMasterMember(), false, true, false);
		}
		else if (showJoin)
		{
			UpdateStats(pad, false, true, !PartyManager::IsMemberEnabled(pad));
		}
		else
		{
			UpdateStats(pad, false, true, false);
		}
	}
}

// One selecting player: the full-screen layout (scene CHARACTER_SELECT) with its touch areas.
void cCharacterSelectMulti::SwitchToSinglePlayer()
{
	cPartyMenu::m_Disabled = true;
	for (unsigned int pad = 0; pad < kSlots; ++pad)
	{
		m_choosingMod[pad] = 0;
		m_modConfirmed[pad] = 0;
		m_confirmed[pad] = 0;
		m_pLoaders[pad]->TriggerUnLoad();
	}
	m_unknown4BC = 0;
	char* const scene = m_sceneName;
	ToolSceneManager()->KillScene(Hash(scene));
	if (m_useSecondaryPad != 0)
	{
		ToolSceneManager()->KillScene(Hash(g_cCharacterSelectMulti_secondaryScene));
		ToolSceneManager()->KillScene(Hash("GRADS_WIIU"));
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
	const unsigned int sub = Hash("SUB_CHARACTER_SELECT");
	const unsigned int title = Hash("SELECT_A_CHARACTER");
	header->SetDetails(Hash("MENUSCENE"), title, sub, 1, 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
	m_useSecondaryPad = 0;
	sprintf_s(scene, sizeof(m_sceneName), "CHARACTER_SELECT");
	ToolSceneManager()->CreateScene(Hash(scene), true, 0);

	char name[100];
	sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	char name2[100];
	sprintf_s(name2, sizeof(name2), "%s\\GRID_POS", scene);
	if (g_cCharacterSelectMulti_numCharacterCells >= 30)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
	}
	sprintf_s(name, sizeof(name), "%s\\INFO_SWEEP", scene);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
	SetUpGrid();
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		SetHighlighters(pad, 0, true, false);
	}
	if (m_choosingMod[(PartyManager::GetMasterMember())] != 0)
	{
		sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_END"), Hash("MOD_ON_END"), PLAYBACK_LINEAR, true);
		char name3[100];
		sprintf_s(name3, sizeof(name3), "%s\\GRID_POS", scene);
		if (g_cCharacterSelectMulti_numCharacterCells >= 30)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name3), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name3), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\CHAR_STATE_%d"), 0, 0,
		::cTouchMenuArea::AreaType_Touch, 0x23, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\P%d_ARROW_LEFT"), 0x100, 1,
		::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\P%d_ARROW_RIGHT"), 0x200, 1,
		::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\P%d_MOD_ICON"), 0x300, 1,
		::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"),
		::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	CharactersLayoutChange();
}

// Several selecting players: the split layout (scene CHAR_SELECT_MULTIPLAYER), one panel per pad.
void cCharacterSelectMulti::SwitchToMultiPlayer()
{
	cPartyMenu::m_Disabled = true;
	SecondaryScreenManager* const secondaryScreen = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON;
	if (static_cast<int>(secondaryScreen->m_actAsPrimary) != 0)
	{
		secondaryScreen->SetActAsPrimaryDisplay(0);
	}
	m_pLoaders[0]->TriggerUnLoad();
	char* const scene = m_sceneName;
	ToolSceneManager()->KillScene(Hash(scene));
	if (m_useSecondaryPad != 0)
	{
		ToolSceneManager()->KillScene(Hash(g_cCharacterSelectMulti_secondaryScene));
		ToolSceneManager()->KillScene(Hash("GRADS_WIIU"));
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
	}
	sprintf_s(scene, sizeof(m_sceneName), "CHAR_SELECT_MULTIPLAYER");
	ToolSceneManager()->CreateScene(Hash(scene), true, 0);
	char name[100];
	if (GetNumSelectingPlayers() > 1)
	{
		sprintf_s(name, sizeof(name), "%s\\WIIU_GAME_PAD_MOVE", scene);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
	m_unknown4BC = 0;
	sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	char name2[100];
	sprintf_s(name2, sizeof(name2), "%s\\GRID_POS", scene);
	if (g_cCharacterSelectMulti_numCharacterCells >= 30)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	m_useSecondaryPad = GetNumScreens() == 2;
	cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
	const unsigned int sub = Hash("SUB_CHARACTER_SELECT");
	const unsigned int title = Hash("SELECT_A_CHARACTER");
	header->SetDetails(Hash("MENUSCENE"), title, sub, 1, 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
	SetUpGrid();
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		SetHighlighters(pad, 0, true, true);
		char* padScene;
		unsigned int screen;
		bool secondary;
		unsigned int loaderSlot;
		GetPlayerScreenInfo(pad, &padScene, screen, secondary, loaderSlot);
		if (!secondary)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_INFO_SWEEP", padScene, screen + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
		}
		if (m_choosingMod[pad] == 0)
		{
			continue;
		}
		if (!secondary)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", padScene, screen + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_END"), Hash("MOD_ON_END"), PLAYBACK_LINEAR, true);
		}
		else
		{
			sprintf_s(name, sizeof(name), "%s\\MAINGROUP", padScene);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_END"), Hash("MOD_ON_END"), PLAYBACK_LINEAR, true);
			char name3[100];
			sprintf_s(name3, sizeof(name3), "%s\\GRID_POS", padScene);
			if (g_cCharacterSelectMulti_numCharacterCells >= 30)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name3), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name3), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
			}
		}
		UpdateStats(pad, false, false, false);
	}
	CharactersLayoutChange();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\CHAR_STATE_%d"), 0, 0,
		::cTouchMenuArea::AreaType_Touch, 0x23, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	if (cFrontEndManager::m_MasterPlayerDevice == 1)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_ARROW_LEFT_NORMAL_"), 0x100, 2, ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_ARROW_LEFT_NORMAL"), 0x100, (cFrontEndManager::m_MasterPlayerDevice + 1), ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_ARROW_RIGHT_NORMAL"), 0x200, (cFrontEndManager::m_MasterPlayerDevice + 1), ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_MOD_ICON"), 0x300,
		(cFrontEndManager::m_MasterPlayerDevice + 1), ::cTouchMenuArea::AreaType_Touch, 1,
		TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
}

// The constructor. Per pad (five slots) a character loader, two name texts
// and the flags; the grid's characters into the class statics; online and in
// party play the players without a character get a random one (different cells of the first 14
// with the full roster of 35, otherwise the "random" cell).
cCharacterSelectMulti::cCharacterSelectMulti()
{
	unsigned int* const selected = cCharacterSelectMulti::m_uiSelectedChar;
	for (unsigned int slot = 0; slot < kSlots; ++slot)
	{
		if (g_s_bNeverInitialised)
		{
			selected[slot] = 0;
		}
		m_pLoaders[slot] = new (16) cCharacterLoader();
		m_confirmed[slot] = 0;
		m_modConfirmed[slot] = 0;
		m_choosingMod[slot] = 0;
		m_padBusy[slot] = 0;
		m_pTitleTexts[slot] = new CSizedStringGen(50);
		m_pLevelTexts[slot] = new CSizedStringGen(50);
	}
	g_s_bNeverInitialised = false;
	m_backingOut = 0;
	m_noModShown = 0;
	m_touchBlocked = 0;
	g_cCharacterSelectMulti_lastRacer = GameDatabase::m_uNumRacers - 1;
	cCharacterSelectMulti::m_unlockedchars = FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(true);
	const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
	g_cCharacterSelectMulti_gridCells = FeGameDatabaseHelpers::GetAllCharacters(true, false);
	g_cCharacterSelectMulti_numCharacterCells = g_cCharacterSelectMulti_gridCells.size();
	if (mode != eFrontEndMode_Online && mode != eFrontEndMode_PartyPlay)
	{
		return;
	}
	if (g_cCharacterSelectMulti_numCharacterCells == kFullRoster)
	{
		const unsigned int members = PartyManager::CountMemberNum();
		unsigned int taken[16];
		unsigned int numTaken = 0;
		for (unsigned int i = 0; i < members; ++i)
		{
			const int character = PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(i));
			if (character != -1)
			{
				taken[numTaken++] = static_cast<unsigned int>(character);
			}
		}
		for (unsigned int i = 0; i < members; ++i)
		{
			if (PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(i)) != -1)
			{
				continue;
			}
			const unsigned int first = RandGame.genrand_u32();
			if (members == 1)
			{
				selected[0] = first % kRandomCells;
				continue;
			}
			// a cell nobody has yet
			int cell = first % kRandomCells;
			if (numTaken > 0 && cell < 16)
			{
				do
				{
					bool clash = false;
					for (unsigned int k = 0; k < numTaken; ++k)
					{
						if (cell == taken[k])
						{
							clash = true;
							break;
						}
					}
					if (!clash)
					{
						break;
					}
					cell = RandGame.genrand_u32() % kRandomCells;
				} while (cell < 16);
			}
			taken[numTaken++] = cell;
			selected[PartyManager::GetPadIndexByCount(i)] = cell;
		}
		return;
	}
	const unsigned int members = PartyManager::CountMemberNum();
	for (unsigned int i = 0; i < members; ++i)
	{
		if (PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(i)) != -1)
		{
			continue;
		}
		if (members == 1)
		{
			selected[0] = g_cCharacterSelectMulti_numCharacterCells;
		}
		else
		{
			selected[PartyManager::GetPadIndexByCount(i)] = g_cCharacterSelectMulti_numCharacterCells;
		}
	}
}

// The destructor tells the front end which pads chose the random cell unless backing out.
cCharacterSelectMulti::~cCharacterSelectMulti()
{
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		unsigned char random = 0;
		if (m_backingOut == 0 && PartyManager::IsMemberEnabled(pad))
		{
			random = (g_cCharacterSelectMulti_numCharacterCells == kFullRoster ||
				cCharacterSelectMulti::m_uiSelectedChar[pad] < g_cCharacterSelectMulti_numCharacterCells)
				? 0
				: 1;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_randomCharacter[pad] = random;
	}
	for (unsigned int slot = 0; slot < kSlots; ++slot)
	{
		delete m_pLoaders[slot];
		delete m_pTitleTexts[slot];
		delete m_pLevelTexts[slot];
	}
}

// The scene's enter and leave steps

void cCharacterSelectMulti::PreUpdate()
{
	char* const scene = m_sceneName;
	char name[100];
	if (m_preUpdateStep == kPreStep_Open)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_sceneActive = 1;
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetStaticCamera();
		m_useSecondaryPad = GetNumScreens() == 2;
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		const unsigned int sub = Hash("SUB_CHARACTER_SELECT");
		const unsigned int title = Hash("SELECT_A_CHARACTER");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), title, sub, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		if (GetNumSelectingPlayers() == 1)
		{
			sprintf_s(scene, sizeof(m_sceneName), "CHARACTER_SELECT");
			m_shownPlayers = 1;
			FillOutOldPlayerArray();
		}
		else
		{
			sprintf_s(scene, sizeof(m_sceneName), "CHAR_SELECT_MULTIPLAYER");
			m_shownPlayers = GetNumSelectingPlayers();
			FillOutOldPlayerArray();
			SecondaryScreenManager* const secondaryScreen = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON;
			if (static_cast<int>(secondaryScreen->m_actAsPrimary) != 0)
			{
				secondaryScreen->SetActAsPrimaryDisplay(0);
			}
		}
		ToolSceneManager()->CreateScene(Hash(scene), true, 0);
		sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		if (GetNumSelectingPlayers() > 1)
		{
			sprintf_s(name, sizeof(name), "%s\\WIIU_GAME_PAD_MOVE", scene);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		m_unknown4BC = 0;
		if (GetNumSelectingPlayers() == 1)
		{
			char name2[100];
			sprintf_s(name2, sizeof(name2), "%s\\GRID_POS", scene);
			if (g_cCharacterSelectMulti_numCharacterCells >= 30)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
			}
		}
		GetNumScreens();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		SetUpGrid();
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			SetHighlighters(pad, 0, true, true);
		}
		const int selecting = GetNumSelectingPlayers();
		GetNumScreens();
		if (selecting == 1)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\CHAR_STATE_%d"), 0, 0,
				::cTouchMenuArea::AreaType_Touch, 0x23, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\P%d_ARROW_LEFT"),
				0x100, 1, ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\P%d_ARROW_RIGHT"),
				0x200, 1, ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHARACTER_SELECT\\P%d_MOD_ICON"), 0x300,
				1, ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"),
				::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
		else
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\CHAR_STATE_%d"),
				0, 0, ::cTouchMenuArea::AreaType_Touch, 0x23, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			if (cFrontEndManager::m_MasterPlayerDevice == 1)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_ARROW_LEFT_NORMAL_"), 0x100, 2, ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			}
			else
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_ARROW_LEFT_NORMAL"), 0x100, (cFrontEndManager::m_MasterPlayerDevice + 1), ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_ARROW_RIGHT_NORMAL"), 0x200, (cFrontEndManager::m_MasterPlayerDevice + 1), ::cTouchMenuArea::AreaType_Touch, 1, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAR_SELECT_MULTIPLAYER\\P%d_MOD_ICON"),
				0x300, (cFrontEndManager::m_MasterPlayerDevice + 1), ::cTouchMenuArea::AreaType_Touch, 1,
				TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
		// the scene listens to the mouse and touch helpers, which drive the pointer
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
		const bool licence = !((mode == eFrontEndMode_Online || mode == eFrontEndMode_PartyPlay) && cLobby::m_bFromLobby && !cPartyPlayChooseNetType::m_bIsLocal);
		const unsigned int licenceText = Hash("LICENCE");
		const unsigned int backText = Hash("BACK");
		const unsigned int selectText = Hash("SELECT");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, licence, 3, false, "{A}", selectText, "{B}", backText, "{Y}", licenceText, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (m_preUpdateStep != kPreStep_Opening)
	{
		return;
	}
	sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
	if (ToolSceneManager()->IsObjectAnimFinished(Hash(name)) == 0 || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() ||
		!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		return;
	}
	Announcer::PlayAnnouncerShout(HASH_Select_Character, 0, 0, 2000);
	if (GetNumSelectingPlayers() == 1)
	{
		sprintf_s(name, sizeof(name), "%s\\INFO_SWEEP", scene);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
	}
	else
	{
		for (unsigned int player = 0; player < 4; ++player)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_INFO_SWEEP", scene, player + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
		}
		GetNumScreens();
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		if (pad == static_cast<unsigned int>(HasSwitchFinished()))
		{
			continue;
		}
		char* padScene;
		unsigned int screen;
		bool secondary;
		unsigned int loaderSlot;
		GetPlayerScreenInfo(pad, &padScene, screen, secondary, loaderSlot);
		const SePtr<SeWindowNode> node = m_characterNode;
		cCharacterLoader* const loader = m_pLoaders[loaderSlot];
		loader->m_secondary = secondary;
		loader->m_window = node;
		ShowCharacter(pad);
	}
	NextState();
}

// A pad pressed confirm on its cell: picks the character (asking the session for it online) and opens
// its mod choice, or with a single mod (or the random slot) readies the player at once.
void cCharacterSelectMulti::ConfirmCharacter(unsigned int pad)
{
	bool ownCharacter = false;
	if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ||
		(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && !cPartyPlayGameModeSelect::m_bModeIsMinigame)) &&
		!cPartyPlayChooseNetType::m_bIsLocal &&
		Network_IsJoinedGame())
	{
		const unsigned int cell = m_uiSelectedChar[pad];
		if (cell < cCharacterSelectMulti::m_unlockedchars.size())
		{
			const RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[cell];
			if (!Network_IsCharacterAvailable(racer->m_networkId))
			{
				if (racer->m_networkId != Network_GetLocalCharacterNetworkId(pad))
				{
					return;
				}
				ownCharacter = true;
			}
			else
			{
				Network_RequestLocalCharacter(pad, racer->m_networkId);
			}
		}
		else if (g_cCharacterSelectMulti_numCharacterCells != kFullRoster && g_cCharacterSelectMulti_numCharacterCells <= cell)
		{
			Network_ClearLocalCharacter(pad);
		}
	}

	char name[100];
	char end[30];
	char* scene;
	unsigned int screen;
	bool secondary;
	unsigned int loaderSlot;
	const unsigned int cell = m_uiSelectedChar[pad];
	if (cell >= cCharacterSelectMulti::m_unlockedchars.size())
	{
		// the random slot: no mod to choose
		if (g_cCharacterSelectMulti_numCharacterCells == kFullRoster || cell < g_cCharacterSelectMulti_numCharacterCells)
		{
			return;
		}
		Announcer::PlayAnnouncerShout(Hash("random_CharSelect"), 0, 0, 2000);
		GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
		m_choosingMod[pad] = 1;
		m_confirmed[pad] = 1;
		m_uiSelectedMod[pad] = 0;
		if (GetNumSelectingPlayers() == 1)
		{
			m_noModShown = 1;
		}
		else if (!secondary)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_GROUP", scene, screen + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("READY_LOOP_START"), Hash("READY_LOOP_START"),
				Hash("READY_LOOP_END"), PLAYBACK_LINEAR, -1, true);
		}
		else
		{
			sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_START"), Hash("MOD_ON_END"), PLAYBACK_LINEAR, true);
			sprintf_s(name, sizeof(name), "%s\\GRID_POS", scene);
			{
				const char* const position = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
				const unsigned int endHash = Hash(position);
				const unsigned int startHash = Hash(position);
				const unsigned int hash = Hash(name);
				GetSceneManager()->PlayObjectAnimByHash(hash, startHash, endHash, PLAYBACK_LINEAR, false);
			}
			sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, screen + 1);
			sprintf_s(end, sizeof(end), "POS_%d_END", m_uiSelectedMod[pad]);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(end), Hash(end), PLAYBACK_LINEAR, true);
			sprintf_s(name, sizeof(name), "%s\\P%d_TITLE_GROUP", scene, screen + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("READY_LOOP_START"), Hash("READY_LOOP_START"),
				Hash("READY_LOOP_END"), PLAYBACK_LINEAR, -1, true);
			SetHighlighters(pad, 0, false, false);
			UpdateStats(pad, true, false, false);
			TriggerFlash(pad);
			m_noModShown = 0;
		}
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
		return;
	}

	if (!IsCharacterAvailable(cell) && !ownCharacter)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Error, OutputRouting_Main);
		return;
	}
	if (pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
	{
		return;
	}
	GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
	const RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]];
	if (!FeGameDatabaseHelpers::HasCharacterGotModIndex(racer->m_hash, m_uiSelectedMod[pad]))
	{
		m_uiSelectedMod[pad] = 0;
	}
	sprintf_s(name, sizeof(name), "%s_CharSelect", racer->m_pName);
	Announcer::PlayAnnouncerShout(Hash(name), 0, 0, 2000);
	bool confirmMod = false;
	if (FeGameDatabaseHelpers::GetCharacterModsOwned(racer->m_hash) == 1)
	{
		// only the standard mod: the player is ready straight away
		m_choosingMod[pad] = 1;
		m_confirmed[pad] = 1;
		if (GetNumSelectingPlayers() == 1)
		{
			m_noModShown = 1;
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			return;
		}
		if (!secondary)
		{
			sprintf_s(name, sizeof(name), "%s\\P%d_CHAR_GROUP", scene, screen + 1);
			GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("READY_LOOP_START"), Hash("READY_LOOP_START"), Hash("READY_LOOP_END"), PLAYBACK_LINEAR, -1, true);
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			return;
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_TITLE_GROUP", scene, screen + 1);
		GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("READY_LOOP_START"), Hash("READY_LOOP_START"), Hash("READY_LOOP_END"), PLAYBACK_LINEAR, -1, true);
		m_confirmed[pad] = 0;
		confirmMod = true;
	}

	// open the mod choice
	m_choosingMod[pad] = 1;
	m_modConfirmed[pad] = 1;
	const int player = screen + 1;
	if (GetNumSelectingPlayers() == 1 || secondary)
	{
		sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_START"), Hash("MOD_ON_END"), PLAYBACK_LINEAR, true);
		char name2[100];
		sprintf_s(name2, sizeof(name2), "%s\\GRID_POS", scene);
		if (g_cCharacterSelectMulti_numCharacterCells >= 30)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_3"), Hash("POS_3"), PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("POS_1"), Hash("POS_1"), PLAYBACK_LINEAR, false);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, player);
		sprintf_s(end, sizeof(end), "POS_%d_END", m_uiSelectedMod[pad]);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(end), Hash(end), PLAYBACK_LINEAR, true);
		m_pLoaders[0]->TriggerZoomIn();
	}
	else
	{
		sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, player);
		{
			const unsigned int endHash = Hash("MOD_ON_END");
			const unsigned int startHash = Hash("MOD_ON_START");
			const unsigned int hash = Hash(name);
			GetSceneManager()->PlayObjectAnimByHash(hash, startHash, endHash, PLAYBACK_LINEAR, true);
		}
		sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, player);
		sprintf_s(end, sizeof(end), "POS_%d_END", m_uiSelectedMod[pad]);
		{
			const unsigned int endHash = Hash(end);
			const unsigned int startHash = Hash(end);
			const unsigned int hash = Hash(name);
			GetSceneManager()->PlayObjectAnimByHash(hash, startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	FixUpPips(pad);
	SetHighlighters(pad, 0, false, false);
	UpdateStats(pad, true, true, false);
	TriggerFlash(pad);

	// the mod's icon and title
	RacerInfo* const info = cCharacterSelectMulti::m_unlockedchars[m_uiSelectedChar[pad]];
	const std::vector<unsigned int> mods = FeGameDatabaseHelpers::GetModFlags();
	const unsigned int texture = FeGameDatabaseHelpers::GetModTextureHash(info, mods[m_uiSelectedMod[pad]]);
	const unsigned int title = FeGameDatabaseHelpers::GetModTitle(info, mods[m_uiSelectedMod[pad]]);
	sprintf_s(name, sizeof(name), "%s\\P%d_MOD_ICON", scene, player);
	ToolSceneManager()->SetNewTexture(Hash(name), texture);
	sprintf_s(name, sizeof(name), "%s\\P%d_TITLE", scene, player);
	ToolSceneManager()->ChangeTextObjectString(Hash(name), title);
	if (confirmMod)
	{
		ConfirmMod(pad);
	}
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
}

// the character grid: touching a cell moves the highlight there, touching it again confirms
void cCharacterSelectMulti::TouchMenu_AreaPressed(unsigned int area)
{
	if (m_touchBlocked != 0)
	{
		return;
	}
	const unsigned int touched = area & 0xFF;
	const unsigned int page = area >> 8;
	unsigned int pad = cFrontEndManager::m_MasterPlayerDevice;
	if (m_useSecondaryPad != 0)
	{
		pad = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad;
	}
	if (page != 0)
	{
		return;
	}

	// cells past the characters are "locked" up to the end of the grid, where "random" sits
	bool alreadySelected = false;
	unsigned int cell = touched;
	if (touched >= g_cCharacterSelectMulti_numCharacterCells)
	{
		if (touched >= g_cCharacterSelectMulti_numCharacterCells + GetRandomSlotWidth())
		{
			return;
		}
		cell = g_cCharacterSelectMulti_numCharacterCells;
	}
	if (m_confirmed[pad] != 0 || m_choosingMod[pad] != 0)
	{
		return;
	}

	for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
	{
		if (i != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
			cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
		{
			if (i == pad)
			{
				if (m_uiSelectedChar[i] == cell)
				{
					alreadySelected = true;
				}
			}
			else if (m_uiSelectedChar[i] == cell)
			{
				// another player is on that cell
				return;
			}
		}
	}
	if (alreadySelected)
	{
		ConfirmCharacter(PartyManager::GetPadIndexByCount(pad));
		return;
	}
	g_cCharacterSelectMulti_selectionChanged[pad] = 1;
	m_uiSelectedChar[pad] = cell;
	SetHighlighters(pad, 0, true, false);
}

void cCharacterSelectMulti::PostUpdate()
{
	const int step = m_postUpdateStep;
	if (step == kPostStep_Begin)
	{
		ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
		m_settleFrames = 0;
		m_postUpdateStep = kPostStep_Settle;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		return;
	}
	if (step == kPostStep_Settle)
	{
		// a short time for the last input to settle (the original's 5 updates)
		const float kSettleTime = 5.0f / 60.0f;
		if (static_cast<unsigned int>(++m_settleFrames) >= SeTickRate::TicksIn(kSettleTime))
		{
			m_postUpdateStep = kPostStep_Close;
		}
		return;
	}
	char* const scene = m_sceneName;
	char name[100];
	if (step == kPostStep_Close)
	{
		sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
		if (m_backingOut == 0)
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int end = Hash("OFF_END");
				const unsigned int start = Hash("OFF_START");
				scenes->PlayObjectAnimByHash(Hash(name), start, end, PLAYBACK_LINEAR, false);
			}
			if (m_noModShown != 0)
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF_NO_MOD_START"), Hash("OFF_NO_MOD_END"), PLAYBACK_LINEAR, false);
			}
			sprintf_s(name, sizeof(name), "%s\\GRID_POS", scene);
			const char* const position = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
			GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(position), Hash(position), PLAYBACK_LINEAR, false);
			if (GetNumScreens() == 2)
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash("CHARACTER_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, false);
				if (m_noModShown != 0)
				{
					GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("OFF_NO_MOD_START"), Hash("OFF_NO_MOD_END"), PLAYBACK_LINEAR, false);
				}
				const char* const secondPosition = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
				GetSceneManager()->PlayObjectAnimByHash(Hash("CHARACTER_SELECT\\GRID_POS"), Hash(secondPosition), Hash(secondPosition), PLAYBACK_LINEAR, false);
			}
		}
		else
		{
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int end = Hash("BACK_END");
				const unsigned int start = Hash("BACK_START");
				scenes->PlayObjectAnimByHash(Hash(name), start, end, PLAYBACK_LINEAR, false);
			}
			sprintf_s(name, sizeof(name), "%s\\GRID_POS", scene);
			const char* const position = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
			GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(position), Hash(position), PLAYBACK_LINEAR, false);
			if (GetNumScreens() == 2)
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash("CHARACTER_SELECT\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
				const char* const position4 = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
				GetSceneManager()->PlayObjectAnimByHash(Hash("CHARACTER_SELECT\\GRID_POS"), Hash(position4), Hash(position4), PLAYBACK_LINEAR, false);
			}
		}
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			SetHighlighters(pad, 0, true, false);
		}
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_backingOut != 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing)
	{
		GetNumScreens();
		char name[100];
		sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
		if (ToolSceneManager()->IsObjectAnimFinished(Hash(name)) != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

void cCharacterSelectMulti::Update()
{
	// the character node follows the main render node's camera node
	if (m_characterNode.Get() != 0)
	{
		const SePtr<SeWindowNode> main = SeWindowManager::GetDefaultWindow();
		const SePtr<SeInstanceCameraNode> camera(main.Get()->m_pCamera.Get());
		m_characterNode.Get()->m_pCamera = camera;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(cFrontEndManager::kNetMode_Lobby, true) != cFrontEndManager::kNetFlow_Continue)
	{
		NextState();
		return;
	}
	if (cPartyMenu::m_bDoingPartyMinigamePopup)
	{
		return;
	}
	if (cPartyMenu::m_bQuitPartyMenu)
	{
		NextState();
		return;
	}
	unsigned int previous[kSlots];
	char name[100];
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		char* scene;
		unsigned int screen;
		bool secondary;
		unsigned int loaderSlot;
		GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
		m_pLoaders[loaderSlot]->Update();
		previous[pad] = m_uiSelectedChar[pad];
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
	if (m_touchBlocked != 0)
	{
		// after a layout change: wait for the scene, then show the characters
		if (IsMainGroupAnimFinished())
		{
			cPartyMenu::m_Disabled = false;
			m_touchBlocked = 0;
			for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
			{
				const unsigned int pad = PartyManager::GetPadIndexByCount(member);
				if (pad != static_cast<unsigned int>(HasSwitchFinished()))
				{
					if (GetNumSelectingPlayers() > 1)
					{
						char* scene;
						unsigned int screen;
						bool secondary;
						unsigned int loaderSlot;
						GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
					}
					ShowCharacter(pad);
				}
			}
		}
		return;
	}

	for (unsigned int i = 0; i < 4; ++i)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(i);
		if (m_padBusy[pad] != 0 && DoesPlayerNeedToPick(pad))
		{
			char* sceneName;
			unsigned int screen2;
			bool secondary2;
			unsigned int loaderSlot2;
			GetPlayerScreenInfo(pad, &sceneName, screen2, secondary2, loaderSlot2);
			RacerInfo* const racer = cCharacterSelectMulti::m_unlockedchars[cCharacterSelectMulti::m_uiSelectedChar[pad]];
			const std::vector<unsigned int> mods = FeGameDatabaseHelpers::GetModFlags();
			const unsigned int texture = FeGameDatabaseHelpers::GetModTextureHash(racer, mods[cCharacterSelectMulti::m_uiSelectedMod[pad]]);
			const unsigned int title = FeGameDatabaseHelpers::GetModTitle(racer, mods[cCharacterSelectMulti::m_uiSelectedMod[pad]]);
			const int player2 = screen2 + 1;
			char name2[100];
			sprintf_s(name2, sizeof(name2), "%s\\P%d_MOD_ICON", sceneName, player2);
			ToolSceneManager()->SetNewTexture(Hash(name2), texture);
			sprintf_s(name2, sizeof(name2), "%s\\P%d_TITLE", sceneName, player2);
			ToolSceneManager()->ChangeTextObjectString(Hash(name2), title);
			sprintf_s(name2, sizeof(name2), "%s\\P%d_MOD_GROUP", sceneName, player2);
			if (m_switchedRight[pad] == 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("SWITCH_LEFT"), Hash("LEFT_SELECT_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash("SWITCH_RIGHT"), Hash("RIGHT_SELECT_END"), PLAYBACK_LINEAR, true);
			}
			sprintf_s(name2, sizeof(name2), "%s\\P%d_MOD_PIPS", sceneName, player2);
			char end[30];
			sprintf_s(end, sizeof(end), "POS_%d_END", cCharacterSelectMulti::m_uiSelectedMod[pad] + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name2), Hash(end), Hash(end), PLAYBACK_LINEAR, true);
			FixUpPips(pad);
			TriggerFlash(pad);
			m_padBusy[pad] = 0;
		}
	}

	unsigned int selecting = GetNumSelectingPlayers();
	const unsigned int numScreens = GetNumScreens();
	const unsigned int screens = m_useSecondaryPad != 0 ? 2 : 1;
	if (m_shownPlayers != selecting)
	{
		unsigned int enabled[5] = { 99, 99, 99, 99, 99 };
		unsigned int count = 0;
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			if (PartyManager::IsMemberEnabled(pad))
			{
				UpdateStats(pad, true, false, false);
				enabled[count++] = pad;
			}
		}
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			bool found = false;
			for (unsigned int i = 0; i < count; ++i)
			{
				if (enabled[i] == pad)
				{
					found = true;
					break;
				}
			}
			if (!found)
			{
				UpdateStats(pad, true, false, true);
			}
		}
		CharactersLayoutChange();
	}

	bool switched = false;
	if (screens == 2 && numScreens == 1)
	{
		if (selecting != 1)
		{
			SwitchToMultiPlayer();
		}
		else
		{
			SwitchToSinglePlayer();
		}
		switched = true;
	}
	else
	{
		const unsigned int shown = m_shownPlayers;
		if (shown == 1 && selecting >= 2)
		{
			SwitchToMultiPlayer();
			switched = true;
		}
		else if (shown > 1 && selecting == 1)
		{
			SwitchToSinglePlayer();
			m_shownPlayers = 1;
			FillOutOldPlayerArray();
			m_touchBlocked = 1;
			return;
		}
		else if (shown > 1 && shown < selecting)
		{
			// a player joined the split layout
			for (unsigned int member = 0; member < selecting; ++member)
			{
				const unsigned int pad = PartyManager::GetPadIndexByCount(member);
				SetHighlighters(pad, 0, false, false);
				UpdateStats(pad, true, false, false);
			}
			const unsigned int newPad = FindNewPlayerPadIndex();
			const int virtualPad = FindVirtualGamepadPad();
			if (static_cast<unsigned int>(virtualPad) == newPad)
			{
				if (virtualPad >= 0 && g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice] != 0)
				{
					static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice])->m_subPadActive[1] = 0;
				}
			}
			else if (virtualPad >= 0 && g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice] != 0)
			{
				static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice])->m_subPadActive[1] = 1;
			}
			if (newPad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				if (GetNumSelectingPlayers() > 1)
				{
					char* scene;
					unsigned int screen;
					bool secondary;
					unsigned int loaderSlot;
					GetPlayerScreenInfo(newPad, &scene, screen, secondary, loaderSlot);
					m_modConfirmed[newPad] = 0;
					m_confirmed[newPad] = 0;
					m_padBusy[newPad] = 0;
					m_switchedRight[newPad] = 0;
					m_choosingMod[newPad] = 0;
					m_uiSelectedChar[newPad] = cCharacterSelectMulti::m_unlockedchars.size();
					m_modConfirmed[newPad] = 0;
					m_uiSelectedMod[newPad] = 0;
				}
				ShowCharacter(newPad);
				m_shownPlayers = selecting;
				FillOutOldPlayerArray();
			}
			return;
		}
	}
	if (switched)
	{
		m_shownPlayers = selecting;
		FillOutOldPlayerArray();
		m_touchBlocked = 1;
		return;
	}

	if (selecting < m_shownPlayers && selecting > 1)
	{
		SortOutHighlighters(true);
	}
	m_shownPlayers = selecting;
	FillOutOldPlayerArray();

	if (m_updateStep == kStep_Input)
	{
		const int virtualPad = FindVirtualGamepadPad();
		if (static_cast<unsigned int>(virtualPad) == cFrontEndManager::m_MasterPlayerDevice || virtualPad < 0)
		{
			if (virtualPad >= -1 && g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice] != 0)
			{
				static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice])->m_subPadActive[1] = 1;
			}
		}
		else if (g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice] != 0)
		{
			static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice])->m_subPadActive[1] = 0;
		}

		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			const unsigned int pad = PartyManager::GetPadIndexByCount(member);
			char* scene;
			unsigned int screen;
			bool secondary;
			unsigned int loaderSlot;
			GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
			const bool miniGameSecondary = pad == ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad);
			if (!miniGameSecondary && m_modConfirmed[pad] != 0)
			{
				// the mod chooser's opening animation: flash the stats once it has played
				if (GetNumSelectingPlayers() == 1 || secondary)
				{
					sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
				}
				else
				{
					sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, screen + 1);
				}
				if (ToolSceneManager()->IsObjectAnimFinished(Hash(name)) == 0)
				{
					++member;
					if (PartyManager::CountMemberNum() - 1 < member)
					{
						return;
					}
				}
				else
				{
					TriggerFlash(pad);
					m_modConfirmed[pad] = 0;
				}
			}

			const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(static_cast<unsigned int>(FrontEnd_PassThrough(static_cast<int>(pad))));
			if ((buttons & cFrontEndManager::Button_Accept) != 0 && pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				// confirm
				if (m_confirmed[pad] == 0)
				{
					if (m_choosingMod[pad] == 0)
					{
						ConfirmCharacter(pad);
					}
					else
					{
						ConfirmMod(pad);
					}
				}
				continue;
			}
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				// back: out of the mod choice, out of the ready state, or out of the scene
				if (m_choosingMod[pad] != 0 && pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
					cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
				{
					m_choosingMod[pad] = 0;
					if (m_confirmed[pad] == 0)
					{
						m_modConfirmed[pad] = 1;
						if (GetNumSelectingPlayers() == 1 || secondary)
						{
							m_pLoaders[0]->TriggerZoomOut();
							sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
							ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_END"), Hash("MOD_ON_START"), PLAYBACK_LINEAR, true);
							sprintf_s(name, sizeof(name), "%s\\GRID_POS", scene);
							SceneManager* const scenes = ToolSceneManager();
							const char* const position = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
							const unsigned int endHash = Hash(position);
							const unsigned int startHash = Hash(position);
							scenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, false);
						}
						else
						{
							sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, screen + 1);
							ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_END"), Hash("MOD_ON_START"), PLAYBACK_LINEAR, true);
						}
					}
					else
					{
						m_confirmed[pad] = 0;
						m_modConfirmed[pad] = 0;
						if (GetNumSelectingPlayers() > 1 && !secondary)
						{
							sprintf_s(name, sizeof(name), "%s\\P%d_INFOGROUP", scene, screen + 1);
							ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("DESELECT_START"), Hash("DESELECT_END"), PLAYBACK_LINEAR, true);
							sprintf_s(name, sizeof(name), "%s\\P%d_MOD_PIPS", scene, screen + 1);
							ToolSceneManager()->ShowObject(Hash(name), true);
						}
						else if (secondary)
						{
							m_pLoaders[0]->TriggerZoomOut();
							sprintf_s(name, sizeof(name), "%s\\P1_ARROW_LEFT", scene);
							ToolSceneManager()->ShowObject(Hash(name), true);
							sprintf_s(name, sizeof(name), "%s\\P1_ARROW_LEFT_SELECT", scene);
							ToolSceneManager()->ShowObject(Hash(name), true);
							sprintf_s(name, sizeof(name), "%s\\P1_ARROW_RIGHT", scene);
							ToolSceneManager()->ShowObject(Hash(name), true);
							sprintf_s(name, sizeof(name), "%s\\P1_ARROW_RIGHT_SELECT", scene);
							ToolSceneManager()->ShowObject(Hash(name), true);
							sprintf_s(name, sizeof(name), "%s\\P1_MOD_PIPS", scene);
							ToolSceneManager()->ShowObject(Hash(name), true);
							sprintf_s(name, sizeof(name), "%s\\MAINGROUP", scene);
							ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("MOD_ON_END"), Hash("MOD_ON_START"), PLAYBACK_LINEAR, true);
							sprintf_s(name, sizeof(name), "%s\\GRID_POS", scene);
							const char* const position = g_cCharacterSelectMulti_numCharacterCells < 30 ? "POS_1" : "POS_3";
							GetSceneManager()->PlayObjectAnimByHash(Hash(name), Hash(position), Hash(position), PLAYBACK_LINEAR, false);
						}
					}
					SetHighlighters(pad, 0, false, false);
					UpdateStats(pad, true, false, false);
					TriggerFlash(pad);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Back, OutputRouting_Main);
					continue;
				}
				if (pad == cFrontEndManager::m_MasterPlayerDevice)
				{
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Back, OutputRouting_Main);
					m_backingOut = 1;
					NextState();
				}
				else
				{
					m_confirmed[pad] = 0;
					if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ||
						(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
						!cPartyPlayGameModeSelect::m_bModeIsMinigame)) &&
						!cPartyPlayChooseNetType::m_bIsLocal && Network_IsJoinedGame())
					{
						Network_ClearLocalCharacter(pad);
					}
				}
				continue;
			}
			if ((buttons & cFrontEndManager::Button_Right) != 0 && pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				if (m_choosingMod[pad] == 0)
				{
					SetHighlighters(pad, cFrontEndManager::Button_Right, true, false);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				}
				else if (m_confirmed[pad] == 0)
				{
					SelectMod(pad, 0x10);
				}
				continue;
			}
			if ((buttons & cFrontEndManager::Button_Left) != 0 && pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				if (m_choosingMod[pad] == 0)
				{
					SetHighlighters(pad, cFrontEndManager::Button_Left, true, false);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				}
				else if (m_confirmed[pad] == 0)
				{
					SelectMod(pad, 8);
				}
				continue;
			}
			if ((buttons & cFrontEndManager::Button_Up) != 0 && pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				if (m_choosingMod[pad] == 0)
				{
					SetHighlighters(pad, cFrontEndManager::Button_Up, true, false);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				}
				continue;
			}
			if ((buttons & cFrontEndManager::Button_Down) != 0 && pad != ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay &&
				cPartyPlayGameModeSelect::m_bModeIsMinigame) ? SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad : kNoPad))
			{
				if (m_choosingMod[pad] == 0)
				{
					SetHighlighters(pad, cFrontEndManager::Button_Down, true, false);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				}
				continue;
			}
			if ((buttons & cFrontEndManager::Button_Y) != 0 && GetNumScreens() == 1 && pad == cFrontEndManager::m_MasterPlayerDevice)
			{
				// the licence screen
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
				cLicence::SetLicenceType(false, 0);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
		}
	}

	SortOutSelctability();
	int ready = 0;
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		if (m_confirmed[(PartyManager::GetPadIndexByCount(member))] != 0)
		{
			++ready;
		}
	}
	if (ready == GetNumSelectingPlayers())
	{
		// everybody is ready
		cPartyMenu::m_Disabled = true;
		NextState();
		return;
	}
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		if (previous[pad] != m_uiSelectedChar[pad] || g_cCharacterSelectMulti_selectionChanged[pad] != 0)
		{
			g_cCharacterSelectMulti_selectionChanged[pad] = 0;
			if (pad != static_cast<unsigned int>(HasSwitchFinished()))
			{
				if (GetNumSelectingPlayers() > 1)
				{
					char* scene;
					unsigned int screen;
					bool secondary;
					unsigned int loaderSlot;
					GetPlayerScreenInfo(pad, &scene, screen, secondary, loaderSlot);
				}
				ShowCharacter(pad);
			}
		}
	}
	// the loaders of the pads that left
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		if (!PartyManager::IsMemberEnabled(pad) && GetNumSelectingPlayers() != 0)
		{
			const unsigned int slot = PartyManager::CountMemberNum() != 1 ? pad + 1 : pad;
			if (slot != 0)
			{
				m_pLoaders[slot]->TriggerUnLoad();
			}
		}
	}
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		previous[member] = PartyManager::GetPadIndexByCount(member);
	}
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		bool present = false;
		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			if (previous[member] == pad)
			{
				present = true;
				break;
			}
		}
		if (!present)
		{
			m_confirmed[pad] = 0;
			m_choosingMod[pad] = 0;
		}
	}
}
