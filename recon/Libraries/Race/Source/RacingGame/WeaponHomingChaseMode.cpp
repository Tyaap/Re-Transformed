#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponHomingChaseMode.h"
#include "WeaponObject.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include <stdio.h>
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

namespace
{
	const float kSteeringDeadZone = 0.01f;
	const double kPerHour = 0.00027777778f;
}

extern const SlSimdMath::SlVector4 g_SlVector4_ZAxis(0.0f, 0.0f, 1.0f, 0.0f);                    // 0x00AA27B0 (0, 0, 1, 0)

// The default tuning, before the XML is read.
WeaponSetupChaseMode::WeaponSetupChaseMode()
{
	m_targetSpeedMod = 1.5f;
	m_minSpeedMph = 0.0f;
	m_maxSpeedMph = 200.0f;
	m_activationRange = 20.0f;
	m_accn = 550.0f;
	m_dccn = 550.0f;
	m_yawTurnMinSpeed = 0.050265487f;
	m_yawTurnMaxSpeed = kPi;
	m_turnModTime = 3.0f;
	m_turnDccnMaxDist = 20.0f;
	m_turnDccn = 1000.0f;
	m_turnDccnAngle = 0.1f;
	m_turnDccnMaxTime = 6.0f;
	m_maxTimeOutOfFOV = 1.0f;
	m_halfAngle = kQuarterPi;
	m_targetFOVMaxDistance = 10.0f;
}

// The homing weapons' chase mode: WeaponSetupChaseMode::Serialise saves the tuning under
// a caller supplied prefix ("<Prefix>_ChaseActivationRange", "..._ChaseTargetSpeedMod", the speed,
// acceleration, yaw turn and turn deceleration values, ...); the runtime part follows below.
// The generated classes have no member names for these
// values, so they are reached by offset (At); the XML names are the original strings.

