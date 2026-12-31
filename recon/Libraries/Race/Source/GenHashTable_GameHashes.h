#pragma once
// The game name hashes: game strings, event types, race events, characters, tracks, unlocks and audio swooshes, one
// section each.
//
// Guessed: the file name and grouping (after the GenHashTable_<Name> tables).

// SumoHash values of game strings that have no table of their own (trigger phantom messages, race and front end events,
// audio liquid kinds, weapon names, ...): each HASH_<name> = SumoHash("<name>"), the names recovered by hashing the
// strings of the decrypted game data and the pack TOCs. Guessed: enumerators of one unnamed enum, like the other HASH_
// tables.
enum : unsigned int
{
	HASH_AirBoost = 0x0B46508D,
	HASH_ApprovalsViewer = 0x1D31179F,
	HASH_ASN_Liquid_Cheese = 0x534C4417,
	HASH_ASN_Liquid_Lava = 0x50273796,
	HASH_ASN_Liquid_Slime = 0x9F90F7EB,
	HASH_ASN_Liquid_Water = 0x5028EDC5,
	HASH_Blast = 0x5CDD80A5,
	HASH_BoatBoostGate = 0x0778A188,
	HASH_BoostPad = 0x86434E31,
	HASH_Cameo_EnableSplineMovement = 0xFD9B771F,
	HASH_CameraShake = 0x7D45E56E,
	HASH_CharSel_SelectCharacter = 0x515F0D29,
	HASH_Checkpoint = 0x68982E18,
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
	HASH_FinishLine = 0xD7AF438B,
	HASH_ForceLap1 = 0x903430FC,
	HASH_ForceLap2 = 0x7BEED6A6,
	HASH_ForceLap3 = 0x63CBEDA9,
	HASH_ForceTransformCar = 0xED106203,
	HASH_ForceTriggerPhantom = 0xF07ABD6E,
	HASH_HideNode = 0x2A4C5BFB,
	HASH_HomingMissile = 0x793B6718,
	HASH_Mine = 0xE1B857BB,
	HASH_MineExplosionFX = 0x7460D7E1,
	HASH_NightsRing = 0x76E570E5,
	HASH_NightsRingFinal = 0x12A0E0E2,
	HASH_PlayAnimationLink = 0x5BD05A14,
	HASH_PlayAudio = 0x68DD41FE,
	HASH_Respot = 0xA31849B7,
	HASH_Scene_Transition = 0x0AD9D3BF,
	HASH_Score_AllStarMedal = 0xFA419933,
	HASH_Score_Crashed = 0x4D007817,
	HASH_Score_DemoAllStar = 0x88796F51,
	HASH_Score_Overtake = 0x8483C94B,
	HASH_Score_StartDrift = 0xA69C4090,
	HASH_Score_Stunt = 0xB4839E85,
	HASH_Score_Warped = 0xA0BA1AB0,
	HASH_Score_WeaponFired = 0x53D1C446,
	HASH_Score_WeaponHitRacer = 0x41A87780,
	HASH_Score_WeaponHitWeapon = 0xAF261EC4,
	HASH_Score_WeaponPickup = 0x0DF66601,
	HASH_ScreenSplash = 0xE83AF212,
	HASH_ShowNode = 0x1BFBF9D9,
	HASH_SlowdownShunt = 0xD67DB283,
	HASH_SlowdownShuntLight = 0xAD822A87,
	HASH_SpinOut = 0xB7A447EB,
	HASH_SpinOutHeavy = 0x33E4A82A,
	HASH_Squash = 0x594E2BCF,
	HASH_SquashHeavy = 0xAB54861A,
	HASH_Start_Game = 0xF7F1C8E0,
	HASH_StartRace = 0x8EC0DABB,
	HASH_SwitchToBoatRoute = 0x293A896F,
	HASH_SwitchToCarRoute = 0x4DA204CF,
	HASH_SwitchToExclusiveBoatRoute = 0xDEB81552,
	HASH_SwitchToExclusiveCarRoute = 0x47915D0A,
	HASH_SwitchToExclusivePlaneRoute = 0x6D09E0F0,
	HASH_SwitchToOpenRoute = 0xD2A6DD2E,
	HASH_SwitchToPlaneRoute = 0xE496D934,
	HASH_Teleport = 0x40A075DE,
	HASH_TimedTeleport = 0x3B42E095,
	HASH_TrackSel_SelectTrack = 0x24B1AFCA,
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
	HASH_WeaponPod_AllStarMedal = 0x54D8412F,
	// the scoring messages whose strings are not known. Guessed: the names, after
	// the move ScoringMoveService awards for each, or what the sender means by it
	HASH_Score_BattleHit = 0xAFAA6948,
	HASH_Score_BattleLastmanstanding = 0x85FE10EC,
	HASH_Score_BattleResurected = 0x76B0910B,
	HASH_Score_BattleTakedown = 0xD91EFF93,
	HASH_Score_BoatBoostGate = 0xE40D57D5,
	HASH_Score_BoostchallengeCheckpointPassed = 0x8C89E791,
	HASH_Score_CapturechaoDeliverchao = 0x1448D778,
	HASH_Score_CapturechaoDropchao = 0xBF38424C,
	HASH_Score_CapturechaoStealchao = 0x6FD9B166,
	HASH_Score_CrazycongaAwesomereturn = 0xC16F8644,
	HASH_Score_CrazycongaBreak = 0xBF10B251,
	HASH_Score_CrazycongaSteal = 0xC52FD580,
	HASH_Score_DriftEnd = 0x17E3A3FE,
	HASH_Score_DriftchallengeTimeBonus3 = 0x1FA6245A,
	HASH_Score_EndingBattleSolesurvivor = 0x6B93FF08,
	HASH_Score_EndingCaptruethechaoPerfectwin = 0x33655C48,
	HASH_Score_EndingCoopTeamwork = 0x843769CB,
	HASH_Score_EndingCrazycongaBestcombo = 0x3FAB2824,
	HASH_Score_EndingDiftchallengePerfectdrift = 0xE805EABB,
	HASH_Score_EndingGoldenaxeCaughtthemall = 0xC1F4DE08,
	HASH_Score_EndingGoldenaxeFirstescape = 0xBCBB19A0,
	HASH_Score_EndingGpSeriesleader = 0xD0685886,
	HASH_Score_EndingJetsettagEliminatebeat = 0x8EE8D8ED,
	HASH_Score_EndingJetsettagUntouchable = 0xFB596ED2,
	HASH_Score_EndingKnockoutCarriedbomb = 0x17B248D1,
	HASH_Score_EndingMonkeyballCaughtthemall = 0x89E0AB3C,
	HASH_Score_EndingMonkeyballSolesurvivor = 0xC0022203,
	HASH_Score_EndingPursuitTankbuster = 0x6FFDB8FF,
	HASH_Score_EndingShinobiMostcaptures = 0xB9CE8774,
	HASH_Score_EndingShinobiSolesurvivor = 0x57B72A36,
	HASH_Score_EndingSoaTopgun = 0xE7435FC9,
	HASH_Score_EndingSwagTopgun = 0x33F5BC57,
	HASH_Score_EndingTimeattackBeatghost = 0x08FFB554,
	HASH_Score_EndingTrafficattackUntouched = 0xD895C098,
	HASH_Score_EndingVersusPerfectwin = 0x28EFEAB2,
	HASH_Score_EndingWiiupursuitUntouched = 0x965A1609,
	HASH_Score_GoldenaxeCaptured = 0xE1048C7C,
	HASH_Score_GoldenaxeEscaped = 0xA13539DC,
	HASH_Score_GoldenaxeLastchickenstanding = 0x48843084,
	HASH_Score_JetsettagBeathit = 0x46548B54,
	HASH_Score_JetsettagDroppedcan = 0xA2F98874,
	HASH_Score_JetsettagGotcan = 0x4CFA20D5,
	HASH_Score_JetsettagTagged = 0xFE32E036,
	HASH_Score_KnockoutLatepass = 0xB43EFE72,
	HASH_Score_MonkeyballCrushed = 0x1C5F259C,
	HASH_Score_MonkeyballLastmanstanding = 0xDAF90014,
	HASH_Score_MonkeyballRestore = 0x2DABBDB9,
	HASH_Score_NearMissBoost1 = 0x53364243,
	HASH_Score_NearMissBoost2 = 0x63C87CF5,
	HASH_Score_NearMissBoost3 = 0x2F78BBB6,
	HASH_Score_Overtaken = 0xE5B6DB1D,
	HASH_Score_PlaneBoostRing = 0x60C107C7,
	HASH_Score_PowerupFlippySurvived = 0x93689A8D,
	HASH_Score_PursuitBreakthrough = 0x492C9E80,
	HASH_Score_PursuitHitbadnik = 0xF2F7D81C,
	HASH_Score_PursuitSurvivedwave = 0x2FC7E5BE,
	HASH_Score_RingraceCleared = 0x4516634E,
	HASH_Score_ShinobiConverted3 = 0xCEBD6FF5,
	HASH_Score_ShinobiLastmanstanding = 0x0720E48B,
	HASH_Score_SoaGunshipdown = 0xB0BA91BB,
	HASH_Score_SoaWaveclear = 0x3EF223BF,
	HASH_Score_SpecialStickerAwarded = 0xBFBEB588,
	HASH_Score_SuperPickup = 0x99615CEE,
	HASH_Score_SwagEnemydown = 0x06441C20,
	HASH_Score_SwagReturn = 0x57B95FE1,
	HASH_Score_SwagSaved = 0xCDDD9814,
	HASH_Score_SwagWaveclear = 0xEE26F213,
	HASH_Score_TechnicalBlocked = 0x64724772,
	HASH_Score_TechnicalCaughtWeapon = 0x4AF5A7A9,
	HASH_Score_TechnicalDrift1 = 0xCADFDE32,
	HASH_Score_TechnicalDrift2 = 0xE35408A6,
	HASH_Score_TechnicalDrift3 = 0xD17F6F7A,
	HASH_Score_TechnicalEvaded = 0x2D435F63,
	HASH_Score_TimeAdded = 0xBB6E3B23,
	HASH_Score_TrafficattackLinkbroken = 0x7CD91EA6,
	HASH_Score_VsBeatai = 0x2F098740,
	HASH_Score_VsDominated = 0xD6B7570A,
	HASH_Score_WiiupursuitEnemyhit = 0x35706DB8,

