#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponLauncher_Rocket.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "WeaponType.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "WeaponHelpers.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponLaunchProperties.h"

#include "WeaponObject_Rocket.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponLaunchSetupData.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"

#include "WeaponLauncherAllStarEffects.h"
#include "WeaponLauncher_Mine.h"
#include "WeaponObject_Mine.h"
#include "Libraries/Race/Source/WeaponSetup_Mine.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

extern const unsigned int g_RocketShotOrder2[6][2] = { { 0, 2 },{ 2, 0 },{ 0, 2 },{ 2, 0 },{ 0, 2 },{ 2, 0 } }; // 0x00A2B168
extern const unsigned int g_RocketShotOrder3[6][3] = { { 0, 1, 2 },{ 0, 2, 1 },{ 1, 2, 0 },{ 1, 0, 2 },{ 2, 0, 1 },{ 2, 1, 0 } }; // 0x00A2B120

void WeaponLauncher_Rocket::OnCreate()
{
	WeaponLauncherBase::OnCreate();
	m_recoilTime = 1.0f;
	m_inFlightA = 0;
	m_inFlightB = 0;
}

int WeaponLauncher_Rocket::IsTargetedByGroup(int group, int target)
{
	WeaponObject* weapons[3] = { 0, 0, 0 };
	int count = 0;
	RaceHandler::m_pWorld->m_pWeaponManager->GetActiveWeaponsFromLaunchGroup(m_pOwner, group, weapons, 3, count);
	for (int i = 0; i < count; ++i)
	{
		if (WeaponObject::IsTypeRocket(weapons[i]->m_type) == 0)
		{
			continue;
		}
		const Racer* const homing = weapons[i]->m_pRocket->m_pTarget;
		if (homing != 0 && homing->m_index == target)
		{
			return 1;
		}
	}
	return 0;
}

// The All-Star rocket launcher: a rocket launcher with the All-Star effects, weapon
// type 0x10.

void WeaponLauncher_AllStarRocket::OnCreate()
{
	WeaponLauncherBase::OnCreate();
	m_recoilTime = 1.0f;
	m_inFlightA = 0;
	m_inFlightB = 0;
	m_allStarEffects.OnCreate();
}

void WeaponLauncher_AllStarRocket::OnReload()
{
	m_allStarEffects.OnReload();
}

int WeaponLauncher_AllStarRocket::ReadyToDestroy()
{
	return m_allStarEffects.ReadyToDestroy();
}

int WeaponLauncher_AllStarRocket::OnUpdatePendingLaunch()
{
	return m_allStarEffects.OnUpdatePendingLaunch();
}

// UpdateMultiShot: a shot of the volley (for weapon type 0x10 the shot order of the volley's
// random pattern: pairs for two shots, triples otherwise; a single shot is always the second) takes its
// yaw, pitch (0..90) and side offset from the rocket setup's launch data; the properties' direction is
// turned by them, the launch position (the launch offset, a backwards one or, for type 0x10, the shot's
// own locator) is moved sideways, and the shot counter wraps after three or the volley's count.
void WeaponLauncher_Rocket::UpdateMultiShot(WeaponLaunchProperties& properties)
{
	const unsigned int type = GetWeaponType(properties.m_alternate);
	const WeaponSetup_Rocket* const setup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, properties.m_pRacer);
	const int target = GetTargetID();
	if (IsTargetedByGroup(properties.m_launchGroup, target) != 0)
	{
		properties.m_targetIndex = -1;
		properties.m_ignoreMask |= 1u << (target & 0x1F);
	}
	unsigned int shot = static_cast<unsigned int>(m_inFlightB);
	const int count = properties.m_shots;
	if (type == 0x10)
	{
		const unsigned int order = static_cast<unsigned int>(m_inFlightA);
		if (count == 1)
		{
			shot = 1;
		}
		else if (count == 2 && shot < 2)
		{
			shot = g_RocketShotOrder2[order][shot];
		}
		else
		{
			shot = g_RocketShotOrder3[order][shot];
		}
	}
	const int backwards = RaceHandler::m_pWorld->m_pWeaponManager->IsWeaponFiringBackwards(static_cast<int>(m_weaponType), properties.m_alternate, properties.m_pRacer);
	float yaw = 0.0f;
	float pitch = 0.0f;
	float side = 0.0f;
	setup->m_launchVectors.GetLaunchData(count, static_cast<int>(shot), static_cast<unsigned int>(backwards), &yaw, &pitch, &side);
	float clampedPitch = 0.0f;
	if (pitch >= 0.0f)
	{
		clampedPitch = pitch > 90.0f ? 90.0f : pitch;
	}
	const float pitchRadians = -clampedPitch * kDegreesToRadians;
	float* const direction = &properties.m_direction.X();
	// the direction turned by the yaw (within +-90 degrees) and the pitch: the identity turned about y then x
	float clampedYaw = -90.0f;
	if (yaw >= -90.0f)
	{
		clampedYaw = yaw > 90.0f ? 90.0f : yaw;
	}
	SlSimdMath::SlMatrix4A turn;
	SlSimdMath::CopyMatrix(turn, g_SlMatrix4_Identity);
	SlMatrix_RotateLocalY(-clampedYaw * kDegreesToRadians, turn.AsMatrix4());
	SlMatrix_RotateLocalX(pitchRadians, turn.AsMatrix4());
	SlSimdMath::Normalise3(SlSimdMath::TransformNormal(SlSimdMath::SlVec(direction), turn)).Store(direction);
	unsigned int locator = backwards != 0 ? 1u : 0u;
	if (type == 0x10)
	{
		switch (shot)
		{
		case 0:
			locator = 2;
			break;
		case 1:
			locator = 0;
			break;
		case 2:
			locator = 3;
			break;
		}
	}
	properties.m_vectorA = GetLaunchOffset(static_cast<::weapon_locator_positions>(locator));
	properties.m_vectorA.X() += side;
	properties.m_vectorA.W() = 1.0f;
	m_inFlightB += 1;
	if (static_cast<unsigned int>(m_inFlightB) >= 3 || count <= m_inFlightB)
	{
		m_inFlightB = 0;
	}
}

