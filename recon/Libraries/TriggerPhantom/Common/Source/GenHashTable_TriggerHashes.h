#pragma once
// The trigger phantom messages and the game names the trigger phantoms test: each HASH_<name> =
// SumoHash("<name>"), the names being exe strings.
// The names Race uses too are defined again in Race's GenHashTable_GameHashes.h.
//
// Guessed: the file name, enumerators (like the GenHashTable_* tables), the enum unnamed.
enum : unsigned int
{
	HASH_AiGenericTarget = 0x94539E55,
	HASH_AiObstacle = 0xBCE893E4,
	HASH_AirBoost = 0x0B46508D,
	HASH_BattleRace = 0xE64B5DD8,
	HASH_BoatBoostGate = 0x0778A188,
	HASH_BoostPad = 0x86434E31,
	HASH_Cameo_EnableSplineMovement = 0xFD9B771F,
	HASH_CameraShake = 0x7D45E56E,
	HASH_CollectAnObject = 0x5D82D012,
	HASH_DisableForRacerViewport = 0x034E686A,
	HASH_DisableNode = 0xFDC47995,
	HASH_DisableRacingLines = 0x12F11569,
	HASH_DisableRacingLinesPermanently = 0x377E85DC,
	HASH_DisableTag = 0xE978AB3C,
	HASH_DropAnObject = 0xECE25448,
	HASH_EnableForRacerViewport = 0x636ADE0C,
	HASH_EnableNode = 0xAD80138C,
	HASH_EnableRacingLines = 0x699A67FA,
	HASH_EnableRacingLinesPermanently = 0x984BDE73,
	HASH_EnableTag = 0x22A5FA8A,
	HASH_Explosion = 0x3FCC4BD2,
	HASH_FadeAudio = 0xA3EB7BC1,
	HASH_FillWater = 0xF285D26C,
	HASH_ForceLap1 = 0x903430FC,
	HASH_ForceLap2 = 0x7BEED6A6,
	HASH_ForceLap3 = 0x63CBEDA9,
	HASH_ForceTransformCar = 0xED106203,
	HASH_ForceTriggerPhantom = 0xF07ABD6E,
	HASH_HideNode = 0x2A4C5BFB,
	HASH_LandPlane = 0x9023981D,
	HASH_MineExplosionFX = 0x7460D7E1,
	HASH_NightsRing = 0x76E570E5,
	HASH_NightsRingFinal = 0x12A0E0E2,
	HASH_PlayAnimationLink = 0x5BD05A14,
	HASH_PlayAudio = 0x68DD41FE,
	HASH_Respot = 0xA31849B7,
	HASH_ScreenSplash = 0xE83AF212,
	HASH_SecondaryWeaponEffect = 0xA4300CF0,
	HASH_ShowNode = 0x1BFBF9D9,
	HASH_SlowdownShunt = 0xD67DB283,
	HASH_SlowdownShuntLight = 0xAD822A87,
	HASH_SpinOut = 0xB7A447EB,
	HASH_SpinOutHeavy = 0x33E4A82A,
	HASH_Squash = 0x594E2BCF,
	HASH_SquashHeavy = 0xAB54861A,
	HASH_SwitchToBoatRoute = 0x293A896F,
	HASH_SwitchToCarRoute = 0x4DA204CF,
	HASH_SwitchToExclusiveBoatRoute = 0xDEB81552,
	HASH_SwitchToExclusiveCarRoute = 0x47915D0A,
	HASH_SwitchToExclusivePlaneRoute = 0x6D09E0F0,
	HASH_SwitchToOpenRoute = 0xD2A6DD2E,
	HASH_SwitchToPlaneRoute = 0xE496D934,
	HASH_TargetSmash = 0xC17A3014,
	HASH_Teleport = 0x40A075DE,
	HASH_TimedTeleport = 0x3B42E095,
	HASH_TransformBoat = 0x0C859083,
	HASH_TransformBoatPrompt = 0x310E7697,
	HASH_TransformCar = 0xCDD05E8C,
	HASH_TransformCarPrompt = 0x351E1018,
	HASH_TransformPlane = 0x07142309,
	HASH_TransformPlanePrompt = 0x655CDF51,
	HASH_TransformRespot = 0x85EC5AD7,
	HASH_TriggerLightSet1 = 0x135DF1CE,
	HASH_TriggerLightSet2 = 0xA5012F2D,
	HASH_TriggerLightSet3 = 0x8903D9EC,
	HASH_TriggerNode = 0x13A1EEAF,
	HASH_TriggerParticleLink = 0xD44C8E1F,

	// The audio swoosh trigger messages (GameAudioManager maps each to its swoosh kind): each HASH_<name> =
	// SumoHash("<name>"), the names being exe strings.
	//
	// Guessed: the file name, enumerators (like the GenHashTable_* tables).
	HASH_AudioSwoosh_EnterTunnel = 0x1F4952AC,
	HASH_AudioSwoosh_ExitTunnel = 0xB0A53070,
	HASH_AudioSwoosh_LargeObject_Center = 0xAB734197,
	HASH_AudioSwoosh_LargeObject_Pan = 0x47369D87,
	HASH_AudioSwoosh_MediumObject_Center = 0x1252C52C,
	HASH_AudioSwoosh_MediumObject_Pan = 0xA9D1A11E,
	HASH_AudioSwoosh_SmallObject_Center = 0x00EBC012,
	HASH_AudioSwoosh_SmallObject_Pan = 0x970AA239,

	// The trigger phantom messages whose strings are not found (TriggerPhantomNode's message table). Guessed: the
	// names (the Electrify_* pair from the table's labels, which do not hash to the values).
	kTrig_Electrify_HeavySlowdown = 0x0483D7C6,
	kTrig_Electrify_LightSlowdown = 0x492E28C6
};
