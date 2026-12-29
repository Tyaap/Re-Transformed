// The racer services by type hash: each is a new object of its class (16 byte aligned from the
// global allocator; the stun effect through the allocator directly) and is flagged as created by
// the factory (bit 3). The 1st place attack and homing missile effects have no constructor
// of their own (their weapon effect base with the effect hash).
// An unknown hash gives no service.
#include "RacerAllStarPower.h"
#include "BoostService.h"
#include "DriftBoostService.h"
#include "Inventory.h"
#include "MotionFXRumble.h"
#include "NightsRingsService.h"
#include "NovicePilotDetector.h"
#include "RacerAirShield.h"
#include "Libraries/Race/Source/RacingGame/RacerAnimation.h"
#include "RacerAudio.h"
#include "Libraries/Race/Source/RacingGame/RacerCarriedObject.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionSphere.h"
#include "RacerEffects.h"
#include "Libraries/Race/Source/RacingGame/RacerGhost.h"
#include "Libraries/Race/Source/RacingGame/RacerHandOfGod.h"
#include "Libraries/Race/Source/RacingGame/RacerLives.h"
#include "RacerMods.h"
#include "Libraries/Race/Source/RacingGame/RacerNavMarker.h"
#include "RacerNetReplayService.h"
#include "RacerNetworkService.h"
#include "Libraries/Race/Source/RacingGame/RacerReactions.h"
#include "RacerSlowdownService.h"
#include "RacerStunt.h"
#include "Libraries/Race/Source/RacingGame/RacerTransformService.h"
#include "Libraries/Race/Source/RacingGame/ScoringMoveService.h"
#include "ServiceBase.h"
#include "ServiceFactory.h"
#include "Libraries/Race/Source/RacingGame/SpectreService.h"
#include "TargetingAir.h"
#include "Libraries/Race/Source/RacingGame/TargetingSystem.h"
#include "TransformButton.h"
#include "VehicleScalingService.h"
#include "Libraries/Race/Source/RacingGame/WarningIndicatorService.h"
#include "WeaponEffect_1stPlaceAttack.h"
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Blast.h"
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Explosion.h"
#include "WeaponEffect_Flippy.h"
#include "WeaponEffect_HomingMissile.h"
#include "WeaponEffect_IceCannon.h"
#include "WeaponEffect_SlowdownShunt.h"
#include "WeaponEffect_SpinOut.h"
#include "WeaponEffect_Squash.h"
#include "WeaponEffect_Stun.h"
#include "WeaponEffect_UFO.h"
#include "WeaponIconService.h"
#include "Libraries/Race/Source/RacingGame/WeaponPodMagnet.h"
#include "SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include "GenHashTable_ServiceHashes.h"
#include "VehicleAudioTweaks.h"
#include <new>

