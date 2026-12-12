// The quaternion of three Euler angles a, b, c (radians; halves taken): with the half-angle
// sines and cosines sA, cA, sB, cB, sC, cC
//   x = cB sC sA + sB cA cC,  y = sB sC cA + cB sA cC,  z = cB sC cA - sB sA cC,
//   w = cB cA cC - sB sC sA,
// normalised (zero below a squared length of 1e-20).
//
// The quaternion is written as four floats (x, y, z, w).
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentEulerInstance.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlCameraComponentCommonClass.h"
#include "SlMaths/Common/SlQuaternion.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

float g_FreeLookDebugX;  // 0x00EC1FC0
float g_FreeLookDebugY;  // 0x00EC1FC4

void SlCameraComponentEulerInstance::GetQuaternionfromEulers(SlSimdMath::SlQuaternion& result, float a, float b, float c)
{
	const float halfA = a * 0.5f;
	const float cA = cosf(halfA);
	const float halfC = c * 0.5f;
	const float cC = cosf(halfC);
	const float halfB = b * 0.5f;
	const float cB = cosf(halfB);
	const float sA = sinf(halfA);
	const float sC = sinf(halfC);
	const float sB = sinf(halfB);
	const float w = cB * (cA * cC) - sB * (sC * sA);
	const float x = cB * (sC * sA) + sB * (cA * cC);
	const float y = sB * (sC * cA) + cB * (sA * cC);
	const float z = cB * (sC * cA) - sB * (sA * cC);
	SlSimdMath::Normalise4(SlSimdMath::SlVec(x, y, z, w)).Store(&result.X());
}

void SlCameraComponentEulerInstance::GetEulersFromQuaternion(const SlSimdMath::SlQuaternion& quaternion, float& heading, float& attitude, float& bank)
{
	const SlSimdMath::SlVector4& q = quaternion;
	const float x = q[0], y = q[1], z = q[2], w = q[3];
	const float test = x * 2.0f * y + w * (z * 2.0f);
	if (test >= 1.0f)
	{
		attitude = kHalfPi;
		heading = atan2f(x, w) + atan2f(x, w);
		bank = 0.0f;
		return;
	}
	if (test <= -1.0f)
	{
		attitude = -kHalfPi;
		heading = static_cast<float>(atan2f(x, w) * -2.0);
		bank = 0.0f;
		return;
	}
	attitude = asinf(test);
	heading = atan2f(static_cast<float>(y * 2.0 * w - x * 2.0 * z), static_cast<float>(1.0 - (y + y) * y - z * 2.0 * z));
	bank = atan2f(static_cast<float>(x * 2.0 * w - (y + y) * z), static_cast<float>(1.0 - x * (x * 2.0) - z * 2.0 * z));
}

