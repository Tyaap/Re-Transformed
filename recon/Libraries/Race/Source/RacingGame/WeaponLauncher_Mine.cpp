#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "WeaponHelpers.h"
#include "WeaponLauncherAllStarEffects.h"

#include "WeaponLauncher_Mine.h"
#include "WeaponObject_Mine.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponSetup_Mine.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "WeaponType.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/WeaponLaunchSetupData.h"
#include "WeaponLaunchProperties.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Identifiers that are not from the matched symbols
// (locals, m_recoilTime, the k* constants) are descriptive guesses.

using SlSimdMath::SlVector4;

void WeaponLauncher_Mine::OnCreate()
{
	WeaponLauncherBase::OnCreate();
	m_shot = 0;
}

void WeaponLauncher_Mine::OnLaunch(unsigned int shot)
{
	const WeaponSurfaceTypes surfaceType = WeaponHelpers::GetSurfaceTypeFromDriveMode(m_pOwner);
	Racer* const owner = m_pOwner;
	const int weaponType = GetWeaponType(shot);

	const WeaponSetup_Mine* setup = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(static_cast<WeaponType>(weaponType), surfaceType, owner);

	m_recoilTime = setup->m_reloadTime;
	m_shot = 0;

	WeaponLauncherBase::OnLaunch(shot);
}

void WeaponLauncher_Mine::CheckForLaunch(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
	if (!IsRecoiling())
	{
		WeaponLauncherBase::CheckForLaunch(a, b, c, d);
	}
}

SlSimdMath::SlVector4 WeaponLauncher_Mine::GetDirection(int index)
{
	SlSimdMath::SlVector4 direction = WeaponLauncherBase::GetDirection(index);

	if (m_pOwner != 0)
	{
		const WeaponSurfaceTypes surfaceType = WeaponHelpers::GetSurfaceTypeFromDriveMode(m_pOwner);
		const WeaponSetup_Mine* setup = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(static_cast<WeaponType>(m_weaponType), surfaceType, m_pOwner);

		if (m_pOwner->IsDrifting())
		{
			const float angle = setup->m_objectSetup.m_driftLaunchAngle;
			direction = SlSimdMath::Normalise4(SlSimdMath::SlVec(WeaponHelpers::GetIdealFireDirection(*m_pOwner->GetPhysicsBody(), angle)));
		}

		if (m_hasSetup != 0 &&
			!WeaponObject_Mine::IsWeaponFiringBackwards(m_fireHeldAlt, *setup))
		{
			// lead the target: aim at where it will be when the mine gets there
			const SlSimdMath::SlVector4 launchPosition = GetPosition(::weapon_locator_position_Front);
			const int targetId = GetTargetID();
			if (targetId >= 0)
			{
				Racer* const target = RaceHandler::GetCar(targetId);
				if (target != 0)
				{
					target->GetPhysPosition();      // the result is dropped
					const SlSimdMath::SlVector4 targetVelocity = target->GetLinVelocity();
					const float launchSpeed = setup->m_projMaxSpeed;

					if (PredictLinearVelocity(launchPosition, target->GetPhysPosition(), targetVelocity,
						launchSpeed, direction))
					{
						direction = SlSimdMath::Normalise3(SlSimdMath::SlVec(direction));
					}
				}
			}
		}
	}

	direction = SlSimdMath::Normalise3(SlSimdMath::SlVec(direction));
	return direction;
}

void WeaponLauncher_AllStarMine::OnCreate()
{
	WeaponLauncherBase::OnCreate();
	m_shot = 0;
	m_allStarEffects.OnCreate();
}

