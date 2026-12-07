#include "GameEffectAnimation.h"
#include "Libraries/Race/Source/RacingGame/WeaponAnim_UFO.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObject_UFO.h"
#include "WeaponSetup_UFOAnim.h"
#include "Libraries/Race/Source/RacingGame/WeaponTargetAquisition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "WeaponSetup_UFO.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kMaxVictims = 10;
	const float kLeaveTime = 3.0f;

	// the target mode of the embedded WeaponTargetAquisition
	const unsigned int kTargetMode = 1;

	const int kAlternateSetup = 1;
	const float kAlternateBeamTime = 3600.0f;
	const float kMinBeamLife = 1.5f;
	const float kBeamLife = 2.0f;
}

// What a setup holds until the weapon setups are read.
WeaponSetup_UFOAnim::WeaponSetup_UFOAnim()
{
	m_speed = 9000.0f;
	m_backSpeed = 9000.0f;
	m_topSpeedMph = 200.0f;
	m_approachDistance = 40.0f;
	m_speedMph = 5000.0f;
	m_turnRate = 9.0f;
	m_aheadDistance = 25.0f;
	m_hoverHeight = 2.0f;
	m_bobLimit = -2.0f;
	m_heightRate = 10.0f;
	m_lead = 15.0f;
	m_modelScale = 1.0f;
	m_hoverUp = 3.0f;
	m_hoverForward = 0.0f;
	m_bobRate = 3.0f;
}

// the three surfaces' setups build themselves
WeaponSetup_UFO::WeaponSetup_UFO()
{
}

void WeaponObject_UFO::UpdateTargeting(float dt)
{
	if (m_pWeapon == 0 || m_setupIndex == kAlternateSetup)
	{
		return;
	}
	m_pWeapon->m_targetting.m_forward = m_anim.m_transform.row[2];
	m_pWeapon->m_targetting.Update(dt);
	m_anim.SetTarget(m_pWeapon->m_targetting.m_pTarget);
}

void WeaponObject_UFO::PackUpAndLeave()
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}

	weapon->m_age = kLeaveTime;
	m_state = UFOState_Leaving;
	m_anim.m_leaving = 1;

	m_anim.PlayAnimDisappear(m_pWeapon->m_pAnimation);

	m_pWeapon->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(::kStop_Extra_2, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(::kPlay_Extra_3, AudioNodesType_Weapon, 0, 1);
}

WeaponSetup_UFOSurface* WeaponObject_UFO::GetSurfaceSetup()
{
	if (m_setupIndex < 2)
	{
		if (m_surface == WeaponSurfaceTypes_Land)
		{
			return &m_Setup[m_setupIndex].m_land;
		}
		if (m_surface == WeaponSurfaceTypes_Water)
		{
			return &m_Setup[m_setupIndex].m_water;
		}
		return &m_Setup[m_setupIndex].m_air;
	}
	return &m_Setup[0].m_air;
}

void WeaponObject_UFO::SetWeaponObject(WeaponObject* object)
{
	m_pWeapon = object;
	m_anim.m_pOwner = object;
}

void WeaponObject_UFO::PlayUfoBeamOn()
{
	if (m_pWeapon == 0)
	{
		return;
	}

	if (m_beamPlaying == 0)
	{
		m_pWeapon->PlaySound(::kPlay_Extra_1, AudioNodesType_Weapon, 0, 1);
		m_pWeapon->PlaySound(::kPlay_Extra_2, AudioNodesType_Weapon, 0, 1);
		m_beamPlaying = 1;
	}
	m_anim.PlayAnimBeamOn(m_pWeapon->m_pAnimation);
}

void WeaponObject_UFO::Destroy()
{
	if (m_pWeapon == 0)
	{
		return;
	}

	GameEffectAnimation* const animation = m_pWeapon->m_pAnimation;
	if (animation != 0)
	{
		m_anim.DestroyAnimEffect(animation);
		m_pWeapon->m_pAnimation = 0;
		m_pWeapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	}
}

void WeaponObject_UFO::AddUniqueVictim(Racer* racer)
{
	unsigned int i = 0;
	for (; i < kMaxVictims; ++i)
	{
		if (m_victims[i] == 0)
		{
			break;
		}
		if (m_victims[i] == racer)
		{
			return;
		}
	}
	if (i < kMaxVictims)
	{
		m_victims[i] = racer;
		m_numVictims = m_numVictims + 1;
	}
}

