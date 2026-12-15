#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponPodManager.h"
#include "GenHashTable_WeaponPodHashes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeCreateNode.h"
#include "WeaponPodNode.h"
#include "Libraries/Race/Source/RacerAllStarPower.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;
class SlXMLAttribute;

// The item allocation overrides read from the weapon pod manager XML (statics).
WeaponPodManagerSetup WeaponPodManager::m_Setup = { 0.0f, 1.0f, 15.0f };  // 0x00BC1C38
WeaponPodManager* WeaponPodManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3DC

SeManagerBase* WeaponPodManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int WeaponPodManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WeaponPodManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WeaponPodManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void WeaponPodManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "WeaponPod";
}

// Deleting the manager's objects lets go of the node it holds.
void WeaponPodManager::OnDeleteObjects()
{
	m_pDefinitionNode = 0;
}

void WeaponPodManager::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "ItemAllocationOverrides", flags, 1);
	SlXML::AccessF32(group, "SwarmTimeTo100PerCentProb", &m_Setup.m_swarmTimeTo100PerCentProb, flags, 0.0f, 180.0f, 0.001f);
	SlXML::AccessF32(group, "AIAwardAllStarProbMod", &m_Setup.m_aiAwardAllStarProbMod, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "AwardAllStarCooldownTime", &m_Setup.m_awardAllStarCooldownTime, flags, 0.0f, 60.0f, 0.001f);
}

// OnOpen registers the manager's update callback with the app and reads the "nopickups"
// command line switch.
int WeaponPodManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	m_noPickups = SeApp::ms_pSingleton->FindCommandLineArg("nopickups") != 0 ? 1u : 0u;
	return 1;
}

// drops every particle system the manager's cloner made (the world's destructor calls this)
void WeaponPodManager::ClearParticleClones()
{
	if (m_pParticleCloner != 0)
	{
		m_pParticleCloner->Clear();
	}
}

// Once all managers exist, the manager makes the shared weapon pod definition node.
// not in the original: the manager runs at every fast tick (its cooldown, first place time and allocation clock go by
// the clock's frame time); the item boxes themselves are scene nodes, updated with the scene at the 60 Hz tick
void WeaponPodManager::OnPostManagersInitialised()
{
	m_pDefinitionNode = SeCreateNode<WeaponPodDefinitionNode>();
	SeApp_SetManagerFast(this, 1);
}

void WeaponPodManager::Restart()
{
	m_firstPlaceTime = 0.0f;
	m_firstPlaceRacer = -1;
	m_itemAllocation.Reset();
	m_allStarCooldown = 0.0f;
}

// A new manager: named, not updated yet, no definition, no pod chosen and the pod timers at zero,
// with an empty particle cloner of its own.
WeaponPodManager::WeaponPodManager()
{
	SetUidName("WeaponPodManager", 1);
	m_hasUpdated = 0;
	m_noPickups = 0;
	m_firstPlaceTime = 0.0f;
	m_allStarCooldown = 0.0f;
	m_firstPlaceRacer = -1;
	m_pParticleCloner = new SeParticleCloner;
}

// The cloner is deleted; the members (the pod list, the definition reference, the item
// allocation and the two records) go with the manager.
WeaponPodManager::~WeaponPodManager()
{
	delete m_pParticleCloner;
}

void WeaponPodManager::OnUpdate()
{
	if (m_hasUpdated == 0)
	{
		m_hasUpdated = 1;
	}
	m_allStarCooldown -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	UpdateFirstPlaceAttackCheck();
	m_itemAllocation.Update();
	if (m_noPickups == 0)
	{
		return;
	}
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
	{
		SeNodeBase* const instance = node->second;
		instance->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

// The awards. The race's leader builds up a chance of a first place attack (over the swarm time, reset
// when another racer takes the lead); the all star award has a cooldown.
// While one racer stays first its time goes up to 1 (in the swarm time); else it starts over
void WeaponPodManager::UpdateFirstPlaceAttackCheck()
{
	if (RaceHandler::m_eRaceType != eRaceType_Race)
	{
		return;
	}
	float step = 0.0f;
	float time = 0.0f;
	if (m_Setup.m_swarmTimeTo100PerCentProb > time)
	{
		step = 1.0f / m_Setup.m_swarmTimeTo100PerCentProb * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	}
	int first = -1;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_pRacerStats != 0 && racer->m_pRacerStats->m_position == 0)
		{
			first = i;
			if (i == m_firstPlaceRacer)
			{
				step += m_firstPlaceTime;
				m_firstPlaceTime = step;
				time = 1.0f;
				if (step > time)
				{
					break;
				}
				m_firstPlaceRacer = first;
				return;
			}
			break;
		}
	}
	m_firstPlaceRacer = first;
	m_firstPlaceTime = time;
}

