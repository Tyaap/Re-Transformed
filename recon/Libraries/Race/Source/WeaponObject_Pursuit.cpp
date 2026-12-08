#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectAllStarEffects.h"
#include "WeaponObjectEffects.h"
#include "WeaponObject_Pursuit.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "VehicleAudioTweaks.h"

class GameEffectAnimation;

using SlSimdMath::SlVector4;

void WeaponObject_Pursuit::AddEffects(const WeaponLaunchProperties& properties)
{
	if (m_pWeapon != 0)
	{
		m_effects.Create(*m_pWeapon,
			properties.m_vectorA,
			WeaponFx::FxDefinitionType_Pursuit);
	}
}

void WeaponObject_Pursuit::UpdateEffect(GameEffectAnimation* /*animation*/, WeaponObject* /*weapon*/)
{
	SlSimdMath::SlMatrix4A storage;
	SlSimdMath::SlMatrix4& transform = storage.AsMatrix4();
	WeaponObject_Mine::CalculateScaleTransform(transform, m_pWeapon);
	m_effects.Update(transform, 0.0f);
}

void WeaponObject_Pursuit::EndEffect(GameEffectAnimation*, int)
{
	m_effects.Destroy();
}