void WeaponObject_UFO::Reset()
{
	using namespace SlSimdMath;
	m_scaleA = 1.0f;
	SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_axis);
	m_scaleB = 1.0f;
	m_surface = WeaponSurfaceTypes_Land;
	m_hoverHeight = 2.0f;
	m_state = UFOState_GoToEntrance;
	m_pVictim = 0;
	for (int row = 0; row < 4; ++row)
	{
		m_effectMatrix.row[row] = g_SlMatrix4_Identity.row[row];
	}
	m_effectTime = 5.0f;
	m_setupIndex = 0;
	m_beamDelay = 1.0f;
	m_beamPlaying = 0;
	m_beamTime = 1.0f;
	m_beamLife = 0.0f;
	for (int i = 0; i < kMaxVictims; ++i)
	{
		m_victims[i] = 0;
	}
	m_numVictims = 0;
}

void WeaponObject_UFO::InitAlternate()
{
	m_setupIndex = kAlternateSetup;
	m_state = UFOState_Triggered;
	const WeaponSetup_UFOSurface* setup;
	if (m_surface == WeaponSurfaceTypes_Land)
	{
		setup = &m_Setup[1].m_land;
	}
	else if (m_surface == WeaponSurfaceTypes_Water)
	{
		setup = &m_Setup[1].m_water;
	}
	else
	{
		setup = &m_Setup[1].m_air;
	}
	m_beamDelay = setup->m_beamDelay;
	m_beamTime = kAlternateBeamTime;
}

void WeaponObject_UFO::InitialiseTargetting(Racer* racer)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}

	const int setupIndex = m_setupIndex;
	if (setupIndex < 2)
	{
		// Also tests the chosen record's address against null.
		if (GetSurfaceSetup() == 0)
		{
			return;
		}
	}

	if (setupIndex == 1)
	{
		return;
	}

	if (racer != 0)
	{
		weapon->m_targetting.m_targetPending = 1;
		weapon->m_targetting.m_pPendingTarget = racer;
	}

	m_pWeapon->m_targetting.Initialise(m_pWeapon, kTargetMode);
	m_pWeapon->m_targetting.m_blockingDistance = 0.0f;
	WeaponSetup_UFOSurface* const setup = GetSurfaceSetup();
	m_pWeapon->m_targetting.m_maxLockDistance = setup->m_targetRange;
	m_pWeapon->m_targetting.m_minLockDistance = 3.0f;
}

void WeaponObject_UFO::InitCollision()
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	weapon->m_collision.m_collides = 1;
	m_pWeapon->m_collision.m_active = 0;
	m_pWeapon->m_hitRadius = GetSurfaceSetup()->m_radius;
}

void WeaponObject_UFO::InitMovement()
{
	if (GetSurfaceSetup() == 0)
	{
		return;
	}
	m_hoverHeight = GetSurfaceSetup()->m_hoverHeight;
}

void WeaponObject_UFO::InitUFOObject()
{
	if (m_pWeapon == 0 || m_pWeapon->m_pOwnerRacer == 0)
	{
		return;
	}
	m_pWeapon->m_pAnimation = m_anim.CreateAnimEffect(m_pWeapon->m_pOwnerRacer, 0, 1);
	if (m_pWeapon->m_pAnimation != 0)
	{
		const unsigned int second = m_setupIndex == 1 ? 1u : 0u;
		WeaponSetup_UFOSurface* const setup = GetSurfaceSetup();
		m_anim.Initialise(m_pWeapon->m_pOwnerRacer, setup, second);
	}
	if (m_pWeapon != 0)
	{
		m_anim.PlayAnimAppear(m_pWeapon->m_pAnimation);
	}
}

void WeaponObject_UFO::PlayUfoBeamOff()
{
	if (m_pWeapon != 0)
	{
		m_anim.PlayAnimBeamOff(m_pWeapon->m_pAnimation);
	}
}

// AllowLockOn: not a racer already abducted, and one on a racing line the weapon's next waypoint
// link joins.
int WeaponObject_UFO::AllowLockOn(Racer* racer)
{
	for (unsigned int i = 0; i < m_numVictims; ++i)
	{
		if (m_victims[i] == racer)
		{
			return 0;
		}
	}
	if (m_pWeapon == 0)
	{
		return 0;
	}
	return WeaponHelpers::ShareConnectingRacingLine(&m_pWeapon->m_tracker, racer,
		m_pWeapon->m_position) != 0;
}

