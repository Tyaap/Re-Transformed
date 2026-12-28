#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "PursuitWeaponUI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_TextHashes.h"
#include "Libraries/Race/Source/GenHashTable_HUDHashes.h"
#include "Race_GameType_PursuitVehicle.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kReloadDuration = 10.0f;
}

// {from, to} key frame pairs (the first object, then the others), and the four objects (every 16 bytes)
unsigned int g_PursuitUI_FirstPair[2] = { DESC_Pursuit_On_Start, DESC_Pursuit_On_End };  // 0x00BA8D70
unsigned int g_PursuitUI_OtherPair[2] = { HASH_NOT_SELECTED, HASH_NOT_SELECTED };  // 0x00BA8D78
unsigned int g_PursuitUI_Objects[4][4] = {
	{ DESC_Pursuit_Weapon_0, DESC_Pursuit_Weapon_0_Touch, DESC_Pursuit_Weapon_0_Part2, DESC_Pursuit_Weapon_0_Part3 },
	{ DESC_Pursuit_Weapon_1, DESC_Pursuit_Weapon_1_Touch, DESC_Pursuit_Weapon_1_Part2, DESC_Pursuit_Weapon_1_Part3 },
	{ DESC_Pursuit_Weapon_2, DESC_Pursuit_Weapon_2_Touch, DESC_Pursuit_Weapon_2_Part2, DESC_Pursuit_Weapon_2_Part3 },
	{ DESC_Pursuit_Weapon_3, DESC_Pursuit_Weapon_3_Touch, DESC_Pursuit_Weapon_3_Part2, DESC_Pursuit_Weapon_3_Part3 },
};  // 0x00BA8D80
// the cannons
unsigned int g_PursuitUI_Cannons[4][3] = {
	{ DESC_Pursuit_Cannon_3, DESC_Pursuit_Cannon_3_Touch, DESC_Pursuit_Cannon_3_Part2 },
	{ DESC_Pursuit_Cannon_2, DESC_Pursuit_Cannon_2_Touch, DESC_Pursuit_Cannon_2_Part2 },
	{ DESC_Pursuit_Cannon_1, DESC_Pursuit_Cannon_1_Touch, DESC_Pursuit_Cannon_1_Part2 },
	{ DESC_Pursuit_Cannon_0, DESC_Pursuit_Cannon_0_Touch, DESC_Pursuit_Cannon_0_Part2 },
};  // 0x00BA8DC0

// UpdateAmmoTurnOn / UpdateAmmoTurnOff: the ammo light of one of the ten slots plays its animation
// between its off and on keys (or back), the slot's object and keys being fixed hashes.
void PursuitWeaponUI::UpdateAmmoTurnOn(unsigned int slot)
{
	unsigned int object;
	unsigned int from;
	unsigned int to;
	if (slot == 0)
	{
		to = DESC_Pursuit_Ammo_0_On;
		from = DESC_Pursuit_Ammo_0_Off;
		object = DESC_Pursuit_Ammo_0;
	}
	else if (slot == 1)
	{
		to = DESC_Pursuit_Ammo_1_On;
		from = DESC_Pursuit_Ammo_1_Off;
		object = DESC_Pursuit_Ammo_1;
	}
	else if (slot == 2)
	{
		to = DESC_Pursuit_Ammo_2_On;
		from = DESC_Pursuit_Ammo_2_Off;
		object = DESC_Pursuit_Ammo_2;
	}
	else if (slot == 3)
	{
		to = DESC_Pursuit_Ammo_3_On;
		from = DESC_Pursuit_Ammo_3_Off;
		object = DESC_Pursuit_Ammo_3;
	}
	else if (slot == 4)
	{
		to = DESC_Pursuit_Ammo_4_On;
		from = DESC_Pursuit_Ammo_4_Off;
		object = DESC_Pursuit_Ammo_4;
	}
	else if (slot == 5)
	{
		to = DESC_Pursuit_Ammo_5_On;
		from = DESC_Pursuit_Ammo_5_Off;
		object = DESC_Pursuit_Ammo_5;
	}
	else if (slot == 6)
	{
		to = DESC_Pursuit_Ammo_6_On;
		from = DESC_Pursuit_Ammo_6_Off;
		object = DESC_Pursuit_Ammo_6;
	}
	else if (slot == 7)
	{
		to = DESC_Pursuit_Ammo_7_On;
		from = DESC_Pursuit_Ammo_7_Off;
		object = DESC_Pursuit_Ammo_7;
	}
	else if (slot == 8)
	{
		to = DESC_Pursuit_Ammo_8_On;
		from = DESC_Pursuit_Ammo_8_Off;
		object = DESC_Pursuit_Ammo_8;
	}
	else
	{
		if (slot != 9)
		{
			return;
		}
		to = DESC_Pursuit_Ammo_9_On;
		from = DESC_Pursuit_Ammo_9_Off;
		object = DESC_Pursuit_Ammo_9;
	}
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(object, from, to, PLAYBACK_LINEAR, true);
}

