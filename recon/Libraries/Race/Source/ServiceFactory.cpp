// The racer services by type hash: each is a new object of its class (16 byte aligned from the
// global allocator; the stun effect through the allocator directly) and is flagged as created by
// the factory (bit 3). The 1st place attack and homing missile effects have no constructor
// of their own (their weapon effect base with the effect hash and their vtable).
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
#include "Libraries/Race/Source/RacerMods.h"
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
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include <new>
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

ServiceBase* ServiceFactory::Create(unsigned int type, void*)
{
	ServiceBase* service = 0;
	switch (type)
	{
	case ServiceHash_EFFECT_1STPLACEATTACK:
		service = new (kMemAlloc, 0x10) WeaponEffect_1stPlaceAttack();
		break;
	case ServiceHash_RACERCARRIEDOBJECT:
		service = new (kMemAlloc, 0x10) RacerCarriedObject();
		break;
	case ServiceHash_DRIFTBOOSTSERVICE:
		service = new (kMemAlloc, 0x10) DriftBoostService();
		break;
	case ServiceHash_WEAPONPODMAGNET:
		service = new (kMemAlloc, 0x10) WeaponPodMagnet();
		break;
	case ServiceHash_EFFECT_HOMINGMISSILE:
		service = new (kMemAlloc, 0x10) WeaponEffect_HomingMissile();
		break;
	case ServiceHash_RACERAIRSHIELD:
		service = new (kMemAlloc, 0x10) RacerAirShield();
		break;
	case ServiceHash_RACENETREPLAY:
		service = new (kMemAlloc, 0x10) RacerNetReplayService();
		break;
	case ServiceHash_TARGETING:
		service = new (kMemAlloc, 0x10) TargetingSystem();
		break;
	case ServiceHash_BOOSTSERVICE:
		service = new (kMemAlloc, 0x10) BoostService();
		break;
	case ServiceHash_EFFECT_ICECANNON:
		service = new (kMemAlloc, 0x10) WeaponEffect_IceCannon();
		break;
	case ServiceHash_TRANSFORMBUTTON:
		service = new (kMemAlloc, 0x10) TransformButton();
		break;
	case ServiceHash_NIGHTSRINGSSERVICE:
		service = new (kMemAlloc, 0x10) NightsRingsService();
		break;
	case ServiceHash_WARNINGINDICATOR:
		service = new (kMemAlloc, 0x10) WarningIndicatorService();
		break;
	case ServiceHash_ALLSTARCOINMAGNET:
		service = new (kMemAlloc, 0x10) AllStarCoinMagnet();
		break;
	case ServiceHash_RACERNAVMARKER:
		service = new (kMemAlloc, 0x10) RacerNavMarker();
		break;
	case ServiceHash_EFFECT_UFO:
		service = new (kMemAlloc, 0x10) WeaponEffect_UFO();
		break;
	case ServiceHash_RACERTRANSFORMSERVICE:
		service = new (kMemAlloc, 0x10) RacerTransformService();
		break;
	case ServiceHash_RACERLIVES:
		service = new (kMemAlloc, 0x10) RacerLives();
		break;
	case ServiceHash_EFFECT_SLOWDOWNSHUNT:
		service = new (kMemAlloc, 0x10) WeaponEffect_SlowdownShunt();
		break;
	case ServiceHash_NOVICEPILOTDETECTOR:
		service = new (kMemAlloc, 0x10) NovicePilotDetector();
		break;
	case ServiceHash_TARGETING_AIR:
		service = new (kMemAlloc, 0x10) TargetingAir();
		break;
	case ServiceHash_RACERSLOWDOWNSERVICE:
		service = new (kMemAlloc, 0x10) RacerSlowdownService();
		break;
	case ServiceHash_EFFECT_BLAST:
		service = new (kMemAlloc, 0x10) WeaponEffect_Blast();
		break;
	case ServiceHash_EFFECT_STUN:
		service = new (0x10) WeaponEffect_Stun();
		break;
	case ServiceHash_EFFECT_SPINOUT:
		service = new (kMemAlloc, 0x10) WeaponEffect_SpinOut();
		break;
	case ServiceHash_RACERCOLLISIONSPHERE:
		service = new (kMemAlloc, 0x10) RacerCollisionSphere();
		break;
	case ServiceHash_EFFECT_EXPLOSION:
		service = new (kMemAlloc, 0x10) WeaponEffect_Explosion();
		break;
	case ServiceHash_RACERANIMATION:
		service = new (kMemAlloc, 0x10) RacerAnimation();
		break;
	case ServiceHash_MOTIONFX_RUMBLE:
		service = new (kMemAlloc, 0x10) MotionFXRumble();
		break;
	case ServiceHash_INVENTORY:
		service = new (kMemAlloc, 0x10) Inventory();
		break;
	case ServiceHash_RACEREFFECTS:
		service = new (kMemAlloc, 0x10) RacerEffects();
		break;
	case ServiceHash_SCORINGMOVESERVICE:
		service = new (kMemAlloc, 0x10) ScoringMoveService();
		break;
	case ServiceHash_RACERAUDIO:
		service = new (kMemAlloc, 0x10) RacerAudio();
		break;
	case ServiceHash_RACER_REACTIONS:
		service = new (kMemAlloc, 0x10) RacerReactionService();
		break;
	case ServiceHash_SPECTRESERVICE:
		service = new (kMemAlloc, 0x10) SpectreService();
		break;
	case ServiceHash_RACERMARKERSERVICE:
		service = new (0x10) RacerMarkers::RacerMarkerService();
		break;
	case ServiceHash_EFFECT_SQUASH:
		service = new (kMemAlloc, 0x10) WeaponEffect_Squash();
		break;
	case ServiceHash_ALLSTARPOWER:
		service = new (kMemAlloc, 0x10) AllStar::RacerAllStarPower();
		break;
	case ServiceHash_RACERHANDOFGOD:
		service = new (kMemAlloc, 0x10) RacerHandOfGod();
		break;
	case ServiceHash_RACERNETWORK:
		service = new (kMemAlloc, 0x10) RacerNetworkService();
		break;
	case ServiceHash_RACERSTUNT:
		service = new (kMemAlloc, 0x10) RacerStunt();
		break;
	case ServiceHash_WEAPONICONSERVICE:
		service = new (kMemAlloc, 0x10) WeaponIconService();
		break;
	case ServiceHash_RACERMODS:
		service = new (kMemAlloc, 0x10) RacerModService();
		break;
	case ServiceHash_VEHICLESCALINGSERVICE:
		service = new (kMemAlloc, 0x10) VehicleScalingService();
		break;
	case ServiceHash_EFFECT_FLIPPY:
		service = new (kMemAlloc, 0x10) WeaponEffect_Flippy();
		break;
	case ServiceHash_RACERGHOST:
		service = new (kMemAlloc, 0x10) RacerGhost();
		break;
	}
	service->m_mask |= 8;                       // the services' broadcast group (no null check)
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