	// the trigger phantom messages whose strings are not found (Racer::OnMsg, WeaponEffect_Flippy::OnTriggerPhantomCollision).
	// Guessed: the names (the Electrify_* pair from the table's labels, which do not hash to the values).
	kTrig_SpinOutIfLanded = 0x1686FE19,
	kTrig_Electrify_LightSlowdown = 0x492E28C6,
	kTrig_Electrify_HeavySlowdown = 0x0483D7C6,
	kTrig_RaceEvent1 = 0x0F563C2F,

	// Game strings whose names are not found, given descriptive names from their use. These names do NOT hash to the
	// values: replace an entry with a HASH_ enumerator when its real name is found.
	//
	// Guessed: enumerators.
	DESC_Score_ExplosionTwoHits = 0x276CDF00, // scoring message: an explosion hit two racers
	DESC_Score_ExplosionOtherHits = 0xA67174BA, // scoring message: an explosion hit one or more than two racers
	DESC_WeaponName_AllStarMine = 0x66B96BA3,   // a weapon name the all-star weapon type maps to the mine

	// The event game-type hashes (the game type of an event; GetEventType maps each to its flag bit): each HASH_<name>
	// = SumoHash("<name>"). Names: exe strings and the Race_GameType* class names; HotLapWT is the World Tour hot lap.
	//
	// Guessed: enumerators.
	HASH_AllStarsMechanic = 0x3090325A,
	HASH_Barriers = 0x1BA42A41,
	HASH_BattleArena = 0x447473BC,
	HASH_BattleRace = 0xE64B5DD8,
	HASH_BillyHatcher = 0x6C185712,
	HASH_BoostChallenge = 0x3CBA89B4,
	HASH_BoostRace = 0x61FF5D42,
	HASH_CaptureTheChao = 0xCCB41574,
	HASH_CheckpointChallenge = 0xD7C48066,
	HASH_CrazyConga = 0xBADAB159,
	HASH_DeRez = 0x6D9C13C2,
	HASH_Destruction = 0xD552E743,
	HASH_DriftChallenge = 0xB06F818B,
	HASH_FreeDriveNoAI = 0x0243018E,
	HASH_GoldenAxe = 0xC80941F4,
	HASH_GrandPrixRace = 0x091F29F4,
	HASH_HotLap = 0x79E12D5C,
	HASH_HotLapWT = 0x77E95ADC,
	HASH_ItemCollect = 0x450FB4C7,
	HASH_JetSetTag = 0xC9AD6D26,
	HASH_Knockout = 0x83B1D3FB,
	HASH_Overtake = 0x9FBFB99B,
	HASH_OvertakeDestruction = 0xCAC26A98,
	HASH_Panza = 0x3F18B72B,
	HASH_Pursuit = 0xBC7C19CF,
	HASH_Race = 0x4AFC561D,
	HASH_RingRace = 0xAD538D8D,
	HASH_Shinobi = 0xA10A2D77,
	HASH_SingleRace = 0x5508FFC7,
	HASH_SingleRaceNoIntro = 0xE74AB3FF,
	HASH_SkiesOfArcadia = 0xF4BC22AC,
	HASH_Swag = 0x74E09814,
	HASH_TargetSmash = 0xC17A3014,
	HASH_Tilt = 0x85D3BBB9,
	HASH_TimeTrial = 0x34E63ED5,
	HASH_Versus = 0xEC587062,
	HASH_WiiUPursuit = 0xE71B222F,

