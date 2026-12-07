#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "PursuitWeaponUI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/TextHashes.h"
#include "Libraries/Race/Source/GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitVehicle.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// {from, to} key frame pairs (the first object, then the others), and the four objects (every 16 bytes)
unsigned int g_PursuitUI_FirstPair[2] = { 0x1ABF2DFEu, 0x157EB98u };       // 0x00BA8D70
unsigned int g_PursuitUI_OtherPair[2] = { 0x34D29A29u, 0x34D29A29u };       // 0x00BA8D78
unsigned int g_PursuitUI_Objects[4][4] = {
	{ 0x59CC3987u, 0x0459A23Cu, 0xBBD136C9u, 0x798289C4u },
	{ 0x81DC48ADu, 0xA0B54CDBu, 0x69D910C1u, 0x9B8C19BDu },
	{ 0x33D9CC54u, 0x8165D53Cu, 0x9A8F9D32u, 0x37A46B40u },
	{ 0xC533DDA1u, 0x920503A8u, 0x1887A060u, 0x1BFD1946u },
};    // 0x00BA8D80
// the cannons
unsigned int g_PursuitUI_Cannons[4][3] = {
	{ 0x1880EA62u, 0xF68F88C8u, 0x725B2620u },
	{ 0xCB1C709Bu, 0x18D3FB42u, 0x361277C7u },
	{ 0xDA44AE1Eu, 0xB425A359u, 0xC0EC6E60u },
	{ 0xC7E40721u, 0x9F649328u, 0xD3F033A9u },
};    // 0x00BA8DC0

namespace
{
	const unsigned int kWeapon0 = 0x59CC3987;
	const unsigned int kWeapon1 = 0x81DC48AD;
	const unsigned int kWeapon2 = 0x33D9CC54;
	const unsigned int kCannon3 = 0x1880EA62;
	const unsigned int kCannon2 = 0xCB1C709B;
	const unsigned int kCannon1 = 0xDA44AE1E;
	const unsigned int kCannon0 = 0xC7E40721;

	const unsigned int kWeaponChangeA = 0xB6DC602D;
	const unsigned int kWeaponChangeB = 0xAAFC546B;
	const unsigned int kFireA = 0xC2B16C14;
	const unsigned int kFireB = 0x3F4618C6;

	const float kReloadDuration = 10.0f;

	const unsigned int kReloadObject = 0x1060B8BA;
}