void SlCameraComponentEulerInstance::Update(float dt, const SlCameraSubject* subject, unsigned int reset,
	const SlCameraComponentEulerDef& def, const SlSimdMath::SlVector4& upVector)
{
	using namespace SlSimdMath;
	if (reset != 0)
	{
		m_lean = 0.0f;
	}
	SlVector4 flat;
	SlMatrix4A frame;
	const SlVec axisX = SlVec(subject->m_transform.row[0]);
	const SlVec axisY = SlVec(subject->m_transform.row[1]);
	const SlVec velocity = SlVec(subject->m_velocity);
	const SlVec axisZ = SlVec(subject->m_transform.row[2]);
	axisX.Store(frame.r0);
	// the velocity without its part along the subject's up axis, and the speed (mph) along its forward axis
	flat = velocity - SplatX(Dot3(velocity, axisY)) * axisY;
	const float speed = static_cast<float>(Dot3(axisZ, SlVec(flat)).X() * static_cast<double>(kMetresPerSecondToMph));
	axisY.Store(frame.r1);
	axisZ.Store(frame.r2);
	m_speed = speed;
	const float fast = def.m_fVelForNormalBlendMPH;
	float fraction = 0.0f;
	if (speed > fast)
	{
		fraction = 1.0f;
	}
	else if (speed > 1.0f && fast > 1.0f)
	{
		fraction = (speed - 1.0f) / (fast - 1.0f);
	}
	float blend = (1.0f - fraction) * def.m_fVelocityBlendLowSpeed + def.m_fVelocityBlend * fraction;
	blend = blend < 0.0f ? 0.0f : (blend > 1.0f ? 1.0f : blend);
	if (subject->m_drifting != 0)
	{
		blend = def.m_fVelocityBlendDrift;
	}
	if (blend > 0.0f)
	{
		const SlVector4 own = QuaternionFromRows(frame.AsMatrix4());
		const SlVec forward = Normalise3(SlVec(flat));
		forward.Store(frame.r2);
		const SlVec side = Normalise3(Cross3(SlVec(frame.r1), forward));
		side.Store(frame.r0);
		Normalise3(Cross3(forward, side)).Store(frame.r1);
		const SlVec follow = QuaternionFromRows(frame.AsMatrix4());
		float cosine = Dot4(follow, SlVec(own)).X();
		SlVec from = SlVec(own);
		if (cosine < 0.0f)
		{
			cosine = -cosine;
			from = SlVec::Zero() - SlVec(own);
		}
		float toFollow;
		float toOwn;
		if (cosine >= kSlerpLimit)
		{
			toOwn = 1.0f - blend;
			toFollow = blend;
		}
		else
		{
			const float angle = acosf(cosine);
			const float inverse = 1.0f / sinf(angle);
			toOwn = sinf((1.0f - blend) * angle) * inverse;
			toFollow = sinf(angle * blend) * inverse;
		}
		const SlVec part = SlVec::Splat(toOwn) * from;
		part.Store(m_target);
		(SlVec::Splat(toFollow) * follow + part).Store(m_target);
	}
	else
	{
		QuaternionFromRows(frame.AsMatrix4()).Store(m_target);
	}
	GetEulersFromQuaternion(SlQuaternion::At(m_target), m_rawHeading, m_rawAttitude, m_rawBank);

	// roll towards the up vector, plus the lean
	const SlVec up = SlVec(upVector);
	const SlVec ahead = SlVec(frame.r2);
	const SlVec side = Normalise3(Cross3(ahead, up));
	const SlVec level = Normalise3(Cross3(side, ahead));
	float cosine = Dot3(level, SlVec(frame.r0)).X();
	const unsigned int sideUp = Dot3(side, SlVec(frame.r1)).X() >= 0.0f ? 1u : 0u;
	const unsigned int upsideDown = Dot3(up, SlVec(frame.r1)).X() < 0.0f ? 1u : 0u;
	if (!(cosine >= -1.0f))
	{
		cosine = -1.0f;
	}
	else if (cosine > 1.0f)
	{
		cosine = 1.0f;
	}
	const float sign = upsideDown != 0 && sideUp != 0 ? -1.0f : 1.0f;
	const float angle = static_cast<float>(acosf(cosine) * sign - kHalfPi);
	const float roll = (1.0f - def.m_fRollFraction) * angle;
	const float speed2 = static_cast<float>(Dot3(SlVec(frame.r2), SlVec(flat)).X() * static_cast<double>(kMetresPerSecondToMph));
	float fade = 1.0f;
	if (def.m_fRollFwdSpeedForMaxRoll > 0.0f)
	{
		fade = speed2 / def.m_fRollFwdSpeedForMaxRoll;
		fade = fade < 0.0f ? 0.0f : (fade > 1.0f ? 1.0f : fade);
	}
	// a 60 Hz step's blends for a step dt long (SeTickRate; at 60 Hz the original rate * dt and dt * 60 * amount)
	const float n = SeTickRate::NForDt(dt);
	const float lean = static_cast<float>(def.m_fRollAngleFromSteering * kDegreesToRadians * subject->m_steer * fade - m_lean) *
		(n == 1.0f ? def.m_fRollRadsSec * dt : SeTickRate::Fraction(def.m_fRollRadsSec / 60.0f, n)) +
		m_lean;
	m_lean = lean;
	const float half = static_cast<float>((lean + roll) * 0.5);
	QuaternionProduct(QuaternionAxisAngle(SlVec(frame.r2), half), SlVec(m_target)).Store(m_target);

	if (reset == 0)
	{
		float lagHeading = subject->m_lagBlend + (n == 1.0f ? dt * 60.0f * def.m_fYawFrameLerpAmount : SeTickRate::Fraction(def.m_fYawFrameLerpAmount, n));
		lagHeading = lagHeading < 0.0f ? 0.0f : (lagHeading > 1.0f ? 1.0f : lagHeading);
		float lagOther = (n == 1.0f ? dt * 60.0f * def.m_fPitchFrameLerpAmount : SeTickRate::Fraction(def.m_fPitchFrameLerpAmount, n)) + subject->m_lagBlend;
		lagOther = lagOther < 0.0f ? 0.0f : (lagOther > 1.0f ? 1.0f : lagOther);
		SlVec c0, c1, c2;
		QuaternionRows(SlQuaternion::At(m_target), c0, c1, c2);
		SlVec current0, current1, current2;
		current0 = Normalise3(c0);
		const SlVec currentSecond = Normalise3(c1);
		current2 = Cross3(current0, currentSecond);
		current1 = Cross3(current2, current0);
		SlVec p0, p1, p2;
		QuaternionRows(SlQuaternion::At(m_previousRotation), p0, p1, p2);
		SlMatrix4A previous;
		SlVec previous0, previous1, previous2;
		previous0 = Normalise3(p0);
		const SlVec previousSecond = Normalise3(p1);
		previous2 = Cross3(previous0, previousSecond);
		previous1 = Cross3(previous2, previous0);
		previous0.Store(previous.r0);
		previous1.Store(previous.r1);
		previous2.Store(previous.r2);
		// the change from the previous frame (its transpose times the current one)
		__m128 t0 = previous0.m;
		__m128 t1 = previous1.m;
		__m128 t2 = previous2.m;
		__m128 t3 = SlVec(g_SlVector4_WAxis).m;
		_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
		(SplatY(SlVec(t0)) * current1 + SplatX(SlVec(t0)) * current0 + SplatZ(SlVec(t0)) * current2).Store(frame.r0);
		(SplatY(SlVec(t1)) * current1 + SplatX(SlVec(t1)) * current0 + SplatZ(SlVec(t1)) * current2).Store(frame.r1);
		(SplatY(SlVec(t2)) * current1 + SplatX(SlVec(t2)) * current0 + SplatZ(SlVec(t2)) * current2).Store(frame.r2);
		const SlVector4 delta = QuaternionFromRows(frame.AsMatrix4());
		float heading, attitude, bank;
		GetEulersFromQuaternion(SlQuaternion::At(delta), heading, attitude, bank);
		GetQuaternionfromEulers(SlQuaternion::At(m_target), heading * lagHeading, bank * lagOther, attitude * lagOther);
		SlVec l0, l1, l2;
		QuaternionRows(SlQuaternion::At(m_target), l0, l1, l2);
		(SplatY(SlVec(previous.r0)) * l1 + SplatX(SlVec(previous.r0)) * l0 + SplatZ(SlVec(previous.r0)) * l2).Store(frame.r0);
		(SplatY(SlVec(previous.r1)) * l1 + SplatX(SlVec(previous.r1)) * l0 + SplatZ(SlVec(previous.r1)) * l2).Store(frame.r1);
		(SplatY(SlVec(previous.r2)) * l1 + SplatX(SlVec(previous.r2)) * l0 + SplatZ(SlVec(previous.r2)) * l2).Store(frame.r2);
		QuaternionFromRows(frame.AsMatrix4()).Store(m_target);
		Normalise4(SlVec(m_target)).Store(m_target);
	}
	GetEulersFromQuaternion(SlQuaternion::At(m_target), m_heading, m_attitude, m_bank);
	m_previousRotation = m_target;
}