	// Event node hashes (the NodeHash column) whose names are not known, given descriptive names from their use. These
	// names do NOT hash to the values: replace an entry with a HASH_ enumerator when its real name is found.
	//
	// Guessed: enumerators.
	DESC_Event_Swag = 0x08F27C02,     // the Swag event (its game mode data is under "Swag")

	// The race events RaceHandler::RaceEventInterface hands the game types that are neither racer events
	// (eRacerEvent.h) nor the game-type hashes above: hashes, from the code that sends them. Guessed: the names (no
	// strings found for them).
	kRaceEvent_LapDone = 0x01CCDCF9,       // a racer finished a lap (CarRaceStats)
	kRaceEvent_BarrierShot = 0x4A13DADF,   // a phantom barrier was shot (AllStarsMechanic, PanzaEnemy, PursuitBarriers)
	kRaceEvent_BarrierHit = 0xBB43ED0E,    // a barrier trigger was hit (Racer, from the trigger)
	kRaceEvent_WeaponHit = 0x8CD52F25,      // a weapon hit the racer (WeaponObject)
	kRaceEvent_ShooterHit = 0x0E362F4A,     // to the shooter: its weapon hit a racer, -1 when not counted (RacerLives)
	kRaceEvent_Crash = 0x041469DD,         // a racer ran into a traffic car (Traffic; Overtake)
	kRaceEvent_Checkpoint = 0x19839674,    // a racer passed a linked traffic pair (Traffic; Overtake)
	kRaceEvent_TrafficHit = 0xDDB7903D,      // a racer hit a traffic car, with its kind (Traffic)

