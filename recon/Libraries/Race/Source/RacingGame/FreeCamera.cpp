#include "FreeCamera.h"
#include <math.h>
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlPadChannelState.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

FreeCamera::FreeCamera() : ::SlCameraBase("Free_Camera")
{
	SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_rotation);
}

FreeCamera::~FreeCamera()
{
}

// The first pad flies the camera (the dt argument is not used; the clock's frame time is): the
// rotation's heading and bank (GetEulersFromQuaternion's, inlined) turn with the right stick
// (analogs 3 and 4, 2 radians a second, the bank kept within +-1.4707963), the left stick moves
// (analog 1 forwards, analog 0 sideways, 10 units a second; with button 0x4000 held analog 1 moves
// up instead). Analog 16 above a quarter is fast (8 and 40), analog 14 a quarter of the speed. The
// new rotation (GetQuaternionfromEulers', inlined, no attitude) moves the eye along its axes and
// the look-at point is one unit ahead.
void FreeCamera::OnUpdate(float)
{
	SlInputDevice* const pad = SlInput::GetInputDevice(0);
	float turnSpeed = 2.0f;
	float moveSpeed = 10.0f;
	if (pad == 0)
	{
		return;
	}
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
	float x = m_rotation.X();
	float y = m_rotation.Y();
	float z = m_rotation.Z();
	float w = m_rotation.W();
	float heading;
	float bank;
	const float test = x * 2.0f * y + w * (z * 2.0f);
	if (test >= 1.0f)
	{
		heading = atan2f(x, w) + atan2f(x, w);
		bank = 0.0f;
	}
	else if (test <= -1.0f)
	{
		heading = atan2f(x, w) * -2.0f;
		bank = 0.0f;
	}
	else
	{
		heading = atan2f(y * 2.0f * w - x * 2.0f * z, 1.0f - (y + y) * y - z * 2.0f * z);
		bank = atan2f(x * 2.0f * w - (y + y) * z, 1.0f - x * (x * 2.0f) - z * 2.0f * z);
	}
	if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[16] > 0.25f)
	{
		turnSpeed = 8.0f;
		moveSpeed = 40.0f;
	}
	if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[14] > 0.25f)
	{
		turnSpeed = turnSpeed * 0.25f;
		moveSpeed = moveSpeed * 0.25f;
	}
	heading = heading - pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[3] * turnSpeed * frameTime;
	bank = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[4] * turnSpeed * frameTime + bank;
	if (bank < -1.4707963f)
	{
		bank = -1.4707963f;
	}
	else if (bank > 1.4707963f)
	{
		bank = 1.4707963f;
	}
	float forward = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[1] * moveSpeed * frameTime;
	const float sideways = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[0] * moveSpeed * frameTime;
	float up = 0.0f;
	if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_repeating & SlGamepadButton_RightTrigger) != 0)
	{
		up = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[1] * moveSpeed * frameTime;
		forward = 0.0f;
	}
	{
		const float attitude = 0.0f;
		const float halfA = heading * 0.5f;
		const float halfC = attitude * 0.5f;
		const float halfB = bank * 0.5f;
		const float cA = cosf(halfA);
		const float cC = cosf(halfC);
		const float cB = cosf(halfB);
		const float sA = sinf(halfA);
		const float sC = sinf(halfC);
		const float sB = sinf(halfB);
		const float cAcC = cA * cC;
		const float sCsA = sC * sA;
		const float qw = cB * cAcC - sB * sCsA;
		const float qx = cB * sCsA + sB * cAcC;
		const float sCcA = sC * cA;
		const float sAcC = sA * cC;
		const float qy = sB * sCcA + cB * sAcC;
		const float qz = cB * sCcA - sB * sAcC;
		SlSimdMath::Normalise4(SlSimdMath::SlVec(qx, qy, qz, qw)).Store(&m_rotation.X());
	}
	x = m_rotation.X();
	y = m_rotation.Y();
	z = m_rotation.Z();
	w = m_rotation.W();
	const float x2 = x + x;
	const float y2 = y + y;
	const float z2 = z + z;
	const float xx = x2 * x;
	const float xy = y2 * x;
	const float xz = z2 * x;
	const float wx = w * x2;
	const float wy = w * y2;
	const float wz = w * z2;
	const float yy = y2 * y;
	const float yz = z2 * y;
	const float zz = z2 * z;
	// the rotation's rows (side, up and ahead) and the move along them
	using namespace SlSimdMath;
	const SlVec side(1.0f - (yy + zz), xy + wz, xz - wy, 0.0f);
	const SlVec upward(xy - wz, 1.0f - (xx + zz), yz + wx, 0.0f);
	const SlVec ahead(wy + xz, yz - wx, 1.0f - (yy + xx), 0.0f);
	const SlVec move(-sideways, up, forward, 0.0f);
	(SplatY(move) * upward + SplatX(move) * side + SplatZ(move) * ahead + SlVec(m_info.m_position)).Store(&m_info.m_position.X());
	(ahead + SlVec(m_info.m_position)).Store(&m_info.m_lookAt.X());
}
