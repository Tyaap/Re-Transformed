// A weapon's effects: its racer, the main effect and the launch effect.
// Creating them starts the launch effect at the position, then (when the racer's character has a
// definition group of that type) the main effect under the weapon manager's effect root
// with the weapon's scale and the All-Star setup's vapour trail parameters,
// placed at the weapon with its animations restarted.
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "WeaponObjectEffects.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/WeaponFxClasses.h"
#include <new>
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponManager.h"
#include "WeaponSetupManager.h"
#include "World.h"
#include "WeaponSetup_AllStar.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// both effects go when there is a racer (the same body as WeaponObjectAllStarEffects::Destroy).
void WeaponObjectEffects::Destroy()
{
	if (m_pRacer != 0)
	{
		m_launchEffect.Destroy();
		m_mainEffect.Destroy();
	}
}

// this object file's copy of the WeaponFx main effect context
unsigned int g_WeaponObjectEffects_FxContext = 0x217BE71Au;                        // 0x00B918D4
// WeaponFx::GetDefinitionGroupForRacer, typed: the racer's definition group of that
// type, or null

WeaponObjectEffects::WeaponObjectEffects()
{
}

void WeaponObjectEffects::Update(const SlSimdMath::SlMatrix4& matrix, float)
{
	if (m_pRacer != 0)
	{
		SlSimdMath::SlMatrix4 copy;
		SlSimdMath::CopyMatrix(copy, matrix);
		m_mainEffect.Update(copy);
	}
}

void WeaponObjectEffects::Create(const WeaponObject& weapon, const SlSimdMath::SlVector4& position, WeaponFx::FxDefinitionType type)
{
	Racer* const racer = weapon.m_pOwnerRacer;
	m_pRacer = racer;
	if (racer == 0)
	{
		return;
	}
	WeaponHelpers::CreateGenericEffect_Launch(m_launchEffect, weapon, position);
	const WeaponFx::FxDefinitionGroup* const group = WeaponFx::GetDefinitionGroupForRacer(*m_pRacer, type);
	if (group == 0)
	{
		return;
	}
	const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	const WeaponSetup_AllStar* const setup = WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(m_pRacer);
	m_mainEffect.Create(root, group, g_WeaponObjectEffects_FxContext, weapon.m_age, &setup->m_params.m_trail, 0, 0, 0, 0);
	SlSimdMath::SlVector4 at;
	at = weapon.m_position;
	m_mainEffect.Update(at);
	m_mainEffect.StopAnims();
	m_mainEffect.TriggerAnims(0);
}