	// Racer (character) name hashes: RacerInfo::m_hash of the named racer. Each HASH_<name> = SumoHash("<name>"), the
	// names being exe strings.
	//
	// Guessed: enumerators (like the GenHashTable_* tables).
	HASH_avatar = 0x0168AFAB,
	HASH_beat = 0x3EB380E1,
	HASH_eggman = 0x4BC68247,
	HASH_meemee = 0x3EDA2A7F,
	HASH_metalsonic = 0x67E35181,
	HASH_reala = 0x567C39EF,
	HASH_segabot = 0x50EDB396,
	HASH_shadow = 0x71992994,
	HASH_shogun = 0x76A5F3A9,
	HASH_sonic = 0x4D046A03,
	HASH_wreckitralph = 0x645BE891,
	// from the game strings (exe, decrypted game data, pack TOCs)
	HASH_amy = 0x6056DF71,
	HASH_gum = 0x75606460,
	HASH_nights = 0x38A394ED,
	HASH_vyse = 0x98FD3FEC,
	// from the game strings, the racers of the Billy Hatchet capture shouts
	HASH_aiai = 0x958293EA,
	HASH_alexkidd = 0xC61B5EC5,
	HASH_amigo = 0x8AD79797,
	HASH_bdjoe = 0xD4CB648B,
	HASH_danicapatrick = 0xB43366C0,
	HASH_footballmanager = 0xEFC8155C,
	HASH_gilius = 0xBB45360B,
	HASH_joemusashi = 0xCC978629,
	HASH_knuckles = 0xCD745831,
	HASH_mii = 0xD7BC0C4A,
	HASH_pudding = 0xBD9083B1,
	HASH_tails = 0xAADF30CD,
	HASH_teamfortress = 0xB1870B83,
	HASH_ulala = 0x9CDF9864,