void PursuitWeaponUI::UpdateAmmoTurnOff(unsigned int slot)
{
	unsigned int object;
	unsigned int from;
	unsigned int to;
	if (slot == 0)
	{
		to = DESC_Pursuit_Ammo_0_Off;
		from = DESC_Pursuit_Ammo_0_On;
		object = DESC_Pursuit_Ammo_0;
	}
	else if (slot == 1)
	{
		to = DESC_Pursuit_Ammo_1_Off;
		from = DESC_Pursuit_Ammo_1_On;
		object = DESC_Pursuit_Ammo_1;
	}
	else if (slot == 2)
	{
		to = DESC_Pursuit_Ammo_2_Off;
		from = DESC_Pursuit_Ammo_2_On;
		object = DESC_Pursuit_Ammo_2;
	}
	else if (slot == 3)
	{
		to = DESC_Pursuit_Ammo_3_Off;
		from = DESC_Pursuit_Ammo_3_On;
		object = DESC_Pursuit_Ammo_3;
	}
	else if (slot == 4)
	{
		to = DESC_Pursuit_Ammo_4_Off;
		from = DESC_Pursuit_Ammo_4_On;
		object = DESC_Pursuit_Ammo_4;
	}
	else if (slot == 5)
	{
		to = DESC_Pursuit_Ammo_5_Off;
		from = DESC_Pursuit_Ammo_5_On;
		object = DESC_Pursuit_Ammo_5;
	}
	else if (slot == 6)
	{
		to = DESC_Pursuit_Ammo_6_Off;
		from = DESC_Pursuit_Ammo_6_On;
		object = DESC_Pursuit_Ammo_6;
	}
	else if (slot == 7)
	{
		to = DESC_Pursuit_Ammo_7_Off;
		from = DESC_Pursuit_Ammo_7_On;
		object = DESC_Pursuit_Ammo_7;
	}
	else if (slot == 8)
	{
		to = DESC_Pursuit_Ammo_8_Off;
		from = DESC_Pursuit_Ammo_8_On;
		object = DESC_Pursuit_Ammo_8;
	}
	else
	{
		if (slot != 9)
		{
			return;
		}
		to = DESC_Pursuit_Ammo_9_Off;
		from = DESC_Pursuit_Ammo_9_On;
		object = DESC_Pursuit_Ammo_9;
	}
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(object, from, to, PLAYBACK_LINEAR, true);
}

// UpdateHealth hides the six health objects (two rows of three).
void PursuitWeaponUI::UpdateHealth()
{
	unsigned int first[3];
	first[0] = DESC_Pursuit_Health_A0;
	first[1] = DESC_Pursuit_Health_A1;
	first[2] = DESC_Pursuit_Health_A2;
	unsigned int second[3];
	second[0] = DESC_Pursuit_Health_B0;
	second[1] = DESC_Pursuit_Health_B1;
	second[2] = DESC_Pursuit_Health_B2;
	for (int i = 0; i < 3; ++i)
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(first[i], true);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(second[i], true);
	}
}

