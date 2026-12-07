#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "GameEffectParticleSystem.h"

#include "WeaponAnim_IceCannon.h"
#include "GameEffectsManager.inl"
#include "Libraries/Race/Source/GameEffect.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "Libraries/Race/Source/World.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The non-homing ice cannon plays animation 0 of its effect.
//
// The member names are descriptive.

void WeaponAnim_IceCannon::StartNonHoming(GameEffectAnimation* animation)
{
	if (animation != 0)
	{
		animation->PlayAnimation(0, false);
	}
}

// EndNonHoming: the shot's animation (finishing when its animations run out, option 1) plays its end animation, lives 0.016 s
// more and fades over 0.16 s; the trail particles stop and the shot's node is told to fade (the value 2) and let go.

void WeaponAnim_IceCannon::EndNonHoming(GameEffectAnimation* animation)
{
	if (animation == 0)
	{
		return;
	}
	animation->m_options = GameEffectAnimation::kOption_EndWithAnimations;
	animation->PlayAnimation(1, false);
	animation->SetDuration(0.016f);
	animation->m_linger = 0.16f;
	if (m_pParticles != 0)
	{
		m_pParticles->Stop();
		m_pParticles = 0;
	}
	if (m_vapourTrail.Get() != 0)
	{
		m_vapourTrail->Stop();
		m_vapourTrail->m_lingerTime = 2.0f;
		m_vapourTrail = static_cast<SeInstanceNodeVapourTrail*>(0);
	}
}

// UpdateAnimTransform: the effect's node and, when it has one, the trail particles
// take the weapon's matrix scaled by the weapon's size.