void WeaponSetupChaseMode::Serialise(char* name, SlXMLAttribute* parent, unsigned int flags)
{
	char key[256];
	sprintf_s(key, sizeof(key), "%s_ChaseActivationRange", name);
	SlXML::AccessF32(parent, key, &m_activationRange, flags, 0.0f, 500.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTargetSpeedMod", name);
	SlXML::AccessF32(parent, key, &m_targetSpeedMod, flags, 0.0f, 5.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseMinSpeedMPH", name);
	SlXML::AccessF32(parent, key, &m_minSpeedMph, flags, 0.0f, 300.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseMaxSpeedMPH", name);
	SlXML::AccessF32(parent, key, &m_maxSpeedMph, flags, 0.0f, 300.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseAccn", name);
	SlXML::AccessF32(parent, key, &m_accn, flags, 0.0f, 15000.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseDccn", name);
	SlXML::AccessF32(parent, key, &m_dccn, flags, 0.0f, 60000.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseYawTurnMinSpeed", name);
	SlXML::AccessF32(parent, key, &m_yawTurnMinSpeed, flags, 0.0f, 50.265484f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseYawTurnMaxSpeed", name);
	SlXML::AccessF32(parent, key, &m_yawTurnMaxSpeed, flags, 0.0f, 50.265484f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTurnModTime", name);
	SlXML::AccessF32(parent, key, &m_turnModTime, flags, 0.0f, 30.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTurnDccnAngle", name);
	SlXML::AccessF32(parent, key, &m_turnDccnAngle, flags, 0.0f, kHalfPi, 0.0001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTurnDccn", name);
	SlXML::AccessF32(parent, key, &m_turnDccn, flags, 0.0f, 15000.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTurnDccnMaxTime", name);
	SlXML::AccessF32(parent, key, &m_turnDccnMaxTime, flags, 0.0f, 500.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTurnDccnMaxDist", name);
	SlXML::AccessF32(parent, key, &m_turnDccnMaxDist, flags, 0.0f, 500.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseMaxTimeOutOfFOV", name);
	SlXML::AccessF32(parent, key, &m_maxTimeOutOfFOV, flags, 0.0f, 10.0f, 0.001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTargetFOV", name);
	SlXML::AccessF32(parent, key, &m_halfAngle, flags, 0.0f, kHalfPi, 0.0001f);
	sprintf_s(key, sizeof(key), "%s_ChaseTargetFOVMaxDistance", name);
	SlXML::AccessF32(parent, key, &m_targetFOVMaxDistance, flags, 0.0f, 100.0f, 0.0001f);
}

// the field of view test starts again (a member, no PC copy)
void WeaponHomingChaseMode::ResetFOVTest()
{
	m_seenInFOV = 0;
	m_timeOutOfFOV = 0.0f;
	m_forcedActive = 0;
}

SlSimdMath::SlVector4 WeaponHomingChaseMode::CalcTurnBraking(float dt)
{
	using namespace SlSimdMath;
	const __m128 one = _mm_set_ss(1.0f);
	SlSimdFloat distance;
	SlVec(one).Store(distance);
	const __m128 maxDistance = _mm_set_ss(m_setup.m_turnDccnMaxDist);
	if (AllLess(SplatX(SlVec(m_targetDistance)), SplatX(maxDistance)))
	{
		distance = m_targetDistance;
		distance.m_value = _mm_div_ps(distance.m_value, maxDistance);
	}
	const __m128 braking = _mm_mul_ps(_mm_sub_ps(one, distance.m_value), _mm_set_ss(m_setup.m_turnDccn));
	__m128 fade = _mm_set_ss(0.0f);
	const __m128 activeTime = _mm_set_ss(m_activeTime);
	const __m128 maxTime = _mm_set_ss(m_setup.m_turnDccnMaxTime);
	if (AllLess(SplatX(activeTime), SplatX(maxTime)))
	{
		fade = _mm_sub_ps(one, _mm_div_ps(activeTime, maxTime));
	}
	const float scale = static_cast<float>(-(_mm_cvtss_f32(braking) * static_cast<double>(kMphToMetresPerSecond) * kPerHour * dt));
	return SlSimdMath::SlVec(_mm_mul_ps(_mm_set_ss(scale), fade));
}

// a point in the weapon's space is in view when it is not beyond the view distance (z) and lies
// behind all four view planes
int WeaponHomingChaseMode::IsPointInFOV(const SlSimdMath::SlVector4& point)
{
	using namespace SlSimdMath;
	const SlVec v(point);
	if ((MoveMask(CmpLt(SlVec::Splat(m_setup.m_targetFOVMaxDistance), v)) & 4) != 0)
	{
		return false;
	}
	const SlVec direction = Normalise3(v);
	const SlVec zero = SlVec::Zero();
	if (AllLess(zero, SplatX(Dot3(SlVec(m_planes[0]), direction))))
	{
		return false;
	}
	if (AllLess(zero, SplatX(Dot3(SlVec(m_planes[1]), direction))))
	{
		return false;
	}
	if (AllLess(zero, SplatX(Dot3(SlVec(m_planes[2]), direction))))
	{
		return false;
	}
	return !AllLess(zero, SplatX(Dot3(SlVec(m_planes[3]), direction)));
}

// the yaw turn speed grows from the minimum to the maximum over the turn time; the steering
// counts as settled once it is near zero, and the weapon brakes for a turn while it steers
// beyond the turn angle, is active and is not past the turn distance
void WeaponHomingChaseMode::UpdateSteering(float)
{
	float progress = m_activeTime / m_setup.m_turnModTime;
	if (progress < 0.0f)
	{
		progress = 0.0f;
	}
	else if (progress > 1.0f)
	{
		progress = 1.0f;
	}
	m_yawTurnSpeed = (m_setup.m_yawTurnMaxSpeed - m_setup.m_yawTurnMinSpeed) * progress
		+ m_setup.m_yawTurnMinSpeed;
	const float steering = fabsf(m_steering);
	if (steering < kSteeringDeadZone)
	{
		m_steeringSettled = 1;
	}
	if (m_steeringSettled != 0 && m_setup.m_turnDccnAngle < steering)
	{
		m_turnBraking = 1;
	}
	else
	{
		m_turnBraking = 0;
	}
	if (m_turnBraking != 0
		&& (SlSimdMath::AllLess(SlSimdMath::SlVec::Splat(m_setup.m_turnDccnMaxDist), SlSimdMath::SplatX(SlSimdMath::SlVec(m_targetDistance)))
			|| m_active == 0))
	{
		m_turnBraking = 0;
	}
}

void WeaponHomingChaseMode::UpdateVelocity(float dt)
{
	using namespace SlSimdMath;
	const SlVec maxStep(_mm_set_ss(static_cast<float>(m_setup.m_maxSpeedMph * static_cast<double>(kMphToMetresPerSecond) * dt)));
	const SlVec minStep(_mm_set_ss(static_cast<float>(m_setup.m_minSpeedMph * static_cast<double>(kMphToMetresPerSecond) * dt)));
	const SlVec accelerate(_mm_set_ss(static_cast<float>(m_setup.m_accn * static_cast<double>(kMphToMetresPerSecond) * kPerHour * dt)));
	const SlVec decelerate(_mm_set_ss(static_cast<float>(-(m_setup.m_dccn * static_cast<double>(kMphToMetresPerSecond) * kPerHour * dt))));
	const SlVec speedMod(_mm_set_ss(m_setup.m_targetSpeedMod));
	(SplatX(speedMod) * SlSimdMath::SlVec(m_pTarget->GetLinVelocity())).Store(m_targetStep);
	(SlVec::Splat(dt) * SlVec(m_targetStep)).Store(m_targetStep);
	const SlVec targetSpeed = Sqrt(LengthSq3(SlVec(m_targetStep)));
	const SlVec speed = Sqrt(LengthSq3(SlVec(m_velocity)));
	const SlVec weapon(m_pWeapon->m_position);
	const SlVec toTarget = SlVec(m_pTarget->GetPhysPosition()) - weapon;
	const SlVec inverse = SplatX(InvLength(LengthSq3(toTarget)));
	SlSimdFloat distance;
	(LengthSq3(toTarget) * inverse).Store(distance);
	m_targetDistance = distance;
	const SlVec direction = inverse * toTarget;

	SlVec newSpeed = speed;
	if (m_turnBraking != 0)
	{
		newSpeed = SlSimdMath::SlVec(CalcTurnBraking(dt)) + speed;
	}
	else
	{
		if (AllLess(SplatX(speed), SplatX(targetSpeed)))
		{
			newSpeed = speed + accelerate;
		}
		else if (AllLess(SplatX(targetSpeed), SplatX(speed)))
		{
			newSpeed = speed + decelerate;
		}
		if (AllLess(SplatX(newSpeed), SlVec(g_SlVector4_Zero)))
		{
			newSpeed = SlVec(_mm_set_ss(0.0f));
		}
	}
	if (AllLess(SplatX(maxStep), SplatX(newSpeed)))
	{
		newSpeed = maxStep;
	}
	else if (AllLess(SplatX(newSpeed), SplatX(minStep)))
	{
		newSpeed = minStep;
	}
	(SplatX(newSpeed) * direction + SlVec(g_SlVector4_Zero)).Store(m_velocity);
}

// the racer's position in the weapon's space
int WeaponHomingChaseMode::IsInFOV(Racer* racer)
{
	using namespace SlSimdMath;
	if (racer == 0)
	{
		return false;
	}
	const SlVector4 local = InverseTransformPoint(racer->GetPhysPosition(), m_matrix);
	return IsPointInFOV(local) != 0;
}

void WeaponHomingChaseMode::CalculateFOVPlanes()
{
	SlSimdMath::SlVec(g_SlVector4_XAxis).Store(m_planes[0]);
	SlSimdMath::SlVec(g_SlVector4_XAxis).Store(m_planes[1]);
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_planes[2]);
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_planes[3]);
	SlSimdMath::SlMatrix4 pitch;
	SlSimdMath::StoreIdentity(pitch);
	SlSimdMath::SlMatrix4 yaw;
	SlSimdMath::StoreIdentity(yaw);
	SlMatrix_RotateLocalY(m_setup.m_halfAngle, yaw);
	{
		const SlSimdMath::SlVec p(m_planes[0]);
		(SlSimdMath::SplatY(p) * SlSimdMath::SlVec(yaw.row[1]) + SlSimdMath::SplatX(p) * SlSimdMath::SlVec(yaw.row[0])
			+ SlSimdMath::SplatZ(p) * SlSimdMath::SlVec(yaw.row[2])).Store(m_planes[0]);
	}
	m_planes[1] = m_planes[0];
	SlSimdMath::SlVec mirror = SlSimdMath::Xor(SlSimdMath::SignMask(), SlSimdMath::SlVec(g_SlVector4_XAxis)) + SlSimdMath::SlVec(g_SlVector4_YAxis)
		+ SlSimdMath::SlVec(g_SlVector4_ZAxis);
	(mirror * SlSimdMath::SlVec(m_planes[1])).Store(m_planes[1]);
	SlMatrix_RotateLocalX(-m_setup.m_halfAngle, pitch);
	{
		const SlSimdMath::SlVec p(m_planes[2]);
		(SlSimdMath::SplatY(p) * SlSimdMath::SlVec(pitch.row[1]) + SlSimdMath::SplatX(p) * SlSimdMath::SlVec(pitch.row[0])
			+ SlSimdMath::SplatZ(p) * SlSimdMath::SlVec(pitch.row[2])).Store(m_planes[2]);
	}
	m_planes[3] = m_planes[2];
	mirror = SlSimdMath::Xor(SlSimdMath::SlVec(g_SlVector4_YAxis), SlSimdMath::SignMask()) + SlSimdMath::SlVec(g_SlVector4_XAxis)
		+ SlSimdMath::SlVec(g_SlVector4_ZAxis);
	(mirror * SlSimdMath::SlVec(m_planes[3])).Store(m_planes[3]);
}

void WeaponHomingChaseMode::SetTarget(Racer* racer)
{
	if (racer == 0 || racer != m_pLostTarget)
	{
		m_pTarget = racer;
	}
	Racer* const last = m_pLastTarget;
	m_pLastTarget = m_pTarget;
	if (last != m_pTarget)
	{
		ResetFOVTest();
	}
}

void WeaponHomingChaseMode::ForceActiveTarget(Racer* racer)
{
	m_forcedActive = 1;
	SetTarget(racer);
}

void WeaponHomingChaseMode::Reset()
{
	m_targetStep = g_SlVector4_Zero;
	m_yawTurnSpeed = kTwoPi;
	m_activeTime = 0.0f;
	m_velocity = g_SlVector4_Zero;
	m_steering = 0.0f;
	m_active = 0;
	m_pTarget = 0;
	m_turnBraking = 0;
	m_steeringSettled = 0;
	m_pLostTarget = 0;
	m_matrix = g_SlMatrix4_Identity;
	m_pLastTarget = 0;
	m_timeOutOfFOV = 0.0f;
	m_targetDistance = SlSimdMath::SlSimdFloat(0.0f);
	m_forcedActive = 0;
	m_seenInFOV = 0;
	CalculateFOVPlanes();
}

void WeaponHomingChaseMode::ForceTargetLost(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	m_pLostTarget = m_pTarget;
	SetTarget(0);
	m_forcedActive = 0;
}

// the target stays valid until it has been out of view (after having been seen) for longer
// than the setup allows
int WeaponHomingChaseMode::TargetStillValid(float dt)
{
	if (m_pTarget == 0)
	{
		return 0;
	}
	const int inView = IsInFOV(m_pTarget);
	if (inView == 1)
	{
		m_seenInFOV = 1;
		m_timeOutOfFOV = 0.0f;
	}
	if (m_seenInFOV == 1 && inView == 0)
	{
		m_timeOutOfFOV = m_timeOutOfFOV + dt;
	}
	return m_timeOutOfFOV > m_setup.m_maxTimeOutOfFOV ? 0 : 1;
}

// no target, the tracking data set up, then reset
WeaponHomingChaseMode::WeaponHomingChaseMode()
{
	m_pWeapon = 0;
	Reset();
}

void WeaponHomingChaseMode::UpdateActiveState(float dt, unsigned int& lost)
{
	if (m_pTarget == 0 || m_pWeapon == 0)
	{
		return;
	}
	if (TargetStillValid(dt) == 0)
	{
		ForceTargetLost(m_pTarget);
		lost = 1;
		return;
	}
	m_activeTime = dt + m_activeTime;
	UpdateVelocity(dt);
	UpdateSteering(dt);
}

// the chase starts once the target is within the activation range ahead (CalcDistToTarget); a target
// behind the weapon that was never seen is dropped
void WeaponHomingChaseMode::UpdateActivation(float, unsigned int& lost)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	Racer* const target = m_pTarget;
	if (target == 0)
	{
		m_active = 0;
		return;
	}
	const float distance = weapon->m_tracker.GetTrackDistToMetres(&target->m_lineTracker);
	if (distance < 0.0f && m_seenInFOV == 0)
	{
		m_active = 0;
		lost = 1;
		ForceTargetLost(m_pTarget);
		return;
	}
	if (distance < m_setup.m_activationRange || m_forcedActive != 0)
	{
		m_active = 1;
	}
}

// returns whether the activation dropped the target this frame
unsigned int WeaponHomingChaseMode::Update(float dt, const SlSimdMath::SlVector4& velocity, float steering,
	const SlSimdMath::SlMatrix4& matrix, unsigned int& lost)
{
	SlSimdMath::SlMat(matrix).Store(m_matrix);
	const int wasActive = m_active;
	unsigned int dropped = 0;
	UpdateActivation(dt, dropped);
	if (m_active != 0)
	{
		m_steering = steering;
		if (wasActive == 0)
		{
			m_velocity = velocity;
		}
		UpdateActiveState(dt, lost);
	}
	return dropped;
}