void PursuitWeaponUI::OnTouch(unsigned int id, float, float, int event)
{
	if (event != 1)
	{
		return;
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		if (g_PursuitUI_Objects[i][1] == id)
		{
			PursuitVehicle* const vehicle = m_pVehicle;
			if (vehicle != 0)
			{
				vehicle->SelectWeapon(i);
			}
			return;
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		if (g_PursuitUI_Cannons[i][1] == id)
		{
			PursuitVehicle* const vehicle = m_pVehicle;
			if (vehicle != 0)
			{
				vehicle->FirePressed(3 - i);
			}
			return;
		}
	}
}

void PursuitWeaponUI::Reset()
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		const unsigned int* const pair = i != 0 ? g_PursuitUI_OtherPair : g_PursuitUI_FirstPair;
		ToolSceneManager()->PlayObjectAnimByHash(g_PursuitUI_Objects[i][0], pair[0], pair[1], PLAYBACK_LINEAR, true);
	}

	m_reloadTime = kReloadDuration;
	m_reloadDuration = 1.0f;
}

// The usable weapon plays its turn-on section; the other two go to their off frame.
void PursuitWeaponUI::SetWeaponUsable(unsigned int weapon)
{
	if (weapon == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_0, DESC_Pursuit_On_Start, DESC_Pursuit_On_End,
			PLAYBACK_LINEAR, true);
	}
	else
	{
		if (weapon == 1)
		{
			ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_1, DESC_Pursuit_On_Start, DESC_Pursuit_On_End,
				PLAYBACK_LINEAR, true);
		}
		else if (weapon == 2)
		{
			ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_2, DESC_Pursuit_On_Start, DESC_Pursuit_On_End,
				PLAYBACK_LINEAR, true);
		}
		ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_0, HASH_NOT_SELECTED, HASH_NOT_SELECTED,
			PLAYBACK_LINEAR, true);
	}
	if (weapon != 1)
	{
		ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_1, HASH_NOT_SELECTED, HASH_NOT_SELECTED,
			PLAYBACK_LINEAR, true);
	}
	if (weapon != 2)
	{
		ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_2, HASH_NOT_SELECTED, HASH_NOT_SELECTED,
			PLAYBACK_LINEAR, true);
	}
}

int PursuitWeaponUI::IsChangeWeaponFinished()
{
	if (!(ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Weapon_0) != 0))
	{
		return 0;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Weapon_1) != 0))
	{
		return 0;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Weapon_2) != 0))
	{
		return 0;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Cannon_3) != 0))
	{
		return 0;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Cannon_2) != 0))
	{
		return 0;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Cannon_1) != 0))
	{
		return 0;
	}
	return ToolSceneManager()->IsObjectAnimFinished(DESC_Pursuit_Cannon_0) != 0;
}

void PursuitWeaponUI::ChangeWeapon(unsigned int weapon)
{
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_0, DESC_Pursuit_WeaponChange_Start,
		DESC_Pursuit_WeaponChange_End, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_1, DESC_Pursuit_WeaponChange_Start,
		DESC_Pursuit_WeaponChange_End, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Weapon_2, DESC_Pursuit_WeaponChange_Start,
		DESC_Pursuit_WeaponChange_End, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Cannon_3, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR,
		true);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Cannon_2, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR,
		true);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Cannon_1, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR,
		true);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Cannon_0, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR,
		true);
	m_reloadDuration = 1.0f;
	m_reloadTime = kReloadDuration;
}

