#include "AnimationState.h"
#include "AnimationStateSpinOut.h"
#include "Animator.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameEffectAnimation.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "WeaponEffectSetup.h"
#include "WeaponEffect_IceCannon.h"
#include "WeaponManager.h"
#include "World.h"
#include "GenHashTableAnimationHashes.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "GenHashTable_FruitMachineAwards.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The ice cannon's freeze: each hit raises the strength level (0..3). Level 2 and 3 start a stacked animation effect on
// the racer and set the effect timer from the vehicle setup; the animation effects end when their time runs out or the
// racer is hit again.
// The members keep their generated names: strength, effect timer, the level 3 / level 2 animation effects, the animation
// clock (negative while stopped), its duration, whether a hit may stack, whether the animations were ended early, whether
// the level 2 / 3 animations are running; the hashes and constants are descriptive.

namespace
{
	const int kSlowdownHalvedHash = FM_ICECANNONDEFENCE;

	const unsigned int kSoundId_Freeze = 0x23;

	const int kMode_Splash = 2;
	const unsigned int kFlag_Anim = 0x8;

	// Guessed: the names.
	enum
	{
		kAnim_Start = 0,
		kAnim_Loop = 1,
		kAnim_Stop = 2,
		kAnim_StopFast = 3
	};
}

unsigned int g_SeEntityIceCube01ModelHash = FnvHashString("assets/default/weapons/scenes/ice_cube_entity.mb:se_entity_ice_cube_01.model");  // 0x00C4DCF0
// zero-initialised data of this file (formerly mirrored from the executable)
unsigned int g_IcecubeonAnimHash = FnvHashString("assets/default/weapons/scenes/ice_cube_entity.mb:se_entity_ice_cube_01|se_animator_ice_cube_01|se_anim_stream_ice_cube_01|icecubeon.anim");                                         // 0x00C4DCF4
unsigned int g_IcecubeidleAnimHash = FnvHashString("assets/default/weapons/scenes/ice_cube_entity.mb:se_entity_ice_cube_01|se_animator_ice_cube_01|se_anim_stream_ice_cube_01|icecubeidle.anim");                                       // 0x00C4DCF8
unsigned int g_IcecubeoffAnimHash = FnvHashString("assets/default/weapons/scenes/ice_cube_entity.mb:se_entity_ice_cube_01|se_animator_ice_cube_01|se_anim_stream_ice_cube_01|icecubeoff.anim");                                        // 0x00C4DCFC
unsigned int g_IcecubeexplodeAnimHash = FnvHashString("assets/default/weapons/scenes/ice_cube_entity.mb:se_entity_ice_cube_01|se_animator_ice_cube_01|se_anim_stream_ice_cube_01|icecubeexplode.anim");                                    // 0x00C4DD00
unsigned int g_SeEntityRootIceCubeSmallModelHash = FnvHashString("assets/default/weapons/scenes/ice_cubesmall_entity.mb:se_entity_root_ice_cube_small.model");  // 0x00C4DD04
unsigned int g_IcecubeonAnimHash_2 = FnvHashString("assets/default/weapons/scenes/ice_cubesmall_entity.mb:se_entity_root_ice_cube_small|se_animator_ice_cube_small|se_anim_stream_ice_cube_small|icecubeon.anim");                                       // 0x00C4DD08
unsigned int g_IcecubeidleAnimHash_2 = FnvHashString("assets/default/weapons/scenes/ice_cubesmall_entity.mb:se_entity_root_ice_cube_small|se_animator_ice_cube_small|se_anim_stream_ice_cube_small|icecubeidle.anim");                                     // 0x00C4DD0C
unsigned int g_IcecubeoffAnimHash_2 = FnvHashString("assets/default/weapons/scenes/ice_cubesmall_entity.mb:se_entity_root_ice_cube_small|se_animator_ice_cube_small|se_anim_stream_ice_cube_small|icecubeoff.anim");                                      // 0x00C4DD10
unsigned int g_IcecubeexplodeAnimHash_2 = FnvHashString("assets/default/weapons/scenes/ice_cubesmall_entity.mb:se_entity_root_ice_cube_small|se_animator_ice_cube_small|se_anim_stream_ice_cube_small|icecubeexplode.anim");                                  // 0x00C4DD14

