#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "WeaponAnim_Flippy.h"
#include "GameEffectParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "WeaponObject.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "GameEffectsManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kAnim_End = 2,
		kAnim_On = 0,
		kAnim_Idle = 1
	};
}

unsigned int g_SeEntityRootFlippyModelHash = FnvHashString("assets/default/weapons/scenes/flippy_entity.mb:se_entity_root_flippy.model");                             // 0x00C55714
unsigned int g_WeaponiconOnAnimHash_2 = FnvHashString("assets/default/weapons/scenes/flippy_entity.mb:se_entity_root_flippy|se_animator_flippy|se_anim_stream_flippy|weaponicon_on.anim");                                  // 0x00C55718
unsigned int g_WeaponiconIdleAnimHash = FnvHashString("assets/default/weapons/scenes/flippy_entity.mb:se_entity_root_flippy|se_animator_flippy|se_anim_stream_flippy|weaponicon_idle.anim");                                  // 0x00C5571C
unsigned int g_WeaponiconOffAnimHash_2 = FnvHashString("assets/default/weapons/scenes/flippy_entity.mb:se_entity_root_flippy|se_animator_flippy|se_anim_stream_flippy|weaponicon_off.anim");                                 // 0x00C55720

WeaponAnim_Flippy::WeaponAnim_Flippy()
{
	m_pParticles = 0;
}

void WeaponAnim_Flippy::EndEffect(GameEffectAnimation* animation)
{
	if (animation == 0)
	{
		return;
	}
	animation->m_options = GameEffectAnimation::kOption_EndWithAnimations;
	animation->PlayAnimation(kAnim_End, false);
	if (m_pParticles != 0)
	{
		m_pParticles->Stop();
		m_pParticles = 0;
	}
}

GameEffectAnimation* WeaponAnim_Flippy::CreateAnimEffect(WeaponObject* weapon)
{
	if (weapon == 0)
	{
		return 0;
	}
	GameEffectAnimation* animation = 0;
	if (RaceHandler::m_pWorld->m_pWeaponManager->m_running == 0)
	{
		return animation;
	}
	animation = new (0x10) GameEffectAnimation();
	if (animation == 0)
	{
		return animation;
	}
	animation->Instance(g_SeEntityRootFlippyModelHash, 0);
	animation->AddAnimation(g_WeaponiconOnAnimHash_2, 0);
	animation->AddAnimation(g_WeaponiconIdleAnimHash, 1);
	animation->AddAnimation(g_WeaponiconOffAnimHash_2, 0);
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
			RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_FlippySmoke_01));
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
	}
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(animation);
	animation->Start(0.0f);
	animation->m_options = GameEffectAnimation::kOption_KeepAlive;
	animation->PlayAnimation(kAnim_On, false);
	animation->PlayAnimation(kAnim_Idle, true);
	return animation;
}

void WeaponAnim_Flippy::UpdateAnimTransform(GameEffectAnimation* animation, WeaponObject* weapon, const SlSimdMath::SlMatrix4& matrix)
{
	if (animation == 0 || animation->m_pRoot == 0 || weapon == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4R scaledRows;
	SlSimdMath::CopyMatrix(scaledRows.AsMatrix4(), matrix);
	WeaponObject::CreateScaleModel(&scaledRows.AsMatrix4(), SlSimdMath::SlSimdFloat(weapon->GetModelScale()),
		SlSimdMath::SlSimdFloat(weapon->GetModelScale()),
		SlSimdMath::SlSimdFloat(weapon->GetModelScale()));
	const SlSimdMath::SlMatrix4& scaled = scaledRows.AsMatrix4();
	{
		SeInstanceTransformNode* const root = animation->m_pRoot;
		root->SignalDirty();
		root->m_bLocalChanged = 1;
		SlSimdMath::CopyMatrix(root->m_local, scaled);
	}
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
