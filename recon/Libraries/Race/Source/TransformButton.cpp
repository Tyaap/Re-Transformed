#include "GameDatabase.h"
#include "RacerParams.h"
#include "SeCore/Common/SeDebugRenderManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "TransformButton.h"
#include "GenHashTable_GameHashes.h"
#include "Racer.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlInput/Common/SlPadChannelState.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "VehicleAudioTweaks.h"
#include <string.h>
#include <stdio.h>
#include "SeCore/Common/SeTickRate.h"

// a transform prompt trigger names the vehicle to prompt for, unless one is pending.
void TransformButton::RequestPrompt(unsigned int prompt)
{
	if (m_pending == 0)
	{
		m_pending = 1;
		m_target = prompt;
	}
}

void TransformButton::InitialiseService()
{
}

// 0x00609E50
void TransformButton::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

bool TransformButton::DoTransform()
{
	// three m_target forms are swapped for the form they stand for
	if (m_target == HASH_TransformBoatPrompt)
	{
		m_target = HASH_TransformBoat;
	}
	else if (m_target == HASH_TransformCarPrompt)
	{
		m_target = HASH_TransformCar;
	}
	else if (m_target == HASH_TransformPlanePrompt)
	{
		m_target = HASH_TransformPlane;
	}
	Racer* const racer = m_pRacer;
	racer->InitialiseTransform(static_cast<int>(m_target));
	const float time = m_timer;
	if (m_pending != 0)
	{
		m_pending = 0;
		m_timer = 0.0f;
		m_target = 0;
	}
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	if (params->m_transformGate.m_startBoostSec <= time && time <= params->m_transformGate.m_endBoostSec)
	{
		return 1;
	}
	if (params->m_transformGate.m_totalTime < time)
	{
		DoSlowdown();
		if (GameDatabase::m_pRacerParams->m_transformGate.m_respotOnFail != 0)
		{
			m_pRacer->RequestRespot(7, eDriveMode_Any, 0xFFFFFFFF);
		}
	}
	if (GameDatabase::m_pRacerParams->m_transformGate.m_slowAfterBoost != 0
		&& GameDatabase::m_pRacerParams->m_transformGate.m_endBoostSec < m_timer)
	{
		DoSlowdown();
	}
	return 0;
}

// no transform pending and no hold time
TransformButton::TransformButton()
{
	m_stepped = 0;
	m_timer = 0.0f;
	m_pRacer = 0;
	m_pending = 0;
}

// the racer slowed down, heavily
void TransformButton::DoSlowdown()
{
	SlowdownSeverity heavy;
	heavy.m_value = SlowdownSeverity::kSeverity_Heavy;
	m_pRacer->StartRacerSlowDown(heavy, 0, SlowdownOriginator_None);
}

TransformButton::~TransformButton()
{
}

// Not in the original: a physics step (Racer_StepServices)
void TransformButton::StepService(float dt)
{
	m_stepped = 1;
	if (m_pRacer != 0 && m_pending != 0)
	{
		++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_Other];
	}
	AdvanceService(dt);
}

void TransformButton::UpdateService(float dt)
{
	if (m_stepped != 0)
	{
		m_stepped = 0;
		return;
	}
	if (m_pRacer != 0 && m_pending != 0)
	{
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_Other];
	}
	AdvanceService(dt);
}

// while a transform is pending for the racer its timer
// runs; at the racer parameters' transform delay the racer transforms.
// (the original's UpdateService)
void TransformButton::AdvanceService(float dt)
{
	if (m_pRacer == 0 || m_pending == 0)
	{
		return;
	}
	m_timer = m_timer + dt;
	if (GameDatabase::m_pRacerParams->m_transformGate.m_totalTime <= m_timer)
	{
		DoTransform();
	}
}

void TransformButton::Render()
{
	Racer* const racer = m_pRacer;
	if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote)
	{
		const SlInputDevice* const device = racer->GetGamepad();
		if (device != 0)
		{
			const SlPadChannelState* const channels = device->m_pPadChannels;
			if ((channels[device->GetCleanedFocusChannelRead(10)].m_held & SlGamepadButton_LeftThumb) != 0
				&& (channels[device->GetCleanedFocusChannelRead(10)].m_held & SlGamepadButton_RightThumb) != 0)
			{
				const SlSimdMath::SlVector4 at = racer->GetPhysPosition();
				float x = 400.0f;
				float y = 200.0f;
				char text[256];  // (32 in the original: too short for most positions)
				sprintf_s(text, sizeof(text), "%.3f,%.3f,%.3f,%.3f", static_cast<double>(at[0]), static_cast<double>(at[1]), static_cast<double>(at[2]), static_cast<double>(at[3]));
				const SlColourRGBA colour = SlColourStatic<SlColourRGBA>::YELLOW;
				const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
				SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, text, colour, 16, 2.0f, 2.0f);
			}
		}
	}
	if (m_pending != 0 && m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote)
	{
		char vehicle[8] = "";
		const unsigned int target = m_target;
		if (target == HASH_TransformBoatPrompt)
		{
			strcpy(vehicle, "BOAT");
		}
		else if (target == HASH_TransformCarPrompt)
		{
			strcpy(vehicle, "CAR");
		}
		else if (target == HASH_TransformPlanePrompt)
		{
			strcpy(vehicle, "PLANE");
		}
		const float timer = m_timer;
		char text[64];
		float x = 400.0f;
		float y = 400.0f;
		sprintf_s(text, sizeof(text), "(A) - %s %.1f", vehicle, static_cast<double>(GameDatabase::m_pRacerParams->m_transformGate.m_totalTime - timer));
		SlColourRGBA colour = SlColourStatic<SlColourRGBA>::YELLOW;
		const float windowStart = GameDatabase::m_pRacerParams->m_transformGate.m_startBoostSec;
		const float windowEnd = GameDatabase::m_pRacerParams->m_transformGate.m_endBoostSec;
		if (timer >= windowStart && timer <= windowEnd)
		{
			colour = SlColourStatic<SlColourRGBA>::GREEN;
		}
		else if (windowEnd < timer && GameDatabase::m_pRacerParams->m_transformGate.m_slowAfterBoost != 0)
		{
			colour = SlColourStatic<SlColourRGBA>::RED;
		}
		const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
		SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, text, colour, 16, 3.0f, 6.0f);
	}
}