// ChangeParent: the child node leaves its parent (RemoveFromGraph(0)) and, when there is a new parent, is added as its
// last child (AddChildTail). CheckForParentChange moves an animation effect's node under the racer's current vehicle
// model node when it is not already there (a node flagged as unparented (bit 0) has the empty parent, otherwise its
// parent is the one kept with it). StartStatusParticleEffect starts the strength level's status effect (levels 1 .. 3;
// the code also takes level 4, reading past the table).
void WeaponEffect_IceCannon::ChangeParent(SePtr<SeInstanceTransformNode > parent, SePtr<SeInstanceTransformNode > child)
{
	if (child.Get() != 0)
	{
		child.Get()->RemoveFromGraph(0);
	}
	if (parent.Get() != 0)
	{
		parent.Get()->AddChildTail(SePtr<SeGraphNode >(child.Get()));
	}
}

WeaponEffect_IceCannon::WeaponEffect_IceCannon()
	: WeaponEffect_Base(GameEffectHash_SnowStatus_01)
{
	m_strengthCooldown = 0.0f;
	m_pLevel3Anim = 0;
	m_animTime = -1.0f;
	m_pLevel2Anim = 0;
	m_frozen = kStrength_None;
	m_animStopped = 0;
	m_animDuration = 2.0f;
	m_level3AnimPlaying = 0;
	m_level2AnimPlaying = 0;
	m_animFinished = 1;
}

void WeaponEffect_Base::SetSlowdownSeverity(SlowdownSeverity severity, SlowdownOriginator originator)
{
	m_severity = severity.m_value;
	m_originator = originator;
}

void WeaponEffect_IceCannon::SetSlowdownSeverity(SlowdownSeverity severity, SlowdownOriginator)
{
	m_severity = severity.m_value;
	m_originator = SlowdownOriginator_None;
}

unsigned int WeaponEffect_IceCannon::GetSlowdownHalved(int effectHash)
{
	return effectHash == kSlowdownHalvedHash;
}

WeaponEffect_IceCannon::~WeaponEffect_IceCannon()
{
}

void WeaponEffect_IceCannon::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);

	if (m_effectEnabled != 0)
	{
		m_playHitAnim = 1;
	}

	m_strengthCooldown = m_strengthCooldown - deltaTime;
	if (m_strengthCooldown < 0.0f)
	{
		m_strengthCooldown = 0.0f;
		m_frozen = kStrength_None;
	}
}

void WeaponEffect_IceCannon::EffectEnabled()
{
	if (m_pRacer == 0)
	{
		return;
	}

	m_level = m_frozen;
	m_strengthCooldown = GetVehicleSetup()->m_strengthIncCooldown;

	if (m_pRacer->m_driveMode == kMode_Splash)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->TriggerScreenSplash(m_pRacer, false, true);
	}

	TriggerLocalHitEffect(GameEffectHash_Snowman_Impact_01,
		GameEffectHash_Snowman_Impact_01);
	RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Appear, kSoundId_Freeze, m_pRacer, 0, 1);
	WeaponEffect_Base::EffectEnabled();
}

void WeaponEffect_IceCannon::InitialiseSetupParams(WeaponEffectSetup* setup)
{
	if (m_pSetup == 0)
	{
		m_pSetup = &setup->m_effects[2];
	}
}

void WeaponEffect_IceCannon::StartStatusParticleEffect(GenHashTable_GameEffectHashes)
{
	const unsigned int effects[3] = { GameEffectHash_SnowStatus_01, GameEffectHash_SnowStatus_02, GameEffectHash_SnowStatus_03 };
	const unsigned int level = m_frozen - 1;
	// the original's own bound: level 3 reads one past the three effects
	if (level <= 3)
	{
		WeaponEffect_Base::StartStatusParticleEffect(static_cast<GenHashTable_GameEffectHashes>(effects[level]));
	}
}

int WeaponEffect_IceCannon::GetCollisionDir(const SlSimdMath::SlVector4&)
{
	return 0;
}

int WeaponEffect_IceCannon::ReadyToDisable()
{
	return m_animFinished != 0 && m_strengthCooldown <= 0.0f;
}