// UpdateAmmoTurnOn / UpdateAmmoTurnOff: the ammo light of one of the ten slots plays its animation
// between its off and on keys (or back), the slot's object and keys being fixed hashes.
void PursuitWeaponUI::UpdateAmmoTurnOn(unsigned int slot)
{
	unsigned int object;
	unsigned int from;
	unsigned int to;
	if (slot == 0)
	{
		to = 0x7A748BE3;
		from = 0xBDFDDA18;
		object = 0xDF041B93;
	}
	else if (slot == 1)
	{
		to = 0x7CD66D2D;
		from = 0x802BE183;
		object = 0x04E42B1E;
	}
	else if (slot == 2)
	{
		to = 0xA1C833ED;
		from = 0x807D8D70;
		object = 0xB52BA6AA;
	}
	else if (slot == 3)
	{
		to = 0x1EE196BE;
		from = 0x497A8A4B;
		object = 0x432A1AE6;
	}
	else if (slot == 4)
	{
		to = 0x3121E8A0;
		from = 0x979DC2C6;
		object = 0x6E8E96D5;
	}
	else if (slot == 5)
	{
		to = 0x9DC9C9E7;
		from = 0x5B7AF76A;
		object = 0xB6C335F5;
	}
	else if (slot == 6)
	{
		to = 0x600C3B93;
		from = 0x015CCCB4;
		object = 0x71D0BA5A;
	}
	else if (slot == 7)
	{
		to = 0x06E2CE6B;
		from = 0x2192E855;
		object = 0x2F7ECC85;
	}
	else if (slot == 8)
	{
		to = 0x5A94B896;
		from = 0x57B8F3BA;
		object = 0x7D6E41CB;
	}
	else
	{
		if (slot != 9)
		{
			return;
		}
		to = 0xB28FE939;
		from = 0xE57C9913;
		object = 0x91CF5CD6;
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(object, from, to, PLAYBACK_LINEAR, true);
}

void PursuitWeaponUI::UpdateAmmoTurnOff(unsigned int slot)
{
	unsigned int object;
	unsigned int from;
	unsigned int to;
	if (slot == 0)
	{
		to = 0xBDFDDA18;
		from = 0x7A748BE3;
		object = 0xDF041B93;
	}
	else if (slot == 1)
	{
		to = 0x802BE183;
		from = 0x7CD66D2D;
		object = 0x04E42B1E;
	}
	else if (slot == 2)
	{
		to = 0x807D8D70;
		from = 0xA1C833ED;
		object = 0xB52BA6AA;
	}
	else if (slot == 3)
	{
		to = 0x497A8A4B;
		from = 0x1EE196BE;
		object = 0x432A1AE6;
	}
	else if (slot == 4)
	{
		to = 0x979DC2C6;
		from = 0x3121E8A0;
		object = 0x6E8E96D5;
	}
	else if (slot == 5)
	{
		to = 0x5B7AF76A;
		from = 0x9DC9C9E7;
		object = 0xB6C335F5;
	}
	else if (slot == 6)
	{
		to = 0x015CCCB4;
		from = 0x600C3B93;
		object = 0x71D0BA5A;
	}
	else if (slot == 7)
	{
		to = 0x2192E855;
		from = 0x06E2CE6B;
		object = 0x2F7ECC85;
	}
	else if (slot == 8)
	{
		to = 0x57B8F3BA;
		from = 0x5A94B896;
		object = 0x7D6E41CB;
	}
	else
	{
		if (slot != 9)
		{
			return;
		}
		to = 0xE57C9913;
		from = 0xB28FE939;
		object = 0x91CF5CD6;
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(object, from, to, PLAYBACK_LINEAR, true);
}

// UpdateHealth hides the six health objects (two rows of three).
void PursuitWeaponUI::UpdateHealth()
{
	unsigned int first[3];
	first[0] = 0x8E9B36A6;
	first[1] = 0xE3A61824;
	first[2] = 0x612358CB;
	unsigned int second[3];
	second[0] = 0x60B62E02;
	second[1] = 0x015C7245;
	second[2] = 0x70C91D06;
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
	const unsigned int kOnFrom = 0x1ABF2DFE;
	const unsigned int kOnTo = 0x0157EB98;
	if (weapon == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(kWeapon0, kOnFrom, kOnTo, PLAYBACK_LINEAR, true);
	}
	else
	{
		if (weapon == 1)
		{
			ToolSceneManager()->PlayObjectAnimByHash(kWeapon1, kOnFrom, kOnTo, PLAYBACK_LINEAR, true);
		}
		else if (weapon == 2)
		{
			ToolSceneManager()->PlayObjectAnimByHash(kWeapon2, kOnFrom, kOnTo, PLAYBACK_LINEAR, true);
		}
		ToolSceneManager()->PlayObjectAnimByHash(kWeapon0, HASH_NOT_SELECTED, HASH_NOT_SELECTED, PLAYBACK_LINEAR, true);
	}
	if (weapon != 1)
	{
		ToolSceneManager()->PlayObjectAnimByHash(kWeapon1, HASH_NOT_SELECTED, HASH_NOT_SELECTED, PLAYBACK_LINEAR, true);
	}
	if (weapon != 2)
	{
		ToolSceneManager()->PlayObjectAnimByHash(kWeapon2, HASH_NOT_SELECTED, HASH_NOT_SELECTED, PLAYBACK_LINEAR, true);
	}
}

bool PursuitWeaponUI::IsChangeWeaponFinished()
{
	if (!(ToolSceneManager()->IsObjectAnimFinished(kWeapon0) != 0))
	{
		return false;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(kWeapon1) != 0))
	{
		return false;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(kWeapon2) != 0))
	{
		return false;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(kCannon3) != 0))
	{
		return false;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(kCannon2) != 0))
	{
		return false;
	}
	if (!(ToolSceneManager()->IsObjectAnimFinished(kCannon1) != 0))
	{
		return false;
	}
	return ToolSceneManager()->IsObjectAnimFinished(kCannon0) != 0;
}

