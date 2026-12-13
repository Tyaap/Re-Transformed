#pragma once
// The pooled game effects (GameEffectsManager::CreatePoolEntry, AddToPool, GetFreeFromPool): a hash per effect.
// CreatePoolEntry instances one particle system per hash; each enumerator is named after it. None is
// WeaponEffect_Base's "no effect" (0xB94EAAD3), which has no pool entry. Guessed: the enumerator names.
enum GenHashTable_GameEffectHashes : unsigned int
{
	GameEffectHash_None = 0xB94EAAD3,  // no pooled effect (WeaponEffect_Base kNoEffect)
	GameEffectHash_PufferBubbles_01 = 0x06688841,  // System_PufferBubbles_01
	GameEffectHash_Snowman_Impact_01 = 0x06D036D9,  // SeDefinitionParticleSystem_Snowman_Impact_01
	GameEffectHash_BOMB_EXP = 0x09024FC4,  // EmDefVParticleSystem_BOMB_EXP
	GameEffectHash_FireworkTRAIL_01 = 0x1077839A,  // SeDefinitionParticleSystem_FireworkTRAIL_01
	GameEffectHash_FlippyImpact_01 = 0x17FFD20E,  // SeDefinitionParticleSystem_FlippyImpact_01
	GameEffectHash_UFOCharge_01 = 0x184A7213,  // SeDefinitionParticleSystem_UFOCharge_01
	GameEffectHash_Snowman_MuzzleFlash_01 = 0x1998A6EC,  // SeDefinitionParticleSystem_Snowman_MuzzleFlash_01
	GameEffectHash_SuperGloveMagic = 0x1A219499,  // SeDefinitionParticleSystem_SuperGloveMagic
	GameEffectHash_TNT_Shockwave_AIR = 0x1A27F7B9,  // SeDefinitionParticleSystem_TNT_Shockwave_AIR
	GameEffectHash_SwarmHIT_01 = 0x1D15C29C,  // SeDefinitionParticleSystem_SwarmHIT_01
	GameEffectHash_GloveABSORB_01 = 0x1DBA5FF9,  // SeDefinitionParticleSystem_GloveABSORB_01
	GameEffectHash_CoinSpawn_01 = 0x22C2AA73,  // SeDefinitionParticleSystem_CoinSpawn_01
	GameEffectHash_LOCAL_HIT_01_FlySmall = 0x2D761778,  // EmDefVParticleSystem_LOCAL_HIT_01_FlySmall
	GameEffectHash_WarpAppear_01 = 0x2E27E856,  // SeDefinitionParticleSystem_WarpAppear_01
	GameEffectHash_UFOCar_Status = 0x34D44D33,  // SeDefinitionParticleSystem_UFOCar_Status
	GameEffectHash_RC_Transform = 0x37C8A97F,  // SeDefinitionParticleSystem_RC_Transform
	GameEffectHash_FIREWORK_EXPLOSION_01 = 0x3FA8F131,  // SeDefinitionParticleSystem_FIREWORK_EXPLOSION_01
	GameEffectHash_SwarmON = 0x5137F82C,  // SeDefinitionParticleSystem_SwarmON
	GameEffectHash_TNT_Smoke = 0x5246C473,  // SeDefinitionParticleSystem_TNT_Smoke
	GameEffectHash_TNT_Shockwave_01 = 0x5C80C084,  // SeDefinitionParticleSystem_TNT_Shockwave_01
	GameEffectHash_ChargeLaser_Attack_02 = 0x62299D10,  // SeDefinitionParticleSystem_ChargeLaser_Attack_02
	GameEffectHash_WarpGate_01 = 0x68CD7C42,  // SeDefinitionParticleSystem_WarpGate_01
	GameEffectHash_PufferPopForward_01 = 0x695950AE,  // System_PufferPopForward_01
	GameEffectHash_Node_StarsExplode_AI = 0x754A6447,  // SeDefinitionParticleSystemNode_StarsExplode_AI
	GameEffectHash_CLOCKPICKUP_01 = 0x7C5C7A4B,  // SeDefinitionParticleSystem_CLOCKPICKUP_01
	GameEffectHash_PICKUP_01 = 0x7E21C641,  // EmDefVParticleSystem_PICKUP_01
	GameEffectHash_Traffic_collision_effect_PS = 0x7F68A24C,
	GameEffectHash_MB_ScaleUp_01 = 0x86FCE7DC,  // SeDefinitionParticleSystem_MB_ScaleUp_01
	GameEffectHash_ChargeLaser_Charge_01 = 0x94D71C35,  // SeDefinitionParticleSystem_ChargeLaser_Charge_01
	GameEffectHash_MB_Squash_01 = 0x9715AB19,  // SeDefinitionParticleSystem_MB_Squash_01
	GameEffectHash_RC_SMOKE = 0x988E136E,  // SeDefinitionParticleSystem_RC_SMOKE
	GameEffectHash_FlippyDespawn_01 = 0x98B15D7D,  // SeDefinitionParticleSystem_FlippyDespawn_01
	GameEffectHash_SwarmProjectile_01 = 0x99C1DBB7,  // SeDefinitionParticleSystem_SwarmProjectile_01
	GameEffectHash_GloveSHOCKWAVE_01 = 0x9E356920,  // SeDefinitionParticleSystem_GloveSHOCKWAVE_01
	GameEffectHash_PufferTrail_01 = 0xA13787AF,  // System_PufferTrail_01
	GameEffectHash_PufferLaunch_01 = 0xA49A9394,  // System_PufferLaunch_01
	GameEffectHash_SnowBallTrail_01 = 0xAA681968,  // SeDefinitionParticleSystem_SnowBallTrail_01
	GameEffectHash_FinishConfetti_01 = 0xAB9031BE,  // SeDefinitionParticleSystem_FinishConfetti_01
	GameEffectHash_ChargeLaser_Attack_01 = 0xABA14034,  // SeDefinitionParticleSystem_ChargeLaser_Attack_01
	GameEffectHash_Node_AncientLaser = 0xAC44549C,  // SeDefinitionParticleSystemNode_AncientLaser
	GameEffectHash_Node_RC_BoatSpray = 0xB4147B8C,  // SeDefinitionParticleSystemNode_RC_BoatSpray
	GameEffectHash_SnowStatus_01 = 0xBFA27D5D,  // SeDefinitionParticleSystem_SnowStatus_01
	GameEffectHash_HotRod_Flame_01 = 0xC13393B3,  // SeDefinitionParticleSystem_HotRod_Flame_01
	GameEffectHash_TNT_Status_01 = 0xC3A24A9A,  // SeDefinitionParticleSystem_TNT_Status_01
	GameEffectHash_PufferPop_01 = 0xC52823EF,  // System_PufferPop_01
	GameEffectHash_SnowmanAppear_01 = 0xC773143E,  // SeDefinitionParticleSystem_SnowmanAppear_01
	GameEffectHash_SnowStatus_02 = 0xC81FB4D9,  // SeDefinitionParticleSystem_SnowStatus_02
	GameEffectHash_WarpBullet_01 = 0xCA582A5D,  // SeDefinitionParticleSystem_WarpBullet_01
	GameEffectHash_HotRod_Explosion = 0xD0F44B4A,  // SeDefinitionParticleSystem_HotRod_Explosion
	GameEffectHash_Eliminated_01 = 0xD2C605FF,  // SeDefinitionParticleSystem_Eliminated_01
	GameEffectHash_OVERTAKE_IMPACT_01 = 0xD53E17AB,  // SeDefinitionParticleSystem_OVERTAKE_IMPACT_01
	GameEffectHash_UFOLight_01 = 0xD6697889,  // SeDefinitionParticleSystem_UFOLight_01
	GameEffectHash_FlippyStatus_01 = 0xD9CAC6E0,  // SeDefinitionParticleSystem_FlippyStatus_01
	GameEffectHash_Homing_Impact_01 = 0xDE1C71A1,  // SeDefinitionParticleSystem_Homing_Impact_01
	GameEffectHash_SwarmTrail_01 = 0xDFAB4281,  // SeDefinitionParticleSystem_SwarmTrail_01
	GameEffectHash_PufferBlock_01 = 0xE27CE39A,  // System_PufferBlock_01
	GameEffectHash_LOCAL_HIT_01 = 0xE69356C3,  // EmDefVParticleSystem_LOCAL_HIT_01
	GameEffectHash_SwarmStatus_01 = 0xE7DF54EB,  // SeDefinitionParticleSystem_SwarmStatus_01
	GameEffectHash_Node_RCCarSparks = 0xEAD10E39,  // SeDefinitionParticleSystemNode_RCCarSparks
	GameEffectHash_Fireball_01 = 0xEB41CB80,  // EmDefVParticleSystem_Fireball_01
	GameEffectHash_MGun_MuzzleFlash_01 = 0xEBC79E07,  // SeDefinitionParticleSystem_MGun_MuzzleFlash_01
	GameEffectHash_FlippySmoke_01 = 0xF2DC43BA,  // SeDefinitionParticleSystem_FlippySmoke_01
	GameEffectHash_FirstHazardSmoke = 0xF4F53117,  // SeDefinitionParticleSystem_FirstHazardSmoke
	GameEffectHash_CANCEL_01 = 0xF54D42AC,  // EmDefVParticleSystem_CANCEL_01
	GameEffectHash_SnowStatus_03 = 0xF8839D90,  // SeDefinitionParticleSystem_SnowStatus_03
	GameEffectHash_RC_Boost = 0xFA9A4A1C,  // SeDefinitionParticleSystem_RC_Boost
	GameEffectHash_RCSpawn = 0xFCF7A70E,  // SeDefinitionParticleSystem_RCSpawn
};