void WeaponEffect_IceCannon::EndAnimEffects(unsigned int fast)
{
	if (m_pLevel3Anim != 0 && m_level3AnimPlaying != 0)
	{
		m_pLevel3Anim->PlayAnimation(fast == 0 ? kAnim_Stop : kAnim_StopFast, false);
		m_level3AnimPlaying = 0;
	}

	GameEffectAnimation* const second = m_pLevel2Anim;
	if (second != 0 && m_level2AnimPlaying != 0)
	{
		if (fast != 0)
		{
			second->PlayAnimation(kAnim_StopFast, false);
			m_level2AnimPlaying = 0;
			return;
		}
		second->PlayAnimation(kAnim_Stop, false);
		m_level2AnimPlaying = 0;
	}
}

int WeaponEffect_IceCannon::GetWeaponHitLevel()
{
	const int levels[3] = { 0, 1, 2 };
	if (m_frozen != kStrength_None && m_frozen <= kMaxStrength)
	{
		return levels[m_frozen - 1];
	}
	return 0;
}

void WeaponEffect_IceCannon::CancelEffects()
{
	WeaponEffect_Base::CancelEffects();

	if (m_animTime >= 0.0f)
	{
		m_animTime = 1.0f;
		if (m_pLevel3Anim != 0 && m_level3AnimPlaying != 0)
		{
			m_pLevel3Anim->PlayAnimation(kAnim_StopFast, false);
			m_level3AnimPlaying = 0;
		}
		if (m_pLevel2Anim != 0 && m_level2AnimPlaying != 0)
		{
			m_pLevel2Anim->PlayAnimation(kAnim_StopFast, false);
			m_level2AnimPlaying = 0;
		}
		m_animStopped = 1;
	}
}

void WeaponEffect_IceCannon::ApplyStatus(unsigned int status)
{
	m_pRacer->m_statusController.SetStatus(static_cast<::status_type>(status), 1.0f);
}

unsigned int WeaponEffect_IceCannon::StatusActive()
{
	Racer* const racer = m_pRacer;
	const unsigned int active = racer->m_statusController.m_activeStatusMask & m_statusMask;
	if (active != 0)
	{
		racer->m_statusController.ClearStatus(static_cast<::status_type>(m_statusMask));
	}
	return active;
}

void WeaponEffect_IceCannon::CheckForParentChange(GameEffectAnimation* animation)
{
	if (animation == 0)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	const VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
	if (model == 0)
	{
		return;
	}
	SeInstanceTransformNode* const modelNode = static_cast<SeInstanceTransformNode*>(model->m_pBodyNode.Get());
	SeInstanceTransformNode* const node = animation->m_pRoot;
	if (modelNode == 0 || node == 0)
	{
		return;
	}
	const SePtr<SeGraphNode >& parent = node->GetParent();
	if (modelNode != parent.Get())
	{
		ChangeParent(SePtr<SeInstanceTransformNode >(modelNode), SePtr<SeInstanceTransformNode >(node));
	}
}

void WeaponEffect_IceCannon::UpdateAnimEffects(float deltaTime)
{
	if (m_pRacer == 0)
	{
		return;
	}

	if (m_animTime >= 0.0f)
	{
		m_animTime = deltaTime + m_animTime;
		CheckForParentChange(m_pLevel3Anim);
		CheckForParentChange(m_pLevel2Anim);
	}

	unsigned int ended = 0;
	if ((m_pRacer->m_statusController.m_activeStatusMask & kFlag_Anim) != 0)
	{
		ended = 1;
	}
	if (m_animTime > m_animDuration || (m_animTime > 0.0f && ended != 0))
	{
		m_animTime = -1.0f;
		if (m_animStopped == 0)
		{
			EndAnimEffects(ended);
		}
		m_animFinished = 1;
	}
}

