// OnCollision turns the hash of what the racer hit into the weapon it gets (a weapon type
// number): most hashes are fixed weapons, -1 means none, and three hashes (the plain pods) draw
// the next weapon for the player from the weapon pod manager if the racer's inventory allows a
// pickup. Hashes that are not in the table leave the output unchanged.
// Identifiers that are not from the matched symbols are
// descriptive guesses: kCollision_* (the hashes' names are not known),
// ::ServiceHash_INVENTORY, ::ServiceHash_WEAPONPODMAGNET, kMsg_* and the local names. The comparison
// against "specialsticker" in OnCollect (of the behaviour's tag, "NoTag" if none) has its result
// discarded, as written here. GetNextWeaponForPlayer is called as written here.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/RacingGame/Message.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "PickupBehaviour_WeaponPod.h"
#include "Libraries/Race/Source/RacingGame/WeaponPodMagnet.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "WeaponPodManager.h"
#include <string.h>
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace SMS { class MsgParam; }

namespace
{
	const unsigned int kSpecialWeapon = ::kWPN_PURSUIT;

	// two pod kinds whose names are not found. Guessed: the names (what they give).
	enum
	{
		kPodHash_NoWeapon = 0x54D8412F,
		kPodHash_RcHomingMissile = 0x63E899BF
	};
	const unsigned int kNoWeapon = 0xFFFFFFFF;

	const char kHighlightParticleName[] = "SeDefinitionParticleSystem_PickupLight_01";    // 0x00AAA128
}

char* PickupBehaviour_WeaponPod::GetIdleAnimName() const
{
	return "se_anim_stream_pickupred|idle01";
}

char* PickupBehaviour_WeaponPod::GetHitAnimName() const
{
	return "se_anim_stream_pickupred|hit01";
}

void PickupBehaviour_WeaponPod::OnCollision(Racer& racer, unsigned int hash, unsigned int& weapon, unsigned int& extra)
{
	switch (hash)
	{
	case HASH_WeaponPod_Torpedo: weapon = ::kWPN_TORPEDO; return;
	case HASH_WeaponPod_Firework: weapon = ::kWPN_FIREWORK; return;
	case HASH_WeaponPod_Empty: weapon = kNoWeapon; return;
	case HASH_WeaponPod_ArenaTorpedo: weapon = ::kWPN_ARENA_TORPEDO; return;
	case HASH_WeaponPod_Flippy: weapon = ::kWPN_FLIPPY; return;
	case HASH_WeaponPod_Boost: weapon = ::kWPN_BOOST; return;
	case HASH_WeaponPod_WaterBoost: weapon = ::kWPN_BOOST; return;
	case HASH_WeaponPod_HomingBolt: weapon = ::kWPN_AIR_HOMINGBOLT; return;
	case HASH_WeaponPod_Shield: weapon = ::kWPN_SHIELD; return;
	case HASH_WeaponPod_Blast: weapon = ::kWPN_BLAST; return;
	case HASH_WeaponPod_FirstPlaceAttack: weapon = ::kWPN_1ST_PLACE_ATTACK_PROJECTILE; return;
	case HASH_WeaponPod_AirIceCannon: weapon = ::kWPN_AIR_ICE_CANNON; return;
	case kPodHash_NoWeapon: weapon = kNoWeapon; return;
	case HASH_WeaponPod_Time: weapon = ::kWPN_TIME; return;
	case kPodHash_RcHomingMissile: weapon = KWPN_RC_HOMING_MISSILE; return;
	case HASH_WeaponPod_ChargeLaser: weapon = ::kWPN_CHARGELASER; return;
	case HASH_WeaponPod_SuperGlove: weapon = ::kWPN_SUPER_GLOVE; return;
	case HASH_WeaponPod_AirMine: weapon = ::kWPN_MINE; return;
	case HASH_WeaponPod_ArenaNonHomingRocket: weapon = ::kWPN_ARENA_NON_HOMING_ROCKET; return;
	case HASH_WeaponPod_NonHomingRocket: weapon = ::kWPN_NON_HOMING_ROCKET; return;
	case HASH_WeaponPod_WavePush: weapon = ::kWPN_WATER_WAVEPUSH; return;
	case HASH_WeaponPod_ArenaRocket: weapon = ::kWPN_ARENA_ROCKET; return;
	case HASH_WeaponPod_Mine: weapon = ::kWPN_MINE; return;
	case HASH_WeaponPod_Warp: weapon = ::kWPN_WARP; return;
	case HASH_WeaponPod_Pursuit: weapon = kSpecialWeapon; return;
	case HASH_WeaponPod_Rocket: weapon = ::kWPN_ROCKET; return;
	case HASH_WeaponPod_AllStar: weapon = ::kWPN_ALLSTAR; return;
	case HASH_WeaponPod_WaterIceCannon: weapon = ::kWPN_WATER_ICE_CANNON; return;
	case HASH_WeaponPod_MachineGun: weapon = ::kWPN_AIR_MACHINEGUN; return;
	case HASH_WeaponPod_WaterMine: weapon = ::kWPN_MINE; return;
	case HASH_WeaponPod_ShowBoat: weapon = ::kWPN_SHOWBOAT; return;

		// the plain pods: the next weapon for this player, if the inventory takes one
	case HASH_WeaponPod_Attack:
	case HASH_WeaponPod_Defence:
	case HASH_WeaponPod_DefaultRandom:
	{
		Inventory* const inventory = static_cast<Inventory*>(racer.m_services.GetService(ServiceHash_INVENTORY));
		if (inventory != 0 && inventory->AllowPickup())
		{
			weapon = static_cast<unsigned int>(WeaponPodManager::ms_pSE_RTTI_SINGLETON->GetNextWeaponForPlayer(&racer, extra));
			return;
		}
		weapon = kNoWeapon;
		return;
	}

	default:
		return;
	}
}