void WeaponAnim_IceCannon::UpdateAnimTransform(GameEffectAnimation* animation, WeaponObject* weapon, const SlSimdMath::SlMatrix4& matrix)
{
	if (animation == 0 || weapon == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4R scaledRows;
	SlSimdMath::CopyMatrix(scaledRows.AsMatrix4(), matrix);
	WeaponObject::CreateScaleModel(&scaledRows.AsMatrix4(), SlSimdMath::SlSimdFloat(weapon->GetModelScale()),
		SlSimdMath::SlSimdFloat(weapon->GetModelScale()),
		SlSimdMath::SlSimdFloat(weapon->GetModelScale()));
	const SlSimdMath::SlMatrix4& scaled = scaledRows.AsMatrix4();
	SeInstanceTransformNode* const node = animation->m_pRoot;
	if (node == 0)
	{
		return;
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlSimdMath::CopyMatrix(node->m_local, scaled);
	GameEffectParticleSystem* const particles = m_pParticles;
	if (particles != 0)
	{
		SeInstanceParticleSystemNode* const system = particles->GetSystem()->Get();
		SlSimdMath::CopyMatrix(system->m_local, scaled);
		system->m_bLocalChanged = 1;
		system->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(system->m_initialMatrix, system->m_local);
		}
	}
}

// No trail particles and no vapour trail node yet.
WeaponAnim_IceCannon::WeaponAnim_IceCannon()
{
	m_pParticles = 0;
	m_vapourTrail = static_cast<SeInstanceNodeVapourTrail*>(0);
}

float g_WeaponAnim_IceCannon_TrailStartValue = 0.25f;   // 0x00BAE27C the start value
float g_WeaponAnim_IceCannon_TrailFadeTime = 5.0f;   // 0x00BAE280 the fade time
float g_WeaponAnim_IceCannon_TrailParam30 = 0.75f;   // 0x00BAE284 the node's +0x30
float g_WeaponAnim_IceCannon_TrailParam3C = 0.25f;   // 0x00BAE288 the node's +0x3C
float g_WeaponAnim_IceCannon_TrailWidthScale = 1.0f;   // 0x00BAE28C the width scale

// A vapour trail attached to the entity at no offset: width, colour, fade and material set, mode 2
// and started. The out pointer is cleared first; no world or no definition leaves it so.
void WeaponAnim_IceCannon::SetupTrail(SeInstanceTransformNode* entity, const char* material, const char*, SePtr<SeInstanceNodeVapourTrail>& trail, float width)
{
	trail = static_cast<SeInstanceNodeVapourTrail*>(0);
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	const SePtr<SeDefinitionNodeVapourTrail> definition = RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition();
	if (definition.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceNodeVapourTrail> instance =
		definition->Instance(0, entity, 1);
	SeInstanceNodeVapourTrail* const node = instance.Get();
	if (node != 0)
	{
		node->m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
		SlSimdMath::SlVector4 offset;
		SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(offset);
		node->Attach(entity, offset);
		const float scaled = g_WeaponAnim_IceCannon_TrailWidthScale * width;
		node->m_segmentLength = scaled * 0.5f;
		node->m_trailParam3C = g_WeaponAnim_IceCannon_TrailParam3C;
		node->m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
		node->m_trailParam30 = g_WeaponAnim_IceCannon_TrailParam30;
		trail = instance;
		trail->m_fadeTime = g_WeaponAnim_IceCannon_TrailFadeTime;
		trail->SetMaterial(material);
		trail->m_mode = 2;
		trail->Start(g_WeaponAnim_IceCannon_TrailStartValue);
	}
}

unsigned int g_SeEntityRootSnowballairModelHash = FnvHashString("assets/default/weapons/scenes/snowballair_entity.mb:se_entity_root_snowballair.model");                     // 0x00C557BC
unsigned int g_Idle01AnimHash = FnvHashString("assets/default/weapons/scenes/snowballair_entity.mb:se_entity_root_snowballair|se_animator_snowballair|se_anim_stream_snowballair|idle01.anim");                                       // 0x00C557C0
unsigned int g_Hit01AnimHash = FnvHashString("assets/default/weapons/scenes/snowballair_entity.mb:se_entity_root_snowballair|se_animator_snowballair|se_anim_stream_snowballair|hit01.anim");                                        // 0x00C557C4
unsigned int g_Hit02AnimHash = FnvHashString("assets/default/weapons/scenes/snowballair_entity.mb:se_entity_root_snowballair|se_animator_snowballair|se_anim_stream_snowballair|hit02.anim");                                        // 0x00C557C8
unsigned int g_SeEntityRootSnowballModelHash = FnvHashString("assets/default/weapons/scenes/snowball_entity.mb:se_entity_root_snowball.model");                        // 0x00C557CC
unsigned int g_Idle01AnimHash_2 = FnvHashString("assets/default/weapons/scenes/snowball_entity.mb:se_entity_root_snowball|se_animator_snowball|se_anim_stream_snowball|idle01.anim");                                     // 0x00C557D0
unsigned int g_Hit01AnimHash_2 = FnvHashString("assets/default/weapons/scenes/snowball_entity.mb:se_entity_root_snowball|se_animator_snowball|se_anim_stream_snowball|hit01.anim");                                      // 0x00C557D4
unsigned int g_Hit02AnimHash_2 = FnvHashString("assets/default/weapons/scenes/snowball_entity.mb:se_entity_root_snowball|se_animator_snowball|se_anim_stream_snowball|hit02.anim");                                      // 0x00C557D8

namespace
{
	const unsigned int kKind_Airborne = 1;
}

// CreateAnimEffect: once the weapon manager runs, the snowball model (the airborne one for kind 1) is made with its
// idle and two hit animations; it hangs from the weapons' effect node with the weapon's size and position, the trail
// particles (game effect 0xAA681968) start under that node for the weapon's life and, the first time, a vapour trail
// follows the model, as wide as the weapon's hit radius. The animation then joins the effects and starts, ending
// after its animation (option 2).
GameEffectAnimation* WeaponAnim_IceCannon::CreateAnimEffect(WeaponObject* weapon, unsigned int kind)
{
	GameEffectAnimation* animation = 0;
	if (weapon == 0 || RaceHandler::m_pWorld->m_pWeaponManager->m_running == 0)
	{
		return animation;
	}
	animation = new (0x10) GameEffectAnimation();
	if (animation == 0)
	{
		return animation;
	}
	if (kind == kKind_Airborne)
	{
		animation->Instance(g_SeEntityRootSnowballairModelHash, 0);
		animation->AddAnimation(g_Idle01AnimHash, 0);
		animation->AddAnimation(g_Hit01AnimHash, 0);
		animation->AddAnimation(g_Hit02AnimHash, 0);
	}
	else
	{
		animation->Instance(g_SeEntityRootSnowballModelHash, 0);
		animation->AddAnimation(g_Idle01AnimHash_2, 0);
		animation->AddAnimation(g_Hit01AnimHash_2, 0);
		animation->AddAnimation(g_Hit02AnimHash_2, 0);
	}
	if (animation->m_pRoot != 0)
	{
		const SePtr<SeInstanceNode > parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
		parent->AddChildTail(SePtr<SeGraphNode >(animation->m_pRoot.Get()));
		SlSimdMath::SlMatrix4A transformRows;
		SlSimdMath::SlMat::IdentityRows().Store(transformRows);
		SlSimdMath::SlMatrix4& transform = transformRows.AsMatrix4();
		WeaponObject::CreateScaleModel(&transform, SlSimdMath::SlSimdFloat(weapon->GetModelScale()),
			SlSimdMath::SlSimdFloat(weapon->GetModelScale()),
			SlSimdMath::SlSimdFloat(weapon->GetModelScale()));
		transform.row[3] = weapon->m_position;
		{
			SeInstanceTransformNode* const root = animation->m_pRoot;
			root->SignalDirty();
			root->m_bLocalChanged = 1;
			SlSimdMath::CopyMatrix(root->m_local, transform);
		}
		m_pParticles = static_cast<GameEffectParticleSystem*>(
			RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_SnowBallTrail_01));
		if (m_pParticles != 0)
		{
			if (m_pParticles->GetSystem()->Get()->GetParent().Get() != parent.Get())
			{
				m_pParticles->Reparent(parent.Get());
			}
			m_pParticles->Restart();
			m_pParticles->Start(0.0f);
			const float life = weapon->m_age;
			m_pParticles->SetDuration(life);
		}
		if (m_vapourTrail.Get() == 0)
		{
			const SePtr<SeInstanceTransformNode > root(animation->m_pRoot);
			if (root.Get() != 0 && root->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI))
			{
				SetupTrail(root.Get(), "materials/genericfx/slipstream_constant.dae:slipstream_constant.material",
					"assets/default/genericfx/sourceimages/homingtrail_a_diff.tga.texture", m_vapourTrail,
					weapon->m_hitRadius);
			}
		}
	}
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(animation);
	animation->Start(0.0f);
	animation->m_options = GameEffectAnimation::kOption_KeepAlive;
	return animation;
}