SlSimdMath::SlVector4 WeaponLauncher_Rocket::GetDirection(int group)
{
	using namespace SlSimdMath;
	SlVector4 direction = WeaponLauncherBase::GetDirection(group);
	if (m_pOwner != 0)
	{
		const SlVector4 from = GetPosition(::weapon_locator_position_Front);
		int target = GetTargetID();
		if (IsTargetedByGroup(group, target) != 0)
		{
			target = -1;
			direction = m_pOwner->GetPhysicsBody()->m_shapeTransform.row[2];
		}
		const WeaponSetup_Rocket* const setup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(GetWeaponType(m_fireHeldAlt), m_pOwner);
		Racer* const targetCar = (target < 0 || m_hasSetup == 0 || RaceHandler::m_ppCar == 0 || target >= RaceHandler::m_iNumCarsInRace)
			? 0
			: RaceHandler::m_ppCar[target];
		if (targetCar != 0)
		{
			targetCar->GetPhysPosition();
			const SlVector4 perFrame = SlVec::Splat(0.016666668f) * SlVec(targetCar->GetLinVelocity());
			const SlVector4 ownVelocity = m_pOwner->GetLinVelocity();
			const float speed = static_cast<float>((setup->m_initSpeed * 0.44707575f + Sqrt(LengthSq3(SlSimdMath::SlVec(ownVelocity))).X()) *
				0.016666668f);
			if (PredictLinearVelocity(from, targetCar->GetPhysPosition(), perFrame, speed, direction) != 0)
			{
				Normalise3(SlVec(direction)).Store(direction);
			}
		}
		else if (m_pOwner->IsDrifting() != 0)
		{
			const SlVector4 ideal = WeaponHelpers::GetIdealFireDirection(*m_pOwner->GetPhysicsBody(), setup->m_objectSetup.m_driftLaunchAngle);
			Normalise4(SlSimdMath::SlVec(ideal)).Store(direction);
		}
		InverseRotate(SlVec(direction), SlMat(&m_pOwner->GetPhysicsBody()->m_shapeTransform.row[0].X())).Store(direction);
	}
	Normalise3(SlVec(direction)).Store(direction);
	return direction;
}

void WeaponLauncher_Rocket::OnLaunch(unsigned int typeIndex)
{
	const WeaponSetup_Rocket* const setup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(GetWeaponType(typeIndex), m_pOwner);
	m_inFlightB = 0;
	unsigned int random = RandGame.genrand_u32();
	m_inFlightA = random % 6;
	m_recoilTime = setup->m_reloadTime;
	WeaponLauncherBase::OnLaunch(typeIndex);
}

WeaponLauncher_Rocket::WeaponLauncher_Rocket()
{
	m_weaponType = ::kWPN_ROCKET;
}

WeaponLauncher_AllStarRocket::WeaponLauncher_AllStarRocket()
{
	m_weaponType = kWPN_ROCKET_ALLSTAR;
}

// 0x00815CD0 folded into WeaponLauncher_Mine::CheckForLaunch on PC (identical code)
void WeaponLauncher_Rocket::CheckForLaunch(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
	if (!IsRecoiling())
	{
		WeaponLauncherBase::CheckForLaunch(a, b, c, d);
	}
}

void WeaponLauncher_AllStarRocket::OnAllocate()
{
	m_allStarEffects.m_pRacer = m_pOwner;
	m_allStarEffects.OnAllocate();
}

void WeaponLauncher_AllStarRocket::Update(float dt)
{
	m_allStarEffects.Update(dt);
	WeaponLauncherBase::Update(dt);
}

int WeaponLauncher_AllStarRocket::OnLaunchRequested()
{
	m_allStarEffects.OnLaunchRequested();
	return 1;
}

int WeaponLauncher_AllStarRocket::IsAbleToReload() const
{
	return m_allStarEffects.IsAbleToReload(static_cast<WeaponType>(static_cast<int>(m_weaponType)));
}

void WeaponLauncher_AllStarRocket::OnDestroy(unsigned int reason)
{
	m_allStarEffects.OnDestroy(reason);
}
