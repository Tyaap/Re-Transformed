#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponLauncher_RCHomingMissile.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject_RCHomingMissile.h"
#include "RCHomingVarients.h"
#include "WeaponSurfaceTypes.h"
#include "WeaponType.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/World.h"
#include "WeaponLaunchProperties.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kDefaultRecoilTime = 1.0f;
}

void WeaponLauncher_RCHomingMissile::OnCreate()
{
	WeaponLauncherBase::OnCreate();
	m_recoilTime = kDefaultRecoilTime;
	m_uShotIndex = 0;
}

// the launch setup of the held variant for the owner's drive mode (the air block for a plane, the water
// block for a boat, else the land block); a member, no PC copy
RCHomingVehicleSetup* WeaponLauncher_RCHomingMissile::GetSetup()
{
	const RCHomingVarients variant = static_cast<RCHomingVarients>(WeaponObject_RCHomingMissile::DetermineVarient(m_fireHeldAlt));
	WeaponSurfaceTypes surface = WeaponSurfaceTypes_Land;
	if (m_pOwner != 0)
	{
		if (m_pOwner->m_driveMode == ::eDriveMode_Plane)
		{
			surface = WeaponSurfaceTypes_Air;
		}
		else if (m_pOwner->m_driveMode == ::eDriveMode_Boat)
		{
			surface = WeaponSurfaceTypes_Water;
		}
	}
	return WeaponObject_RCHomingMissile::GetVehicleSetup(variant, surface);
}

void WeaponLauncher_RCHomingMissile::CheckForLaunch(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
	m_targetLocator.m_rangeScale = GetSetup()->m_aimDistanceMultiplier;

	if (IsRecoiling() == 0)
	{
		WeaponLauncherBase::CheckForLaunch(a, b, c, d);
	}
}

void WeaponLauncher_RCHomingMissile::OnLaunch(unsigned int launchData)
{
	RCHomingVehicleSetup* const setup = GetSetup();
	m_uShotIndex = 0;
	m_recoilTime = setup->m_reloadTime;
	WeaponLauncherBase::OnLaunch(launchData);
}

// One missile of a volley: its launch data turns the launch direction (the yaw within +-90 degrees, the
// elevation within 0..90 upwards) and moves the forward or backward launch offset sideways.

void WeaponLauncher_RCHomingMissile::UpdateMultiShot(WeaponLaunchProperties& properties)
{
	using namespace SlSimdMath;
	const RCHomingVehicleSetup* const setup = GetSetup();
	const int backwards = RaceHandler::m_pWorld->m_pWeaponManager->IsWeaponFiringBackwards(static_cast<int>(m_weaponType), static_cast<unsigned int>(properties.m_alternate), properties.m_pRacer);
	float yaw = 0.0f;
	float pitch = 0.0f;
	float side = 0.0f;
	const unsigned int locator = backwards != 0 ? 1u : 0u;
	setup->m_launchVectors.GetLaunchData(properties.m_shots, m_uShotIndex, static_cast<unsigned int>(backwards), &yaw, &pitch, &side);
	pitch = pitch < 0.0f ? 0.0f : (pitch > 90.0f ? 90.0f : pitch);
	pitch = -pitch * kDegreesToRadians;
	yaw = yaw < -90.0f ? -90.0f : (yaw > 90.0f ? 90.0f : yaw);
	yaw = -yaw * kDegreesToRadians;
	SlMatrix4A rotation;
	CopyMatrix(rotation, g_SlMatrix4_Identity);
	SlMatrix_RotateLocalY(yaw, rotation.AsMatrix4());
	SlMatrix_RotateLocalX(pitch, rotation.AsMatrix4());
	Normalise3(TransformNormal(SlVec(properties.m_direction), rotation)).Store(&properties.m_direction.X());
	properties.m_vectorA = GetLaunchOffset(static_cast<::weapon_locator_positions>(locator));
	properties.m_vectorA.X() += side;
	properties.m_vectorA.W() = 1.0f;
	++m_uShotIndex;
}

WeaponLauncher_RCHomingMissile::WeaponLauncher_RCHomingMissile()
{
	m_weaponType = KWPN_RC_HOMING_MISSILE;
}