// Only in a normal race and not in the one event without it; the racer's table must have the weapon
// and no one may hold it or have it running. A racer that has not been first since the time was
// reset gets nothing; the roll is against the time (half of it when a player is first).
int WeaponPodManager::CheckAwardFirstPlaceAttack(Racer* racer)
{
	if (RaceHandler::m_eRaceType != eRaceType_Race || RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace || racer == 0)
	{
		return 0;
	}
	if (m_itemAllocation.GetMaxCount(racer) == 0 || RaceHandler::m_pWorld == 0)
	{
		return 0;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const other = RaceHandler::GetCar(i);
		if (other != 0)
		{
			Inventory* const inventory = static_cast<Inventory*>(other->m_services.GetService(ServiceHash_INVENTORY));
			if (inventory != 0 && inventory->IsHoldingWeapon(kWPN_1ST_PLACE_ATTACK_PROJECTILE))
			{
				return 0;
			}
		}
	}
	if (RaceHandler::m_pWorld->m_pWeaponManager->GetNumActiveWeapons(KWPN_1ST_PLACE_ATTACK) != 0)
	{
		return 0;
	}
	unsigned int table = 0;
	unsigned int index = 0;
	m_itemAllocation.GetTableIDandIndex(racer, table, index);
	if (m_itemAllocation.HasCooldownExpired(m_itemAllocation.m_pTables[table], index, kWPN_1ST_PLACE_ATTACK_PROJECTILE) == 0)
	{
		return 0;
	}
	if (racer->m_index == m_firstPlaceRacer)
	{
		return 0;
	}
	const float roll = RandGame.genrand_f32();
	float scale = 1.0f;
	Racer* const first = RaceHandler::GetCar(m_firstPlaceRacer);
	if (first != 0 && first->IsPlayerRacer())
	{
		scale = 0.5f;
	}
	if (roll < m_firstPlaceTime * scale)
	{
		m_firstPlaceTime = 0.0f;
		m_itemAllocation.RefreshCooldownTime(racer);
		return 1;
	}
	return 0;
}

// past the cooldown, to a racer whose inventory shows on the HUD (or has none); AI racers by the
// probability modifier
int WeaponPodManager::CheckAwardAllStar(Racer* racer)
{
	if (RaceHandler::m_eRaceType != eRaceType_Race || racer == 0 || !(m_allStarCooldown < 0.0f))
	{
		return 0;
	}
	const Inventory* const inventory = static_cast<const Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0 && inventory->m_hudEnabled == 0)
	{
		return 0;
	}
	AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(racer->m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (power == 0)
	{
		return 0;
	}
	float chance = m_Setup.m_aiAwardAllStarProbMod;
	if (racer->IsPlayerRacer())
	{
		chance = 1.0f;
	}
	const int awarded = power->CheckAwardAllStar(chance);
	if (awarded != 0)
	{
		m_allStarCooldown = m_Setup.m_awardAllStarCooldownTime;
	}
	return awarded;
}

// the weapon a pod gives the racer: the all star power instead (-1 and the message sent), the first
// place attack, else what the allocation tables say
int WeaponPodManager::GetNextWeaponForPlayer(Racer* racer, unsigned int& count)
{
	if (racer == 0)
	{
		return kWPN_MAX_TYPES;
	}
	if (racer->m_pRacerStats == 0 || (racer->m_statusController.m_activeStatusMask & (status_Ghost | status_GameModeFlag)) == 0)
	{
		if (CheckAwardAllStar(racer))
		{
			racer->SendNetMessage_EnableAllStar();
			return -1;
		}
		if (CheckAwardFirstPlaceAttack(racer))
		{
			return kWPN_1ST_PLACE_ATTACK_PROJECTILE;
		}
		const int weapon = m_itemAllocation.GetWeaponForPlayer(racer, count);
		if (weapon != -1)
		{
			return weapon;
		}
	}
	return -1;
}

SE_RTTI* WeaponPodManager::GetSE_RTTI() const
{
	return &WeaponPodManager::m_SE_RTTI;
}

SE_RTTI* WeaponPodManager::GetSE_RTTIPtr() const
{
	return &WeaponPodManager::m_SE_RTTI;
}

void WeaponPodManager::OnClose()
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void WeaponPodManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

// 0x0066F540 folded on PC with CameoObjectManager::OnReset
int WeaponPodManager::OnReset()
{
	return SeManagerBase::OnReset();
}

// 0x0066F550 folded on PC with CameoObjectManager::OnDump
int WeaponPodManager::OnDump()
{
	return SeManagerBase::OnDump();
}