void WeaponLauncher_Mine::UpdateMultiShot(WeaponLaunchProperties& properties)
{
	const WeaponSetup_Mine* const setup = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(
		properties.m_type, properties.m_surface, properties.m_pRacer);
	const bool backwards = WeaponObject_Mine::IsWeaponFiringBackwards(static_cast<unsigned int>(properties.m_alternate), *setup) != 0;
	float yaw = 0.0f;
	float pitch = 0.0f;
	float side = 0.0f;
	unsigned int count = static_cast<unsigned int>(properties.m_shots);
	if (1 < setup->m_numLaunchVectors)
	{
		count = setup->m_numLaunchVectors;
	}
	const WeaponLaunchSetupData* const data = backwards ? &setup->m_launchVectorsRear : &setup->m_launchVectorsFront;
	data->GetLaunchData(static_cast<int>(count), m_shot, backwards ? 1u : 0u, &yaw, &pitch, &side);
	float turn = -90.0f;
	if (yaw >= -90.0f)
	{
		turn = yaw > 90.0f ? 90.0f : yaw;
	}
	SlSimdMath::SlMatrix4A turned;
	SlSimdMath::CopyMatrix(turned, g_SlMatrix4_Identity);
	SlMatrix_RotateLocalY(-turn * kDegreesToRadians, turned.AsMatrix4());
	SlSimdMath::Normalise3(SlSimdMath::TransformNormal(SlSimdMath::SlVec(&properties.m_direction.X()), turned)).Store(&properties.m_direction.X());
	properties.m_vectorA = GetLaunchOffset(backwards ? ::weapon_locator_position_Rear : ::weapon_locator_position_Front);
	properties.m_vectorA.X() += side;
	properties.m_vectorA.W() = 1.0f;
	++m_shot;
}

WeaponLauncher_Mine::WeaponLauncher_Mine()
{
	m_weaponType = kWPN_MINE;
}

// The All-Star mine launcher: a mine launcher with the All-Star effects, weapon type 0x19.

WeaponLauncher_AllStarMine::WeaponLauncher_AllStarMine()
{
	m_weaponType = ::kWPN_MINE_ALLSTAR;
}

// 0x008153A0 folded on PC with WeaponLauncher_AllStarRocket::OnReload
void WeaponLauncher_AllStarMine::OnReload()
{
	m_allStarEffects.OnReload();
}

// 0x008153B0 folded on PC with WeaponLauncher_AllStarRocket::ReadyToDestroy
int WeaponLauncher_AllStarMine::ReadyToDestroy()
{
	return m_allStarEffects.ReadyToDestroy();
}

// 0x008153C0 folded on PC with WeaponLauncher_AllStarRocket::OnUpdatePendingLaunch
int WeaponLauncher_AllStarMine::OnUpdatePendingLaunch()
{
	return m_allStarEffects.OnUpdatePendingLaunch();
}

// 0x00815FF0 folded on PC with WeaponLauncher_AllStarRocket::OnAllocate
void WeaponLauncher_AllStarMine::OnAllocate()
{
	m_allStarEffects.m_pRacer = m_pOwner;
	m_allStarEffects.OnAllocate();
}

// 0x00816010 folded on PC with WeaponLauncher_AllStarRocket::Update
void WeaponLauncher_AllStarMine::Update(float dt)
{
	m_allStarEffects.Update(dt);
	WeaponLauncherBase::Update(dt);
}

// 0x00816040 folded on PC with WeaponLauncher_AllStarRocket::OnLaunchRequested
int WeaponLauncher_AllStarMine::OnLaunchRequested()
{
	m_allStarEffects.OnLaunchRequested();
	return 1;
}

// 0x00816060 folded on PC with WeaponLauncher_AllStarRocket::IsAbleToReload
int WeaponLauncher_AllStarMine::IsAbleToReload() const
{
	return m_allStarEffects.IsAbleToReload(static_cast<WeaponType>(static_cast<int>(m_weaponType)));
}

// 0x00816280 folded on PC with WeaponLauncher_AllStarRocket::OnDestroy
void WeaponLauncher_AllStarMine::OnDestroy(unsigned int reason)
{
	m_allStarEffects.OnDestroy(reason);
}