void WeaponEffect_IceCannon::UpdateServicePostIntegrate(float deltaTime)
{
	UpdateAnimEffects(deltaTime);
}
// InitEffects: the two animation effects (the level 3 one from the model and four animations, the level 2 one from four
// more) are made once the weapon animations are loaded (the world's weapons) and handed to the effects manager; an effect
// that already exists only has its node moved back to the world (ChangeParent with no new parent).
void WeaponEffect_IceCannon::InitEffects()
{
	if (m_pLevel3Anim == 0)
	{
		if (RaceHandler::m_pWorld->m_pWeaponManager->m_running != 0)
		{
			m_pLevel3Anim = new (0x10) GameEffectAnimation();
			if (m_pLevel3Anim != 0)
			{
				m_pLevel3Anim->Instance(g_SeEntityIceCube01ModelHash, 0);
				m_pLevel3Anim->AddAnimation(g_IcecubeonAnimHash, 0);
				m_pLevel3Anim->AddAnimation(g_IcecubeidleAnimHash, 0);
				m_pLevel3Anim->AddAnimation(g_IcecubeoffAnimHash, 0);
				m_pLevel3Anim->AddAnimation(g_IcecubeexplodeAnimHash, 0);
				m_pLevel3Anim->m_options = GameEffectAnimation::kOption_KeepAlive;
				RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pLevel3Anim);
			}
		}
	}
	else
	{
		ChangeParent(SePtr<SeInstanceTransformNode >(), m_pLevel3Anim->m_pRoot);
	}
	if (m_pLevel2Anim == 0)
	{
		if (RaceHandler::m_pWorld->m_pWeaponManager->m_running != 0)
		{
			m_pLevel2Anim = new (0x10) GameEffectAnimation();
			if (m_pLevel2Anim != 0)
			{
				m_pLevel2Anim->Instance(g_SeEntityRootIceCubeSmallModelHash, 0);
				m_pLevel2Anim->AddAnimation(g_IcecubeonAnimHash_2, 0);
				m_pLevel2Anim->AddAnimation(g_IcecubeidleAnimHash_2, 0);
				m_pLevel2Anim->AddAnimation(g_IcecubeoffAnimHash_2, 0);
				m_pLevel2Anim->AddAnimation(g_IcecubeexplodeAnimHash_2, 0);
				m_pLevel2Anim->m_options = GameEffectAnimation::kOption_KeepAlive;
				RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pLevel2Anim);
			}
		}
	}
	else
	{
		ChangeParent(SePtr<SeInstanceTransformNode >(), m_pLevel2Anim->m_pRoot);
	}
}

void WeaponEffect_IceCannon::StartAnimEffects(GameEffectAnimation* animation)
{
	if (animation == 0 || m_pRacer == 0)
	{
		return;
	}

	CheckForParentChange(animation);

	animation->Start(0.0f);

	animation->PlayAnimation(kAnim_Start, false);
	animation->PlayAnimation(kAnim_Loop, true);

	m_animDuration = GetVehicleSetup()->m_animatedEffectDuration;
	m_animStopped = 0;
	m_animTime = 0.0f;
}

void WeaponEffect_IceCannon::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();

	m_strengthCooldown = 0.0f;
	m_statusMask = ::status_IceCannon;
	m_animTime = -1.0f;
	m_frozen = kStrength_None;
	m_animFinished = 1;
	m_animDuration = 2.0f;
	m_level3AnimPlaying = 0;
	m_level2AnimPlaying = 0;
	InitEffects();
}

void WeaponEffect_IceCannon::IncrementStrength()
{
	if (m_strengthCooldown >= 0.0f)
	{
		m_frozen = m_frozen + 1;
		if (m_frozen > kMaxStrength)
		{
			m_strengthCooldown = 0.0f;
			m_frozen = kStrength_None;
		}

		Animator* const animator = m_pRacer->GetVehicleAnimator();
		if (animator != 0)
		{
			const int top = animator->m_stateIndex;
			if (top >= 0)
			{
				const ::AnimationState* const state = animator->m_stack[top];
				if (state->m_hash == HASH_AnimStateSpinOut)
				{
					const GenHashTable_AnimationHashes hash = HASH_AnimStateSpinOut;
					AnimationStateSpinOut* const spinOut =
						static_cast<AnimationStateSpinOut*>(animator->GetAnimationState(hash));
					spinOut->IncreaseSpins();
				}
			}
		}
	}

	if (m_frozen == kStrength_Second)
	{
		m_strengthCooldown = GetVehicleSetup()->m_strengthIncCooldown;
		StartAnimEffects(m_pLevel2Anim);
		m_animFinished = 0;
		m_level2AnimPlaying = 1;
	}
	if (m_frozen == kStrength_Third)
	{
		m_strengthCooldown = GetVehicleSetup()->m_strengthIncCooldown;
		StartAnimEffects(m_pLevel3Anim);
		m_animFinished = 0;
		m_level3AnimPlaying = 1;
	}
}