void PickupBehaviour_WeaponPod::OnCollect(Racer& racer, unsigned int weapon, unsigned int count, unsigned int super)
{
	Inventory* const inventory = static_cast<Inventory*>(racer.m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}

	TriggerPickupEffect(racer, GameEffectHash_PICKUP_01);

	if (inventory->m_hudEnabled == 0)
	{
		return;
	}

	if (!inventory->HasEmptySlot(static_cast<WeaponType>(weapon)))
	{
		if (super == 0 || weapon == kSpecialWeapon || inventory->IsWeaponReplaceableBySuperPickup() == 0)
		{
			return;
		}
		inventory->RemoveWeapon(0);
	}

	Message* const message = ::MessageManager::Send(MSG_WEAPON_PICKUP, 0, inventory, 0, 1);
	if (message == 0)
	{
		return;
	}

	message->m_payload[0] = weapon;
	message->m_payload[1] = count;
	message->m_payload[2] = super;

	unsigned int scoringParams[2];
	scoringParams[0] = weapon;

	const char* tag = m_pPod->m_pTag;
	if (tag == 0)
	{
		tag = "NoTag";
	}
	scoringParams[1] = strcmp(tag, "specialsticker") == 0;

	if (super != 0 && weapon != kSpecialWeapon)
	{
		racer.HandleScoringMessage(HASH_Score_SuperPickup, reinterpret_cast<const SMS::MsgParam*>(scoringParams), 2);
	}
	else
	{
		racer.HandleScoringMessage(HASH_Score_WeaponPickup, reinterpret_cast<const SMS::MsgParam*>(scoringParams), 2);
	}
}

void PickupBehaviour_WeaponPod::SetMagnetDone(Racer& racer)
{
	::PickupMagnet* const magnet = static_cast<::PickupMagnet*>(racer.m_services.GetService(ServiceHash_WEAPONPODMAGNET));
	if (magnet != 0)
	{
		magnet->SetDone();
	}
}

// FNV-1 hash of the particle system's name, computed at run time over its 41 characters
unsigned int PickupBehaviour_WeaponPod::GetHighlightParticleHash()
{
	return SlStringIdHash<sizeof(kHighlightParticleName)>::Calc(kHighlightParticleName, kFnvOffsetBasis);
}
