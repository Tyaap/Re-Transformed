#include "Racer.h"
#include "RacerMods.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "GameConfig.h"
#include "GameInfo.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "World.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/Frontend/cCharacterSelectMulti.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include "GenHashTable_TextHashes.h"

char g_RacerModService_EmptyTable = 0;  // 0x00BAF4F4

// whether any of the racer's stats differs from its setup
int Racer::IsHandlingStatModified()
{
	if (GetForcePilotAidOn() || IsSpeedStatModified() || IsAllstarStatModified() || IsAccelStatModified() ||
		IsBoostStatModified())
	{
		return 1;
	}
	return 0;
}

void RacerModService::InitialiseService()
{
	m_timer = 0.0f;
	m_pendingMod = 0;
	m_hudHidden = 0;
	m_currentMod = -1;
	m_started = 0;
	m_shown = 0;
}

void RacerModService::UpdateService(float)
{
	if (RaceHandler::m_eRaceSituation != eRaceSituation_Racing)
	{
		if (m_shown != 0)
		{
			const HUD::MsgParam hide(0);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_ENABLE_GROUP, m_pRacer->m_view, &hide, 1);
			m_shown = 0;
		}
		return;
	}
	if (RaceHandler::m_pCurrentGame != 0 && RaceHandler::m_pCurrentGame->m_mode == Hash("Versus") && RaceHandler::m_pGameType != 0 &&
		static_cast<Race_GameTypeVersus*>(RaceHandler::m_pGameType)->m_roundInterval != 0)
	{
		const HUD::MsgParam hide(0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_ENABLE_GROUP, m_pRacer->m_view, &hide, 1);
		return;
	}
	m_pRacer->IsHandlingStatModified();
	if (m_started != 0)
	{
		return;
	}
	m_started = 1;
	m_shown = 1;
	const int modified = m_pRacer->IsHandlingStatModified();
	const unsigned int selected = cCharacterSelectMulti::m_uiSelectedMod[GameManager::m_GameConfig.m_driverTypes[m_pRacer->m_index]];
	if (selected == 0)
	{
		return;
	}
	if (modified == 0)
	{
		m_hudHidden = 1;
		const HUD::MsgParam hide(0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_ENABLE_GROUP, m_pRacer->m_view, &hide, 1);
	}
	else
	{
		const HUD::MsgParam show(1);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_WAKE_GROUP, m_pRacer->m_view, &show, 1);
		if (selected >= 1 && selected <= 5)
		{
			const RacerInfo* const info = m_pRacer->m_pRacerInfo;
			const unsigned int mod = selected == 1 ? info->m_challengeMod : info->m_levelUpMods[selected - 2];
			unsigned int icon;
			if (mod == Hash("Balanced") || mod == Hash("BalancedSuper")) icon = 0;
			else if (mod == Hash("Acceleration")) icon = HASH_HUD_Mod_Acc_tga;
			else if (mod == Hash("AccelerationSuper")) icon = HASH_HUD_Mod_Super_Acceleration_tga;
			else if (mod == Hash("Boost")) icon = HASH_HUD_Mod_Boost_tga;
			else if (mod == Hash("BoostSuper")) icon = HASH_HUD_Mod_Super_Boost_tga;
			else if (mod == Hash("Speed")) icon = HASH_HUD_Mod_Speed_tga;
			else if (mod == Hash("SpeedSuper")) icon = HASH_HUD_Mod_Super_Speed_tga;
			else if (mod == Hash("Handling")) icon = HASH_HUD_Mod_Handling_tga;
			else if (mod == Hash("HandlingSuper")) icon = HASH_HUD_Mod_Super_Handling_tga;
			else icon = 0;
			if (icon != 0)
			{
				m_currentMod = static_cast<int>(icon);
				const HUD::MsgParam type(static_cast<int>(icon));
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_SET_GROUP_TEXTURE, m_pRacer->m_view, &type, 1);
				return;
			}
		}
	}
	const HUD::MsgParam hide(0);
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_ENABLE_GROUP, m_pRacer->m_view, &hide, 1);
}

RacerModService::RacerModService()
{
	m_timer = 0.0f;
	m_pRacer = 0;
	m_pendingMod = 0;
	m_hudHidden = 0;
	m_started = 0;
	m_shown = 0;
	m_pModTable = &g_RacerModService_EmptyTable;
	m_currentMod = -1;
}

RacerModService::~RacerModService()
{
}
