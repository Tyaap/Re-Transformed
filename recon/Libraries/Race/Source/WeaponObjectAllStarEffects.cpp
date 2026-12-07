#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "WeaponSetupManager.h"
#include "WeaponSetup_AllStar.h"
#include "WeaponFx_functions.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "WeaponObjectAllStarEffects.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherAllStarEffects.h"
#include "WeaponManager.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "Libraries/Race/Source/RacingGame/WeaponFxClasses.h"

namespace WeaponFx { class FxDefinitionGroup; }

void WeaponObjectAllStarEffects::Update(const SlSimdMath::SlMatrix4& matrix, float distance)
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4 transform;
	SlSimdMath::CopyMatrix(transform, matrix);
	const AllStarGenericFxSetupParams& fx = WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer)->m_params.m_objectFx;
	if (fx.m_orientToTrack != 0)
	{
		WeaponFx::GetTrackOrientedTransform(*m_pRacer, fx, distance,
			m_distance, transform);
	}
	m_first.Update(transform);
}

void WeaponObjectAllStarEffects::Destroy()
{
	if (m_pRacer != 0)
	{
		m_second.Destroy();
		m_first.Destroy();
	}
}

// this object file's copy of the WeaponFx main effect context
unsigned int g_WeaponObjectAllStarEffects_FxContext = 0x217BE71Au;                 // 0x00B91D04

// The two effects made, no racer and no distance yet.
WeaponObjectAllStarEffects::WeaponObjectAllStarEffects()
{
	m_distance = 0.0f;
	m_pRacer = 0;
}

void WeaponObjectAllStarEffects::Create(const WeaponObject& weapon, const SlSimdMath::SlVector4& position, WeaponLauncherAllStarEffects& launcher)
{
	m_distance = 0.0f;
	m_pRacer = 0;
	Racer* const racer = weapon.m_pOwnerRacer;
	m_pRacer = racer;
	m_distance = launcher.m_trackRoll;
	if (racer == 0)
	{
		return;
	}
	WeaponHelpers::CreateGenericEffect_Launch(m_second, weapon, position);
	const WeaponFx::FxDefinitionGroup* const group = WeaponFx::GetDefinitionGroupForRacer(*m_pRacer, WeaponFx::FxDefinitionType_AllStar);
	if (group != 0)
	{
		const SePtr<SeInstanceNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
		const WeaponSetup_AllStar* const setup = WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(m_pRacer);
		GenericWeaponEffect* const trailParent = launcher.m_commonEffect.m_hasModel != 0 ? &launcher.m_commonEffect : 0;
		GenericWeaponEffect* const effect = &m_first;
		effect->Create(root, group, g_WeaponObjectAllStarEffects_FxContext, weapon.m_age, &setup->m_params.m_trail, trailParent, 0, 0, 0);
		SlSimdMath::SlVector4 at;
		at = weapon.m_position;
		effect->Update(at);
		effect->StopAnims();
		effect->TriggerAnims(0);
	}
	m_pRacer->m_pendingAllStarAnim = 0;
}