void PursuitWeaponUI::ChangeWeapon(unsigned int weapon)
{
	ToolSceneManager()->PlayObjectAnimByHash(kWeapon0, kWeaponChangeA, kWeaponChangeB, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(kWeapon1, kWeaponChangeA, kWeaponChangeB, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(kWeapon2, kWeaponChangeA, kWeaponChangeB, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(kCannon3, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(kCannon2, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(kCannon1, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(kCannon0, HASH_LOAD_START, HASH_LOAD_END, PLAYBACK_LINEAR, true);
	m_reloadDuration = 1.0f;
	m_reloadTime = kReloadDuration;
}

void PursuitWeaponUI::Fire(unsigned int cannon)
{
	unsigned int object;
	if (cannon == 3)
	{
		object = kCannon3;
	}
	else if (cannon == 2)
	{
		object = kCannon2;
	}
	else if (cannon == 1)
	{
		object = kCannon1;
	}
	else
	{
		if (cannon != 0)
		{
			return;
		}
		object = kCannon0;
	}
	ToolSceneManager()->PlayObjectAnimByHash(object, kFireA, kFireB, PLAYBACK_LINEAR, true);
}

int PursuitWeaponUI::IsFireReloadFinished()
{
	return m_reloadDuration < m_reloadTime;
}

void PursuitWeaponUI::ReloadWeapon()
{
	ToolSceneManager()->PlayObjectAnimByHash(kReloadObject, HASH_RELOAD_OFF, HASH_RELOAD_ON, PLAYBACK_LINEAR, true);
}

void PursuitWeaponUI::ReloadWeaponOff()
{
	ToolSceneManager()->PlayObjectAnimByHash(kReloadObject, HASH_RELOAD_ON, HASH_RELOAD_OFF, PLAYBACK_LINEAR, true);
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

		ToolSceneManager()->SetObjectKeyframeByHash(kCannon3, HASH_LOAD_START, HASH_LOAD_END, blend, true);
		ToolSceneManager()->SetObjectKeyframeByHash(kCannon2, HASH_LOAD_START, HASH_LOAD_END, blend, true);
		ToolSceneManager()->SetObjectKeyframeByHash(kCannon1, HASH_LOAD_START, HASH_LOAD_END, blend, true);
		ToolSceneManager()->SetObjectKeyframeByHash(kCannon0, HASH_LOAD_START, HASH_LOAD_END, blend, true);
	}
}

// The scene starts, plays its intro section and takes touches on the weapon and cannon buttons;
// the four "selected" objects start hidden.
PursuitWeaponUI::PursuitWeaponUI()
	: m_pVehicle(0)
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StartSumoToolScene(HASH_PURSUIT, 1, 0);
	ToolSceneManager()->PlayObjectAnimByHash(0xC934688B, HUDHash_OFF, HUDHash_ON, PLAYBACK_LINEAR, true);
	for (unsigned int i = 0; i < 4; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddTouchObject(g_PursuitUI_Objects[i][1], this);
	}
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(0xC533DDA1, true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(0x920503A8, true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(0x1887A060, true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(0x1BFD1946, true);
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
}

// a reload blend started over the duration from no time
void PursuitWeaponUI::ReloadBlend(unsigned int, float duration)
{
	m_reloadDuration = duration;
	m_reloadTime = 0.0f;
	ReloadBlendUpdate(0.0f);
}