	// Track name hashes (Track::m_nameHash; GetEventType also maps some). Each HASH_<name> = SumoHash("<name>"), the
	// names being exe strings.
	//
	// Guessed: enumerators (like the GenHashTable_* tables).
	HASH_billyhatcher = 0xC5C9DEA1,
	HASH_burningrangers = 0x2DB91FC2,
	HASH_classic_b = 0xE87FDF22,
	HASH_goldenaxe = 0xDC93F18B,
	HASH_monkeyball = 0xE3121777,
	HASH_seasidehill2 = 0xD4257EBD,
	HASH_shinobi = 0x503C1CBC,
	HASH_skiesofarcadia = 0x7534B7CA,
	// from the game strings (exe, decrypted game data, pack TOCs)
	HASH_afterburner = 0xC72B3B98,
	HASH_outrun = 0x1EF56CE1,

	// The unlock hashes: the mod packs (FeGameDatabaseHelpers maps each to its Mod_<pack>.tga icon) and the licence
	// texts (GameStateShowRewardEarned switches on the hash of the upgrade text). Each HASH_<name> =
	// SumoHash("<name>"), the names being exe strings.
	//
	// Guessed: enumerators (like the GenHashTable_* tables).
	HASH_GenesisPackMod = 0xB5D1B3F7,
	HASH_AllStarsPackMod = 0x197D28B5,
	HASH_SaturnPackMod = 0x60FF60A2,
	HASH_DreamcastPackMod = 0xA655C4F9,
	HASH_ArcadePackMod = 0xBD58EE44,
	HASH_AgesPackMod = 0xF4D657CF,
	HASH_LICENCE_BRONZE = 0x97F59BE8,
	HASH_LICENCE_SILVER = 0xE28AA5CE,
	HASH_LICENCE_GOLD = 0xDFAC4943,
	HASH_LICENCE_ALLSTAR = 0xEBB4229A,
	HASH_LICENCE_SUPER_ALLSTAR = 0xD9824660,

	// The audio swoosh trigger hashes (trigger phantom messages; GameAudioManager maps each to its swoosh kind): each
	// HASH_<name> = SumoHash("<name>"), the names being exe strings.
	//
	// Guessed: enumerators.
	HASH_AudioSwoosh_SmallObject_Center = 0x00EBC012,
	HASH_AudioSwoosh_MediumObject_Center = 0x1252C52C,
	HASH_AudioSwoosh_LargeObject_Center = 0xAB734197,
	HASH_AudioSwoosh_SmallObject_Pan = 0x970AA239,
	HASH_AudioSwoosh_MediumObject_Pan = 0xA9D1A11E,
	HASH_AudioSwoosh_LargeObject_Pan = 0x47369D87,
	HASH_AudioSwoosh_EnterTunnel = 0x1F4952AC,
	HASH_AudioSwoosh_ExitTunnel = 0xB0A53070
};