void PursuitWeaponUI::Fire(unsigned int cannon)
{
	unsigned int object;
	if (cannon == 3)
	{
		object = DESC_Pursuit_Cannon_3;
	}
	else if (cannon == 2)
	{
		object = DESC_Pursuit_Cannon_2;
	}
	else if (cannon == 1)
	{
		object = DESC_Pursuit_Cannon_1;
	}
	else
	{
		if (cannon != 0)
		{
			return;
		}
		object = DESC_Pursuit_Cannon_0;
	}
	ToolSceneManager()->PlayObjectAnimByHash(object, DESC_Pursuit_Fire_Start, DESC_Pursuit_Fire_End, PLAYBACK_LINEAR,
		true);
}

int PursuitWeaponUI::IsFireReloadFinished()
{
	return m_reloadDuration < m_reloadTime;
}

void PursuitWeaponUI::ReloadWeapon()
{
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Reload, HASH_RELOAD_OFF, HASH_RELOAD_ON, PLAYBACK_LINEAR,
		true);
}

void PursuitWeaponUI::ReloadWeaponOff()
{
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Reload, HASH_RELOAD_ON, HASH_RELOAD_OFF, PLAYBACK_LINEAR,
		true);
}

void PursuitWeaponUI::ReloadBlendUpdate(float deltaTime)
{
	if (m_reloadTime < m_reloadDuration)
	{
		m_reloadTime = deltaTime + m_reloadTime;
		float blend = m_reloadTime / m_reloadDuration;
		if (blend > 1.0f)
		{
			blend = 1.0f;
		}

		ToolSceneManager()->SetObjectKeyframeByHash(DESC_Pursuit_Cannon_3, HASH_LOAD_START, HASH_LOAD_END, blend, true);
		ToolSceneManager()->SetObjectKeyframeByHash(DESC_Pursuit_Cannon_2, HASH_LOAD_START, HASH_LOAD_END, blend, true);
		ToolSceneManager()->SetObjectKeyframeByHash(DESC_Pursuit_Cannon_1, HASH_LOAD_START, HASH_LOAD_END, blend, true);
		ToolSceneManager()->SetObjectKeyframeByHash(DESC_Pursuit_Cannon_0, HASH_LOAD_START, HASH_LOAD_END, blend, true);
	}
}

// The scene starts, plays its intro section and takes touches on the weapon and cannon buttons;
// the four "selected" objects start hidden.
PursuitWeaponUI::PursuitWeaponUI()
	: m_pVehicle(0)
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StartSumoToolScene(HASH_PURSUIT, 1, 0);
	ToolSceneManager()->PlayObjectAnimByHash(DESC_Pursuit_Intro, HUDHash_OFF, HUDHash_ON, PLAYBACK_LINEAR, true);
	for (unsigned int i = 0; i < 4; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddTouchObject(g_PursuitUI_Objects[i][1], this);
	}
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(DESC_Pursuit_Weapon_3, true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(DESC_Pursuit_Weapon_3_Touch, true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(DESC_Pursuit_Weapon_3_Part2, true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(DESC_Pursuit_Weapon_3_Part3, true);
	for (unsigned int i = 0; i < 4; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddTouchObject(g_PursuitUI_Cannons[i][1], this);
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddTouchObject(HASH_RELOAD, this);
	UpdateHealth();
	Reset();
}

PursuitWeaponUI::~PursuitWeaponUI()
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StopSumoToolScene(HASH_PURSUIT);
	// not in the original: no touch reaches this once it is gone (as ShinobiUI does)
	for (unsigned int i = 0; i < 4; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->RemoveTouchObjects(g_PursuitUI_Objects[i][1]);
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->RemoveTouchObjects(g_PursuitUI_Cannons[i][1]);
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->RemoveTouchObjects(HASH_RELOAD);
}

// a reload blend started over the duration from no time
void PursuitWeaponUI::ReloadBlend(unsigned int, float duration)
{
	m_reloadDuration = duration;
	m_reloadTime = 0.0f;
	ReloadBlendUpdate(0.0f);
}
