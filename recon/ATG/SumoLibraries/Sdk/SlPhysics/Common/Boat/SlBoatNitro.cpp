// The nitro takes the controls' boost (no more than the throttle) and fades out over the setup's
// fall-off time once released; while on it scales the motor's thrust and torque, the buoyancy's drag
// and the motor's least anti pitch (towards the larger of the motor's and the nitro's).
//
// Calling convention: whole-program optimisation passes the nitro in EDX; written as an ordinary
// member (differs by design).
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Boat/SlBoatControls.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlPhysics/Common/Boat/SlBoatNitro.h"
#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "BoatSetup.h"

void BoatNitro::CalcForces(float dt)
{
	const BoatNitroSetup* const setup = m_pSetup;
	if (setup->m_mBAllowNitro == 0)
	{
		return;
	}
	BoatPhysics* const boat = m_pBoat;
	const BoatControls* const controls = boat->m_pControls;
	const float throttle = controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist;
	const float boost = controls->m_boost < throttle ? controls->m_boost : throttle;
	const float amount = m_amount > boost ? m_amount : boost;
	m_amount = amount;
	const float fallOffTime = setup->m_mFFallOffTime;
	float thrustMul = 1.0f;
	float dragMul = 1.0f;
	float antiPitch = 0.0f;
	if (0.0f < amount)
	{
		const BoatSetup* const boatSetup = boat->m_pSetup;
		const float rest = 1.0f - amount;
		thrustMul = rest + amount * setup->m_mFPropForceMul;
		dragMul = setup->m_mFDragMul * amount + rest;
		const float motorAntiPitch = boatSetup->m_outboardMotor.m_mFAntiPitch;
		antiPitch = amount * (motorAntiPitch > setup->m_mFAntiPitch ? motorAntiPitch : setup->m_mFAntiPitch) + boatSetup->m_outboardMotor.m_mFAntiPitch * rest;
		if (0.0f < fallOffTime)
		{
			const float left = amount - dt / fallOffTime;
			m_amount = left;
			if (left < 0.0f)
			{
				m_amount = 0.0f;
			}
		}
		else
		{
			m_amount = 0.0f;
		}
	}
	boat->m_pMotor->m_thrustMul = thrustMul;
	m_pBoat->m_pMotor->m_torqueMul = thrustMul;
	m_pBoat->m_pBuoyancy->m_dragScale = dragMul;
	m_pBoat->m_pMotor->m_minAntiPitch = antiPitch;
}