void WeaponObject_UFO::UpdateState_GoToEntrance(float)
{
	if (m_anim.m_targetPassed == 0)
	{
		if (m_anim.m_moveState == 1)
		{
			m_pWeapon->m_targetting.m_dropWhenPassed = 0;
		}
		return;
	}
	WeaponObject* const weapon = m_pWeapon;
	m_state = UFOState_Triggered;
	if (weapon != 0)
	{
		if (!(!(weapon->m_age < kMinBeamLife)))
		{
			weapon->m_age = kBeamLife;
		}
		m_beamLife = m_pWeapon->m_age;
	}
	m_anim.MoveDirectToTarget();
	m_beamTime = 0.0f;
	if (GetSurfaceSetup() == 0)
	{
		return;
	}
	m_beamDelay = GetSurfaceSetup()->m_beamDelay;
	m_beamTime = GetSurfaceSetup()->m_beamTime;
}

void WeaponObject_UFO::ResetForNewTarget()
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	m_state = UFOState_GoToEntrance;
	weapon->m_targetting.m_targetPending = 1;
	weapon->m_targetting.m_pPendingTarget = 0;
	m_pWeapon->m_targetting.m_dropWhenPassed = 1;
	m_anim.MoveToNewTarget();
	m_pWeapon->m_collision.m_active = 0;
	m_pVictim = 0;
	PlayUfoBeamOff();
}

void WeaponObject_UFO::UpdateMovement(float)
{
	using namespace SlSimdMath;
	if (m_pWeapon == 0 || GetSurfaceSetup() == 0)
	{
		return;
	}
	SlVector4 up;
	m_location.GetTrackUp(&up);
	m_pWeapon->m_position = m_anim.m_transform.row[3];
	(SlVec::Splat(-m_hoverHeight) * SlVec(up) + SlVec(m_pWeapon->m_position)).Store(m_pWeapon->m_position);
}

void WeaponObject_UFO::UpdateNavTracker()
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	weapon->m_tracker.UpdatePosition(weapon->m_position, 0);
	m_location = m_pWeapon->m_tracker.m_location;
}

void WeaponObject_UFO::UpdateAnimation(float dt)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	if (weapon->m_age < kMinBeamLife && m_state != UFOState_Leaving)
	{
		PackUpAndLeave();
	}
	m_anim.UpdateAnim(m_pWeapon->m_pAnimation, dt);
}

int WeaponObject_UFO::CollideWithRacer(Racer* racer)
{
	int level = 0;
	if (racer == 0 || m_pWeapon == 0)
	{
		return 0;
	}
	if (m_pVictim != 0)
	{
		return level;
	}
	m_pVictim = racer;
	AddUniqueVictim(racer);
	const WeaponSetup_UFOSurface* const setup = GetSurfaceSetup();
	if (setup == 0)
	{
		return level;
	}
	if (m_setupIndex == 1)
	{
		m_beamTime = setup->m_beamTime;
	}
	const SlSimdMath::SlVector4& weapon = m_pWeapon->m_position;
	const SlSimdMath::SlVec position(m_pVictim->GetPhysPosition());
	const float radius = setup->m_radius * setup->m_radius;
	const float squared = SlSimdMath::LengthSq3(position - SlSimdMath::SlVec(weapon)).X();
	if (radius <= squared)
	{
		return m_setupIndex != 1 ? 0 : 2;
	}
	for (level = 2; level >= 0; --level)
	{
		const float share = static_cast<float>(setup->m_hitShares[level]);
		if (squared < share * radius * 0.01f)
		{
			return level;
		}
	}
	return 0;
}

