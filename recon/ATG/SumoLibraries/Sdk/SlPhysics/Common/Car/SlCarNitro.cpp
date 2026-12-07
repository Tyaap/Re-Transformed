// The nitro boost (the controls' boost, held while it falls off over the setup's fall-off time)
// blends in the setup's engine torque, extra drag and forward grip multiples, and the wheels'
// least anti-pitch towards the most of the setup's and the wheels' suspension anti-pitch.
#include "CarAerodynamics.h"
#include "CarDriveLine.h"
#include "CarEngine.h"
#include "SlPhysics/Common/Car/SlCarNitro.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Car/SlCarControls.h"

CarNitro::~CarNitro()
{
	m_pCar = 0;
}

void CarNitro::CalcAndApplyForces(float dt)
{
	CarPhysics* const car = m_pCar;
	const CarNitroConfig& config = car->m_pSetup->m_nitro;
	if (config.m_mBAllowNitro == 0)
	{
		return;
	}
	const float torqueMul = config.m_mFTorqueMul;
	const float fallOffTime = config.m_mFFallOffTime;
	const float dragMul = config.m_mFExtraDragMul;
	const float gripMul = config.m_mFLongitudinalGripMultiple;
	float antiPitch = config.m_mFAntiPitch;
	const float pressed = car->m_pControls->m_boost;
	const float boost = m_boostTime > pressed ? m_boostTime : pressed;
	m_boostTime = boost;
	const float off = 1.0f - boost;
	const float grip = off + boost * gripMul;
	CarEngine* const engine = car->m_pDriveLine->m_pEngine;
	engine->m_boostTorqueScale = off + torqueMul * boost;
	engine->CalculateIdleThrottle();
	m_pCar->m_pAerodynamics->m_dragMul = boost * dragMul + off;
	float forwardGrip = 1.0f;
	float minAntiPitch = 0.0f;
	if (m_boostTime > 0.0f)
	{
		CarWheel* const* const wheels = m_pCar->m_pWheels;
		const CarWheelSetup* setup = 0;
		for (unsigned int wheel = 0; wheel < 4; ++wheel)
		{
			setup = wheels[wheel]->m_pSetup;
			if (!(antiPitch > setup->m_suspension.m_mFAntiPitch))
			{
				antiPitch = setup->m_suspension.m_mFAntiPitch;
			}
		}
		minAntiPitch = m_boostTime * antiPitch + setup->m_suspension.m_mFAntiPitch * off;
		forwardGrip = grip;
		if (fallOffTime == 0.0f || (m_boostTime -= dt / fallOffTime) < 0.0f)
		{
			m_boostTime = 0.0f;
		}
	}
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		m_pCar->m_pWheels[wheel]->m_minAntiPitch = minAntiPitch;
		m_pCar->m_pWheels[wheel]->m_forwardGripMul = forwardGrip;
	}
}
