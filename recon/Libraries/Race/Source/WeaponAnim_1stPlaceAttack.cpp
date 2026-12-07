#include "GameEffectAnimation.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "WeaponAnim_1stPlaceAttack.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "GameEffect.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "World.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int g_SeEntityFirstplaceprojectileModelHash = FnvHashString("assets/default/weapons/scenes/firstplaceattack_projectile_entity.mb:se_entity_firstplaceprojectile.model");                     // 0x00C55768
unsigned int g_SeAnimClipFirstplaceattackonAnimHash = FnvHashString("assets/default/weapons/scenes/firstplaceattack_projectile_entity.mb:se_entity_firstplaceprojectile|se_animator_firstplaceprojectile|se_anim_stream_firstplaceprojectile|se_anim_clip_firstplaceattackon.anim");                      // 0x00C5576C
unsigned int g_SeAnimClipFirstplaceattackloopAnimHash = FnvHashString("assets/default/weapons/scenes/firstplaceattack_projectile_entity.mb:se_entity_firstplaceprojectile|se_animator_firstplaceprojectile|se_anim_stream_firstplaceprojectile|se_anim_clip_firstplaceattackloop.anim");                    // 0x00C55770
unsigned int g_SeAnimClipFirstplaceattackoffAnimHash = FnvHashString("assets/default/weapons/scenes/firstplaceattack_projectile_entity.mb:se_entity_firstplaceprojectile|se_animator_firstplaceprojectile|se_anim_stream_firstplaceprojectile|se_anim_clip_firstplaceattackoff.anim");                     // 0x00C55774

namespace
{
	const int kEffectCount = 2;
	const float kAnimationEndTime = 4.0f;
	const float kEndFadeTime = 0.1f;
}

// UpdateEffect: each running effect follows the weapon, scaled uniformly by the weapon's scale
// and placed at its position.

void WeaponAnim_1stPlaceAttack::UpdateEffect(GameEffectAnimation*, WeaponObject* weapon)
{
	if (weapon == 0)
	{
		return;
	}
	GameEffectParticleSystem** const effects = &m_pEffect0;
	for (int i = 0; i < kEffectCount; ++i)
	{
		if (effects[i] == 0)
		{
			continue;
		}
		const float scale = weapon->m_modelScale;
		SlSimdMath::SlMatrix4A transformRows;
		SlSimdMath::SlMat::IdentityRows().Store(transformRows);
		SlSimdMath::SlMatrix4& transform = transformRows.AsMatrix4();
		WeaponObject::CreateScaleModel(&transform, SlSimdMath::SlSimdFloat(scale), SlSimdMath::SlSimdFloat(scale), SlSimdMath::SlSimdFloat(scale));
		transform.row[3] = weapon->m_position;
		effects[i]->SetParticleSystemWorldTransform(transform, 0);
	}
}

void WeaponAnim_1stPlaceAttack::EndEffect(GameEffectAnimation* animation)
{
	if (animation != 0)
	{
		animation->m_linger = kAnimationEndTime;
	}

	GameEffectParticleSystem** const effects = &m_pEffect0;
	for (int i = 0; i < kEffectCount; ++i)
	{
		if (effects[i] != 0)
		{
			effects[i]->Stop();
			effects[i]->SetDuration(kEndFadeTime);
			effects[i] = 0;
		}
	}
}

GameEffectAnimation* WeaponAnim_1stPlaceAttack::CreateAnimEffect(WeaponObject* weapon)
{
	if (weapon == 0 || RaceHandler::m_pWorld == 0 ||
		RaceHandler::m_pWorld->m_pWeaponManager->m_running == 0)
	{
		return 0;
	}
	m_pEffect0 = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_SwarmProjectile_01));
	if (m_pEffect0 != 0)
	{
		const SePtr<SeInstanceNode> parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
		m_pEffect0->Reparent(parent.Get());
		m_pEffect0->Restart();
		m_pEffect0->Start(0.0f);
		m_pEffect0->SetDuration(weapon->m_age);
	}
	m_pEffect1 = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_SwarmTrail_01));
	if (m_pEffect1 != 0)
	{
		const SePtr<SeInstanceNode> parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
		m_pEffect1->Reparent(parent.Get());
		m_pEffect1->Restart();
		m_pEffect1->Start(0.0f);
		m_pEffect1->SetDuration(weapon->m_age);
	}
	UpdateEffect(0, weapon);
	return 0;
}