// Init_UFO: from the launch, the UFO resets, takes the all-star setup when asked, works out its
// surface from its owner's drive mode (2 air, 1 sea, else land), ignores the racers the launch
// says, targets the launch's racer, lives the setup's time, collides, starts on the
// racing line from the weapon's position, moves, sets its object up and sounds its arrival.
void WeaponObject_UFO::Init_UFO(WeaponLaunchProperties* launch, unsigned int)
{
	if (launch == 0)
	{
		return;
	}
	Reset();
	if (launch->m_alternate != 0)
	{
		InitAlternate();
	}
	if (m_pWeapon != 0 && m_pWeapon->m_pOwnerRacer != 0)
	{
		m_surface = WeaponSurfaceTypes_Land;
		const ::eDriveMode mode = m_pWeapon->m_pOwnerRacer->m_driveMode;
		if (mode == ::eDriveMode_Boat)
		{
			m_surface = WeaponSurfaceTypes_Water;
		}
		else if (mode == ::eDriveMode_Plane)
		{
			m_surface = WeaponSurfaceTypes_Air;
		}
	}
	m_pWeapon->m_targetting.SetIgnoreRacers(launch);
	Racer* target = 0;
	const int index = launch->m_targetIndex;
	if (index >= 0 && RaceHandler::m_ppCar != 0 && index < RaceHandler::m_iNumCarsInRace)
	{
		target = RaceHandler::m_ppCar[index];
	}
	InitialiseTargetting(target);
	if (m_pWeapon == 0)
	{
		return;
	}
	m_pWeapon->m_age = GetSurfaceSetup()->m_life;
	InitCollision();
	if (m_pWeapon != 0)
	{
		m_pWeapon->m_tracker.Reset();
		m_pWeapon->InitRacingLine(target);
		m_pWeapon->m_tracker.UpdatePosition(m_pWeapon->m_position, 0);
	}
	InitMovement();
	InitUFOObject();
	m_pWeapon->PlaySound(::kPlay_Appear, AudioNodesType_Racer, 0, 1);
	m_pWeapon->PlaySound(::kPlay_ActiveLoop, AudioNodesType_Weapon, 0, 1);
}

void WeaponObject_UFO::MoveOrLeave()
{
	unsigned int limit = 1;
	if (m_setupIndex == 0)
	{
		const WeaponSurfaceTypes surface = m_surface;
		const WeaponSetup_UFOSurface* setup;
		if (surface == WeaponSurfaceTypes_Land)
		{
			setup = &m_Setup[0].m_land;
		}
		else if (surface == WeaponSurfaceTypes_Water)
		{
			setup = &m_Setup[0].m_water;
		}
		else
		{
			setup = &m_Setup[0].m_air;
		}
		limit = setup->m_maxVictims;
	}
	if (m_numVictims >= limit)
	{
		PackUpAndLeave();
		return;
	}
	ResetForNewTarget();
}

void WeaponObject_UFO::UpdateState_TriggerBeam(float dt)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	if (m_setupIndex != 1)
	{
		weapon->m_age = m_beamLife;
	}
	const float delay = m_beamDelay - dt;
	m_beamDelay = delay;
	if (!(delay < 0.0f))
	{
		Racer* const target = m_anim.m_pTargetRacer;
		if (target != 0 && target->IsBoosting())
		{
			const float boosted = target->GetBoostTimeElapsedSinceLastBoostStart();
			if (boosted > 0.0f && boosted < 0.16f)
			{
				MoveOrLeave();
			}
		}
		return;
	}
	PlayUfoBeamOn();
	m_pWeapon->m_collision.m_active = 1;
	SlSimdMath::SlVector4 offset;
	SlSimdMath::SlVector4& o = offset;
	o = g_SlVector4_Zero;
	m_pWeapon->CheckCollision(0, offset, 0);
	const float beam = m_beamTime - dt;
	m_beamTime = beam;
	if (beam < 0.0f && GetSurfaceSetup() != 0)
	{
		MoveOrLeave();
	}
}

WeaponObject_UFO::WeaponObject_UFO()
{
	m_pWeapon = 0;
	Reset();
}

void WeaponObject_UFO::Update(float dt)
{
	if (m_pWeapon == 0 || m_pWeapon->m_pAnimation == 0)
	{
		return;
	}
	UpdateNavTracker();
	UpdateTargeting(dt);
	switch (m_state)
	{
	case UFOState_GoToEntrance:
		UpdateState_GoToEntrance(dt);
		break;
	case UFOState_Triggered:
		UpdateState_TriggerBeam(dt);
		break;
	default:
		break;
	}
	UpdateMovement(dt);
	UpdateAnimation(dt);
}

WeaponSetup_UFO WeaponObject_UFO::m_Setup[2];  // 0x00C4CEB8

void WeaponObject_UFO::AddEffects()
{
}
