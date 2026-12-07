#pragma once
// Types.h: include
// Hand-written. The racer services' ids (ServiceList::GetService / ActivateService / DeactivateService,
// ServiceFactory::Create): the game Hash (SumoHash) of the name the service is created by
// (ServiceList::CreateService(const char*, ...)). The names are the image's strings with that hash
//, except RACERAIRSHIELD, TARGETING, NIGHTSRINGSSERVICE, TARGETING_AIR and
// WEAPONICONSERVICE (their class names) and EFFECT_WARP / _WAVEPUSH / _CHARGELASER (weapon names), found by
// hashing guesses. The class is the one ServiceFactory::Create makes for the id.
//
// Known: the values, the names. Assumed: the enum name and the ServiceHash_ prefix.
enum ServiceHash
{
	ServiceHash_EFFECT_1STPLACEATTACK = 0x01A3B9B7,  // WeaponEffect_1stPlaceAttack
	ServiceHash_RACERCARRIEDOBJECT = 0x07D6AE53,  // RacerCarriedObject
	ServiceHash_DRIFTBOOSTSERVICE = 0x0C86EB0B,  // DriftBoostService
	ServiceHash_WEAPONPODMAGNET = 0x0DA7131D,  // WeaponPodMagnet
	ServiceHash_EFFECT_HOMINGMISSILE = 0x0F9D846A,  // WeaponEffect_HomingMissile
	ServiceHash_RACERAIRSHIELD = 0x1072A841,  // RacerAirShield (name not in the image)
	ServiceHash_RACENETREPLAY = 0x10CFD81B,  // RacerNetReplayService
	ServiceHash_TARGETING = 0x1606854C,  // TargetingSystem (name not in the image)
	ServiceHash_BOOSTSERVICE = 0x16CF11EA,  // BoostService
	ServiceHash_EFFECT_ICECANNON = 0x1EC5DD59,  // WeaponEffect_IceCannon
	ServiceHash_TRANSFORMBUTTON = 0x21FB2AA1,  // TransformButton
	ServiceHash_NIGHTSRINGSSERVICE = 0x2C3281C9,  // NightsRingsService (name not in the image)
	ServiceHash_WARNINGINDICATOR = 0x3276E890,  // WarningIndicatorService
	ServiceHash_ALLSTARCOINMAGNET = 0x36CBC612,  // AllStarCoinMagnet
	ServiceHash_RACERNAVMARKER = 0x3D673CD1,  // RacerNavMarker
	ServiceHash_EFFECT_UFO = 0x4BF957C8,  // WeaponEffect_UFO
	ServiceHash_RACERTRANSFORMSERVICE = 0x4CA0745A,  // RacerTransformService
	ServiceHash_RACERLIVES = 0x57880208,  // RacerLives
	ServiceHash_EFFECT_SLOWDOWNSHUNT = 0x5AFAA828,  // WeaponEffect_SlowdownShunt
	ServiceHash_NOVICEPILOTDETECTOR = 0x5DBA16EA,  // NovicePilotDetector
	ServiceHash_TARGETING_AIR = 0x613216A7,  // TargetingAir (name not in the image)
	ServiceHash_RACERSLOWDOWNSERVICE = 0x634949A7,  // RacerSlowdownService
	ServiceHash_EFFECT_BLAST = 0x6598731E,  // WeaponEffect_Blast
	ServiceHash_EFFECT_STUN = 0x6914E93D,  // WeaponEffect_Stun
	ServiceHash_EFFECT_SPINOUT = 0x75B29DE3,  // WeaponEffect_SpinOut
	ServiceHash_RACERCOLLISIONSPHERE = 0x7C0B0EED,  // RacerCollisionSphere
	ServiceHash_EFFECT_EXPLOSION = 0x83E3AC79,  // WeaponEffect_Explosion
	ServiceHash_RACERANIMATION = 0x83F24C56,  // RacerAnimation
	ServiceHash_MOTIONFX_RUMBLE = 0x8668D42D,  // MotionFXRumble
	ServiceHash_INVENTORY = 0x936BFD9D,  // Inventory
	ServiceHash_RACEREFFECTS = 0x9399E88E,  // RacerEffects
	ServiceHash_SCORINGMOVESERVICE = 0xA3488136,  // ScoringMoveService
	ServiceHash_RACERAUDIO = 0xA9C60B72,  // RacerAudio
	ServiceHash_RACER_REACTIONS = 0xAA18DF7F,  // RacerReactionService
	ServiceHash_SPECTRESERVICE = 0xAEA26CD4,  // SpectreService
	ServiceHash_RACERMARKERSERVICE = 0xAF1D9930,  // RacerMarkers::RacerMarkerService
	ServiceHash_EFFECT_SQUASH = 0xB13DBE12,  // WeaponEffect_Squash
	ServiceHash_ALLSTARPOWER = 0xB2561018,  // AllStar::RacerAllStarPower
	ServiceHash_RACERHANDOFGOD = 0xB3664617,  // RacerHandOfGod
	ServiceHash_RACERNETWORK = 0xB8A92441,  // RacerNetworkService
	ServiceHash_RACERSTUNT = 0xBAE03249,  // RacerStunt
	ServiceHash_WEAPONICONSERVICE = 0xC4F3CF52,  // WeaponIconService (name not in the image)
	ServiceHash_RACERMODS = 0xCAAF9B9C,  // RacerModService
	ServiceHash_VEHICLESCALINGSERVICE = 0xEA7ED0C0,  // VehicleScalingService
	ServiceHash_EFFECT_FLIPPY = 0xEEDD8502,  // WeaponEffect_Flippy
	ServiceHash_RACERGHOST = 0xF2065A8B,  // RacerGhost
	ServiceHash_EFFECT_WARP = 0x217987D4,  // no ServiceFactory case; WeaponObject::GetWeaponEffectHash (name not in the image)
	ServiceHash_EFFECT_WAVEPUSH = 0xFABE1101,  // no ServiceFactory case; WeaponObject::GetWeaponEffectHash (name not in the image)
	ServiceHash_EFFECT_CHARGELASER = 0x02DFCDF9,  // no ServiceFactory case; WeaponObject::GetWeaponEffectHash (name not in the image)
};