ServiceBase* ServiceFactory::Create(unsigned int type, void*)
{
	ServiceBase* service = 0;
	switch (type)
	{
	case ServiceHash_EFFECT_1STPLACEATTACK:
		service = new (kMemAlloc, 16) WeaponEffect_1stPlaceAttack();
		break;
	case ServiceHash_RACERCARRIEDOBJECT:
		service = new (kMemAlloc, 16) RacerCarriedObject();
		break;
	case ServiceHash_DRIFTBOOSTSERVICE:
		service = new (kMemAlloc, 16) DriftBoostService();
		break;
	case ServiceHash_WEAPONPODMAGNET:
		service = new (kMemAlloc, 16) WeaponPodMagnet();
		break;
	case ServiceHash_EFFECT_HOMINGMISSILE:
		service = new (kMemAlloc, 16) WeaponEffect_HomingMissile();
		break;
	case ServiceHash_RACERAIRSHIELD:
		service = new (kMemAlloc, 16) RacerAirShield();
		break;
	case ServiceHash_RACENETREPLAY:
		service = new (kMemAlloc, 16) RacerNetReplayService();
		break;
	case ServiceHash_TARGETING:
		service = new (kMemAlloc, 16) TargetingSystem();
		break;
	case ServiceHash_BOOSTSERVICE:
		service = new (kMemAlloc, 16) BoostService();
		break;
	case ServiceHash_EFFECT_ICECANNON:
		service = new (kMemAlloc, 16) WeaponEffect_IceCannon();
		break;
	case ServiceHash_TRANSFORMBUTTON:
		service = new (kMemAlloc, 16) TransformButton();
		break;
	case ServiceHash_NIGHTSRINGSSERVICE:
		service = new (kMemAlloc, 16) NightsRingsService();
		break;
	case ServiceHash_WARNINGINDICATOR:
		service = new (kMemAlloc, 16) WarningIndicatorService();
		break;
	case ServiceHash_ALLSTARCOINMAGNET:
		service = new (kMemAlloc, 16) AllStarCoinMagnet();
		break;
	case ServiceHash_RACERNAVMARKER:
		service = new (kMemAlloc, 16) RacerNavMarker();
		break;
	case ServiceHash_EFFECT_UFO:
		service = new (kMemAlloc, 16) WeaponEffect_UFO();
		break;
	case ServiceHash_RACERTRANSFORMSERVICE:
		service = new (kMemAlloc, 16) RacerTransformService();
		break;
	case ServiceHash_RACERLIVES:
		service = new (kMemAlloc, 16) RacerLives();
		break;
	case ServiceHash_EFFECT_SLOWDOWNSHUNT:
		service = new (kMemAlloc, 16) WeaponEffect_SlowdownShunt();
		break;
	case ServiceHash_NOVICEPILOTDETECTOR:
		service = new (kMemAlloc, 16) NovicePilotDetector();
		break;
	case ServiceHash_TARGETING_AIR:
		service = new (kMemAlloc, 16) TargetingAir();
		break;
	case ServiceHash_RACERSLOWDOWNSERVICE:
		service = new (kMemAlloc, 16) RacerSlowdownService();
		break;
	case ServiceHash_EFFECT_BLAST:
		service = new (kMemAlloc, 16) WeaponEffect_Blast();
		break;
	case ServiceHash_EFFECT_STUN:
		service = new (16) WeaponEffect_Stun();
		break;
	case ServiceHash_EFFECT_SPINOUT:
		service = new (kMemAlloc, 16) WeaponEffect_SpinOut();
		break;
	case ServiceHash_RACERCOLLISIONSPHERE:
		service = new (kMemAlloc, 16) RacerCollisionSphere();
		break;
	case ServiceHash_EFFECT_EXPLOSION:
		service = new (kMemAlloc, 16) WeaponEffect_Explosion();
		break;
	case ServiceHash_RACERANIMATION:
		service = new (kMemAlloc, 16) RacerAnimation();
		break;
	case ServiceHash_MOTIONFX_RUMBLE:
		service = new (kMemAlloc, 16) MotionFXRumble();
		break;
	case ServiceHash_INVENTORY:
		service = new (kMemAlloc, 16) Inventory();
		break;
	case ServiceHash_RACEREFFECTS:
		service = new (kMemAlloc, 16) RacerEffects();
		break;
	case ServiceHash_SCORINGMOVESERVICE:
		service = new (kMemAlloc, 16) ScoringMoveService();
		break;
	case ServiceHash_RACERAUDIO:
		service = new (kMemAlloc, 16) RacerAudio();
		break;
	case ServiceHash_RACER_REACTIONS:
		service = new (kMemAlloc, 16) RacerReactionService();
		break;
	case ServiceHash_SPECTRESERVICE:
		service = new (kMemAlloc, 16) SpectreService();
		break;
	case ServiceHash_RACERMARKERSERVICE:
		service = new (16) RacerMarkers::RacerMarkerService();
		break;
	case ServiceHash_EFFECT_SQUASH:
		service = new (kMemAlloc, 16) WeaponEffect_Squash();
		break;
	case ServiceHash_ALLSTARPOWER:
		service = new (kMemAlloc, 16) AllStar::RacerAllStarPower();
		break;
	case ServiceHash_RACERHANDOFGOD:
		service = new (kMemAlloc, 16) RacerHandOfGod();
		break;
	case ServiceHash_RACERNETWORK:
		service = new (kMemAlloc, 16) RacerNetworkService();
		break;
	case ServiceHash_RACERSTUNT:
		service = new (kMemAlloc, 16) RacerStunt();
		break;
	case ServiceHash_WEAPONICONSERVICE:
		service = new (kMemAlloc, 16) WeaponIconService();
		break;
	case ServiceHash_RACERMODS:
		service = new (kMemAlloc, 16) RacerModService();
		break;
	case ServiceHash_VEHICLESCALINGSERVICE:
		service = new (kMemAlloc, 16) VehicleScalingService();
		break;
	case ServiceHash_EFFECT_FLIPPY:
		service = new (kMemAlloc, 16) WeaponEffect_Flippy();
		break;
	case ServiceHash_RACERGHOST:
		service = new (kMemAlloc, 16) RacerGhost();
		break;
	}
	if (service != 0)  // not in the original: the test
	{
		service->m_mask |= MessageReceiver::kGroup_Services;  // the services' broadcast group
	}
	return service;
}

// 0x008B6520 folded into WeaponEffect_SpinOut::FilterAccn on PC (identical code)
float WeaponEffect_Explosion::FilterAccn(float value)
{
	if (m_effectEnabled != 0)
	{
		return 0.0f;
	}
	return value;
}