void SlCameraComponentEulerInstance::UpdateFreeLook(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& eye,
	const SlSimdMath::SlVector4& pivot, SlSimdMath::SlVector4& target,
	SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& axis)
{
	const SlCameraSubject* const subject = common.m_pSubject;
	m_angle = 0.0f;
	if (subject->m_lookBehind != 0 && subject->m_lookingBack == 0)
	{
		m_angle = static_cast<float>(m_angle + kPi);
	}
	const float x = subject->m_twist + g_FreeLookDebugX;
	const float y = subject->m_twistTan + g_FreeLookDebugY;
	if (subject->m_lookingBack == 0 && (fabsf(x) > 0.01f || fabsf(y) > 0.01f))
	{
		m_angle = atan2f(-x, y) + m_angle;
	}
	using namespace SlSimdMath;
	const float half = static_cast<float>(m_angle * 0.5);
	const SlVector4 q = QuaternionAxisAngle(SlVec(axis), half);
	SlVec r0, r1, r2;
	QuaternionRows(q, r0, r1, r2);
	const SlVec p = SlVec(pivot);
	const SlVec eyeOffset = SlVec(eye) - p;
	const SlVec u = SlVec(up);
	(SplatY(u) * r1 + SplatX(u) * r0 + SplatZ(u) * r2).Store(up);
	const SlVec targetOffset = SlVec(target) - p;
	(SplatY(targetOffset) * r1 + SplatX(targetOffset) * r0 + SplatZ(targetOffset) * r2 + SlVec(pivot)).Store(target);
	(SplatY(eyeOffset) * r1 + SplatX(eyeOffset) * r0 + SplatZ(eyeOffset) * r2 + SlVec(pivot)).Store(eye);
}
