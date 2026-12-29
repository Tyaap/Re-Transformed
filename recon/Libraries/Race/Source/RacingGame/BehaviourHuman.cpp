#include "BehaviourHuman.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/BehaviourAIBase.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "NovicePilotsAid.h"
#include "Libraries/Race/Source/ControlScheme.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include "Libraries/Race/Source/Inventory.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/TransformButton.h"
#include "WeaponLauncherManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeApp.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "NavTrackMarker.h"
#include "SlPhysics/Common/Shared/SlStuntDirection.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include <math.h>
#include <string.h>

class Message;

// A human driven racer's behaviour: leaving it drops the input power bits Tilt, Unknown8 and Unknown20 of
// SlInput::ms_uMasterPowerMask (OnEnter sets the last two), refreshes the input power and clears a word of the racer.

// Resetting flushes the assist state machine before the base reset.
void BehaviourHuman::Reset()
{
	m_stateMachine.Flush();
	BehaviourBase::Reset();
}

// The assist amounts of the racer's control scheme: they only apply to tilt or touch controls,
// the pilot aid's only while the user has the pilot aid on. Messages reach the assist state
// machine only while one of them is not zero.

namespace
{
	// the handling steer assist while tilt or touch controls are on (name guessed); AssistPedals, UpdateAssist and OnMsg use it
	inline float GetSteerAssist(const BehaviourHuman* behaviour)
	{
		if (behaviour->m_pRacer != 0
			&& (behaviour->m_pRacer->IsUsingTiltControls() || behaviour->m_pRacer->IsUsingTouchControls() != 0))
		{
			return behaviour->m_pRacer->GetHandlingParams()->m_steerAssist;
		}
		return 0.0f;
	}
}

float BehaviourHuman::GetPilotAidAssist() const
{
	if (m_pRacer != 0
			&& (m_pRacer->IsUsingTiltControls() || m_pRacer->IsUsingTouchControls() != 0))
	{
		const ::User* const user = m_pRacer->m_pUser;
		const float on = (user != 0 && user->m_controlOptions.m_pilotAid != 0) ? 1.0f : 0.0f;
		return m_pRacer->GetHandlingParams()->m_pilotAidAssist * on;
	}
	return 0.0f;
}

// With a tilt or touch assist the pedals are at least what the AI track state would press. Unless
// the racer is drifting: too slow to drift, or nearly straight on, the brake takes from the throttle.
void BehaviourHuman::AssistPedals(float* accel, float* brake, float steer)
{
	const BehaviourAIBase* const constState = static_cast<const BehaviourAIBase*>(m_stateMachine.m_pCurrent);
	BehaviourAIBase* const state = const_cast<BehaviourAIBase*>(constState);
	const float assistThrottle = state->GetThrottle() * GetSteerAssist(this);
	const float assistBrake = state->GetBrake() * GetSteerAssist(this);
	float newAccel = *accel;
	float newBrake = *brake;
	if (!(newAccel > assistThrottle))
	{
		newAccel = assistThrottle;
	}
	if (!(newBrake > assistBrake))
	{
		newBrake = assistBrake;
	}
	if (m_pRacer->IsHoldingDrift() == 0)
	{
		float minimumMph = 0.0f;
		if (m_pRacer->m_driveMode == eDriveMode_Car)
		{
			minimumMph = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pSetup->m_arcadeDrift.m_mFSpeedMinForDrifting;
		}
		else if (m_pRacer->m_driveMode == eDriveMode_Boat)
		{
			minimumMph = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pSetup->m_drift.m_mFMinSpeedForDriftMph;
		}
		const SlSimdMath::SlVector4* const heading = m_pRacer->GetPhysHeading();
		const float speed = Dot3(SlSimdMath::SlVec(&heading->X()), SlSimdMath::SlVec(m_pRacer->GetLinVelocity())).X();
		if (speed < minimumMph * kMphToMetresPerSecond || fabs(steer) < 0.2f)
		{
			newAccel = (1.0f - newBrake) * newAccel;
		}
	}
	*accel = newAccel;
	*brake = newBrake;
}

// a value and its time go in the ring, which remembers how many it holds
void BehaviourHumanInputHistory::Add(float value, float time)
{
	m_values[m_next] = value;
	m_times[m_next] = time;
	++m_next;
	if (m_next >= 240)
	{
		m_next = 0;
	}
	if (m_count < 240)
	{
		++m_count;
	}
}

// Walks the ring backwards until the window's time has passed: the average rate of change over
// the steps with a duration, and the spread of the values visited.
void BehaviourHumanInputHistory::GetRateAndRange(float window, float* rate, float* range)
{
	const unsigned int next = m_next;
	unsigned int index = next != 0 ? next - 1 : 239;
	float rateSum = 0.0f;
	unsigned int rated = 0;
	float highest = 0.0f;
	float lowest = 0.0f;
	unsigned int visited = 0;
	if (window > 0.0f)
	{
		float elapsed = 0.0f;
		do
		{
			if (index == next)
			{
				break;
			}
			const unsigned int previous = index != 0 ? index - 1 : 239;
			if (m_times[index] > 0.0f)
			{
				++rated;
				rateSum = (m_values[index] - m_values[previous]) / m_times[index] + rateSum;
			}
			if (visited == 0)
			{
				highest = m_values[index];
				lowest = m_values[index];
				if (!(highest > m_values[previous]))
				{
					highest = m_values[previous];
				}
				if (!(lowest < m_values[previous]))
				{
					lowest = m_values[previous];
				}
			}
			else
			{
				if (!(highest > m_values[index]))
				{
					highest = m_values[index];
				}
				if (!(lowest < m_values[index]))
				{
					lowest = m_values[index];
				}
			}
			elapsed += m_times[index];
			++visited;
			index = index != 0 ? index - 1 : 239;
		} while (elapsed < window);
	}
	*range = highest - lowest;
	*rate = rateSum / static_cast<float>(rated);
}

void BehaviourHuman::OnMsg(Message* message)
{
	if (GetSteerAssist(this) != 0.0f || GetPilotAidAssist() != 0.0f)
	{
		m_stateMachine.OnMsg(message);
	}
}

void BehaviourHuman::OnEnter()
{
	BehaviourBase::OnEnter();
	m_stateMachine.m_pOwnerObject = m_pRacer;
	SlInput::ms_uMasterPowerMask |= SlInput::kPower_Unknown8 | SlInput::kPower_Unknown20;
	SlInput::RefreshPower();
	m_idleTime = 0.0f;
	m_enterTimer = 0.0f;
	m_sideFlickArmed = 1;
	m_verticalFlickArmed = 1;
	::User* const user = m_pRacer->m_pUser;
	if (user == 0 || user->HasPassedTutorial(TUTORIAL_ACCELERATING) != 0)
	{
		m_tutorialHintTime = 0.0f;
		m_tutorialHintActive = 0;
	}
	else
	{
		m_tutorialHintActive = 1;
		m_tutorialHintTime = 3.0f;
	}
	m_stuntHeldTime = 0.0f;
	m_weaponTransforming = 0;
	Racer* const owner = m_pRacer;
	owner->m_pGhostLine->Init(owner);
	m_pRacer->m_replay = 1;
}

void BehaviourHuman::OnExit()
{
	SlInput::ms_uMasterPowerMask &= ~(SlInput::kPower_Tilt | SlInput::kPower_Unknown8 | SlInput::kPower_Unknown20);
	SlInput::RefreshPower();
	m_pRacer->m_replay = 0;
}

// While the racer steers by tilt or touch with an assist on, the AI track state of the racer's
// drive mode (car, plane or boat) runs along: no drift, the extra search mask on.
void BehaviourHuman::UpdateAssist()
{
	if (GetPilotAidAssist() == 0.0f && GetSteerAssist(this) == 0.0f)
	{
		return;
	}
	const Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	const StateBase* const current = m_stateMachine.m_pCurrent;
	const StateID currentId = current != 0 ? current->m_id : StateID_None;
	StateID target = StateID_None;
	switch (racer->m_driveMode)
	{
	case eDriveMode_Car:
		target = StateID_BehaviourAICarTrack;
		break;
	case eDriveMode_Plane:
		target = StateID_BehaviourAIPlaneTrack;
		break;
	case eDriveMode_Boat:
		target = StateID_BehaviourAIBoatTrack;
		break;
	}
	if (target != StateID_None && (currentId != target || currentId == StateID_None))
	{
		m_stateMachine.ReqGoto(target);
	}
	BehaviourAIBase* const ai = static_cast<BehaviourAIBase*>(m_stateMachine.m_pCurrent);
	if (ai != 0)
	{
		ai->SetDriftAllowed(0);
		ai->m_navCluster.m_useExtraSearchMask = 1;
		ai->m_mode = 1;
	}
	m_stateMachine.OnUpdate();
}

float BehaviourHuman_BlendAssistedInput(const RacerInputBlendSetup& setup, float& holdTime, float assist, float input,
	float scale, float* heldFor)
{
	float result = input;
	bool held = false;
	float sign = 1.0f;
	const bool active = !(assist * input < 0.0f);
	if (active)
	{
		sign = assist < 0.0f ? -1.0f : 1.0f;
		const float absInput = fabsf(input);
		const float absAssist = fabsf(assist);
		const float inputRatio = (absInput - setup.m_inputMin) / (setup.m_inputMax - setup.m_inputMin);
		const float inputWeight = inputRatio < 0.0f ? 0.0f : (inputRatio > 1.0f ? 1.0f : inputRatio);
		const float assistRatio = (absAssist - setup.m_assistMin) / (setup.m_assistMax - setup.m_assistMin);
		const float assistWeight = assistRatio < 0.0f ? 0.0f : (assistRatio > 1.0f ? 1.0f : assistRatio);
		const float width = assistWeight * inputWeight * scale * setup.m_bandWidth;
		const float low = absAssist - width * (1.0f - setup.m_bandBias);
		const float high = width * setup.m_bandBias + absAssist;
		if (low > absInput)
		{
			if (low > 0.0f)
			{
				result = absInput * (absAssist / low);
			}
		}
		else if (!(high < absInput))
		{
			held = true;
			result = absAssist;
		}
		else
		{
			result = absInput - (high - absAssist);
		}
		result = sign * result;
	}

	float dt = 0.0f;
	const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	if (physics->m_running != 0 || physics->m_singleStepDone != 0)
	{
		dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	}
	if (held)
	{
		holdTime = holdTime + dt;
		if (!(holdTime < setup.m_holdTime))
		{
			holdTime = setup.m_holdTime;
		}
		*heldFor = holdTime;
		return result;
	}
	holdTime = holdTime - dt;
	holdTime = holdTime > 0.0f ? holdTime : 0.0f;
	if (holdTime > 0.0f && *heldFor > 0.0f)
	{
		const float fade = holdTime / *heldFor;
		return assist * fade + result * (1.0f - fade);
	}
	*heldFor = 0.0f;
	return result;
}

void BehaviourHuman::BlendFlightWithAssist(float* steer, float* pitch)
{
	const RacerHoverSetup& setup = m_pRacer->m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_hoverSetup;
	BehaviourAIBase* const assist = static_cast<BehaviourAIBase*>(m_stateMachine.m_pCurrent);
	const float assistSteer = assist->GetSteering();
	const float assistPitch = assist->GetPitch();
	const float inputSteer = *steer;
	const float inputPitch = *pitch;
	*steer = BehaviourHuman_BlendAssistedInput(setup.m_steerBlend, m_filterState[0], assistSteer, inputSteer, GetPilotAidAssist(), &m_filterState[2]);
	*pitch = BehaviourHuman_BlendAssistedInput(setup.m_pitchBlend, m_filterState[1], assistPitch, inputPitch, GetPilotAidAssist(), &m_filterState[3]);
}

// A human behaviour starts with empty input histories (their constructor), is reset (its state machine left), clears
// its idle, hint, stunt and tilt state and its input filter, and names its state machine.
BehaviourHuman::BehaviourHuman()
{
	Reset();
	m_idleTime = 0.0f;
	m_tutorialHintActive = 0;
	m_tutorialHintTime = 0.0f;
	m_tiltSteering = 0;
	m_stuntHeldTime = 0.0f;
	m_filterState[0] = 0.0f;
	m_filterState[1] = 0.0f;
	m_filterState[2] = 0.0f;
	m_filterState[3] = 0.0f;
	m_weaponTransforming = 0;
	m_stateMachine.SetName("AutoDrive");
	m_stateMachine.Flush();
}

// A human behaviour leaves every state of its state machine, resets the behaviour and
// destroys the state machine; the behaviour base's destructor runs after it.
BehaviourHuman::~BehaviourHuman()
{
	m_stateMachine.Flush();
	BehaviourBase::Reset();
}

void BehaviourHuman::ReadMotionControls(float* pitch, float* steer, int* stunt, float dt)
{
	const RacerHoverSetup::ControlSchemeSetup* const setup = m_pRacer->GetHandlingParams();
	SlGamepad* const pad = m_pRacer->GetGamepad();
	const ControlScheme* const scheme = m_pRacer->GetControlScheme();
	const float steerInput = (scheme->GetInputAmount(eControlFunction_MotionRight, pad, eControlButtonType_Down, 0) -
		scheme->GetInputAmount(eControlFunction_MotionLeft, pad, eControlButtonType_Down, 0)) * 360.0f;
	const float pitchInput = (scheme->GetInputAmount(eControlFunction_MotionForward, pad, eControlButtonType_Down, 0) -
		scheme->GetInputAmount(eControlFunction_MotionBack, pad, eControlButtonType_Down, 0)) * 360.0f - m_pRacer->m_steerAverage;

	// the tilt past the dead zone, rescaled so the range is still reached at its end
	float value;
	value = steerInput;
	if (fabs(value) < setup->m_tiltSteerDeadZone)
	{
		value = 0.0f;
	}
	else
	{
		if (value < 0.0f)
		{
			value = setup->m_tiltSteerDeadZone + value;
		}
		if (value > 0.0f)
		{
			value = value - setup->m_tiltSteerDeadZone;
		}
		float scale = 0.0f;
		if (setup->m_tiltSteerRange - setup->m_tiltSteerDeadZone != 0.0f)
		{
			scale = setup->m_tiltSteerRange / (setup->m_tiltSteerRange - setup->m_tiltSteerDeadZone);
		}
		value = value * scale;
	}
	value = value / setup->m_tiltSteerRange;
	*steer = value;
	if (value < -1.0f)
	{
		value = -1.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	*steer = value;

	value = pitchInput;
	if (fabs(value) < setup->m_tiltPitchDeadZone)
	{
		value = 0.0f;
	}
	else
	{
		if (value < 0.0f)
		{
			value = setup->m_tiltPitchDeadZone + value;
		}
		if (value > 0.0f)
		{
			value = value - setup->m_tiltPitchDeadZone;
		}
		float scale = 0.0f;
		if (setup->m_tiltPitchRange - setup->m_tiltPitchDeadZone != 0.0f)
		{
			scale = setup->m_tiltPitchRange / (setup->m_tiltPitchRange - setup->m_tiltPitchDeadZone);
		}
		value = value * scale;
	}
	value = -value / setup->m_tiltPitchRange;
	*pitch = value;
	if (value < -1.0f)
	{
		value = -1.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	*pitch = value;

	if (SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running != 0)
	{
		const float x = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[18];
		const float y = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[19];
		const float z = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[20];
		const float w = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[21];
		(void)w;
		m_motionHistoryX.Add(x, dt);
		m_motionHistoryY.Add(y, dt);
		m_motionHistoryZ.Add(z, dt);
	}

	const float window = static_cast<float>(setup->m_flickWindowFrames) / 60.0f;
	float rateX;
	float rateY;
	float range;
	m_motionHistoryX.GetRateAndRange(window, &rateX, &range);
	m_motionHistoryY.GetRateAndRange(window, &rateY, &range);
	m_motionRateHistoryX.Add(rateX, dt);
	m_motionRateHistoryY.Add(rateY, dt);
	float accelX;
	float accelY;
	m_motionRateHistoryX.GetRateAndRange(window, &accelX, &range);
	m_motionRateHistoryY.GetRateAndRange(window, &accelY, &range);

	*stunt = eStuntDirection_None;
	accelY = accelY * 0.01f;
	if (setup->m_flickEnabled != 0)
	{
		if (m_verticalFlickArmed == 0)
		{
			if (fabs(accelY) < setup->m_flickRearmFraction * setup->m_verticalFlickThreshold)
			{
				m_verticalFlickArmed = 1;
			}
		}
		else if (setup->m_verticalFlickThreshold < fabs(accelY))
		{
			m_verticalFlickArmed = 0;
			if (fabs(accelX * 0.01f) < setup->m_flickCrossFraction * setup->m_sideFlickThreshold)
			{
				*stunt = !(accelY < 0.0f) ? eStuntDirection_Forward : eStuntDirection_Back;
			}
		}
		const float side = fabs(accelX * 0.01f);
		if (m_sideFlickArmed == 0)
		{
			if (side < setup->m_flickRearmFraction * setup->m_sideFlickThreshold)
			{
				m_sideFlickArmed = 1;
			}
		}
		else if (setup->m_sideFlickThreshold < side)
		{
			if (steerInput < 0.0f)
			{
				*stunt = eStuntDirection_Right;
				m_sideFlickArmed = 0;
				return;
			}
			*stunt = eStuntDirection_Left;
			m_sideFlickArmed = 0;
		}
	}
}

// 0x0083A100 folded on PC with BehaviourAIBoatBase::OnUpdate
void BehaviourHuman::OnUpdate()
{
	BehaviourBase::OnUpdate();
}

int BehaviourHuman::ReadStuntButtons(const ControlScheme* scheme, SlInputDevice* pad, const ::User* owner)
{
	int stunt = eStuntDirection_None;
	const bool swapped = owner != 0 && owner->m_controlOptions.m_invertStunts != 0;
	if (scheme->GetInputAmount(eControlFunction_StuntLeft, pad, eControlButtonType_Down, 0) > 0.5f)
	{
		stunt = eStuntDirection_Left;
	}
	if (scheme->GetInputAmount(eControlFunction_StuntRight, pad, eControlButtonType_Down, 0) > 0.5f)
	{
		stunt = eStuntDirection_Right;
	}
	if (scheme->GetInputAmount(eControlFunction_StuntBack, pad, eControlButtonType_Down, 0) > 0.5f)
	{
		stunt = swapped ? eStuntDirection_Forward : eStuntDirection_Back;
	}
	if (scheme->GetInputAmount(eControlFunction_StuntForward, pad, eControlButtonType_Down, 0) > 0.5f)
	{
		stunt = swapped ? eStuntDirection_Back : eStuntDirection_Forward;
	}
	return stunt;
}

int BehaviourHuman::StepStuntInput()
{
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->m_pUser == 0 || m_tiltSteering != 0 || m_freeCamAllowed != 0 ||
		(racer->m_statusController.m_activeStatusMask & status_Eliminated) != 0)
	{
		return 0;
	}
	const int control = racer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
		racer->IsUsingTiltControls() != 0 || racer->IsUsingTouchControls() != 0)
	{
		return 0;
	}
	SlInputDevice* const device = racer->GetGamepad();
	if (device == 0 || strcmp(device->GetClassName(), "SlGamepadVirtual_Platform") != 0)
	{
		return 0;
	}
	SlGamepadVirtual_Platform* const pad = static_cast<SlGamepadVirtual_Platform*>(device);
	const int read = pad->BeginSideRead();
	int stunt = read != 0 ? ReadStuntButtons(racer->GetControlScheme(), pad, racer->m_pUser) : eStuntDirection_None;
	pad->EndSideRead();
	if (read == 0)
	{
		return 0;
	}
	if (g_GameConfig.m_mirrored != 0)
	{
		if (stunt == eStuntDirection_Left)
		{
			stunt = eStuntDirection_Right;
		}
		else if (stunt == eStuntDirection_Right)
		{
			stunt = eStuntDirection_Left;
		}
	}
	racer->HandleInputStunt(stunt);
	return 1;
}

// Not in the original: the weapon's fire, as UpdateControls did it (at the behaviour part's ticks there): the fire buttons
// (the second's when the first's are not used), the stunt stick (or look back) firing backwards or forwards, a
// transform pending blocking the fire, the tutorial's weapon steps, the debounce, the launcher and the co-op share.
void BehaviourHuman::UpdateWeaponControls(const ControlScheme* scheme, SlInputDevice* pad, unsigned int transforming)
{
	unsigned int fireA = (scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Pressed, 0) > 0.5f);
	unsigned int fireB = (scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Down, 0) > 0.5f);
	unsigned int fireC = (scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Released, 0) > 0.5f);
	if (fireA == 0 && fireB == 0 && fireC == 0)
	{
		fireA = (scheme->GetInputAmount(eControlFunction_UseWeapon2, pad, eControlButtonType_Pressed, 0) > 0.5f);
		fireB = (scheme->GetInputAmount(eControlFunction_UseWeapon2, pad, eControlButtonType_Down, 0) > 0.5f);
		fireC = (scheme->GetInputAmount(eControlFunction_UseWeapon2, pad, eControlButtonType_Released, 0) > 0.5f);
	}
	unsigned int stuntDown = 0;
	unsigned int stuntUp = 0;
	if (m_pRacer->m_driveMode == eDriveMode_Plane)
	{
		const float x = scheme->GetInputAmount(eControlFunction_StuntDown, pad, eControlButtonType_Down, 0) -
			scheme->GetInputAmount(eControlFunction_StuntUp, pad, eControlButtonType_Down, 0);
		const float y = scheme->GetInputAmount(eControlFunction_SteerRight, pad, eControlButtonType_Down, 0) -
			scheme->GetInputAmount(eControlFunction_SteerLeft, pad, eControlButtonType_Down, 0);
		const float stick = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(x, y, 0.0f, 0.0f))).X();
		const float deadZone = SlSimdMath::SlVec(_mm_set_ss(0.65f)).X();
		if (deadZone < stick)
		{
			const float angle = fabsf(atan2f(x, y));
			if (angle <= 2.3561945f)
			{
				if (angle < kQuarterPi)
				{
					stuntDown = 1;
				}
			}
			else
			{
				stuntUp = 1;
			}
		}
	}
	else
	{
		stuntDown = (scheme->GetInputAmount(eControlFunction_StuntDown, pad, eControlButtonType_Pressed, 0) > 0.5f) ||
			(scheme->GetInputAmount(eControlFunction_StuntDown, pad, eControlButtonType_Down, 0) > 0.5f) ||
			(scheme->GetInputAmount(eControlFunction_StuntDown, pad, eControlButtonType_Released, 0) > 0.5f);
		stuntUp = (scheme->GetInputAmount(eControlFunction_StuntUp, pad, eControlButtonType_Pressed, 0) > 0.5f) ||
			(scheme->GetInputAmount(eControlFunction_StuntUp, pad, eControlButtonType_Down, 0) > 0.5f) ||
			(scheme->GetInputAmount(eControlFunction_StuntUp, pad, eControlButtonType_Released, 0) > 0.5f);
	}
	const bool share = scheme->GetInputAmount(eControlFunction_Share, pad, eControlButtonType_Pressed, 0) > 0.5f;
	if (scheme->GetInputAmount(eControlFunction_LookBack, pad, eControlButtonType_Down, 0) > 0.5f)
	{
		stuntDown = 1;
		stuntUp = 0;
	}
	const EventInfo* const event = g_GameConfig.m_pEvent;
	if (event == 0 || event->m_nameHash != HASH_ApprovalsViewer)
	{
		if (transforming != 0)
		{
			fireA = 0;
			fireB = 0;
			stuntDown = 0;
		}
		if (m_pRacer->m_weaponDebounce == 0 && m_pRacer->GetEnableWeapons() != 0)
		{
			::User* const owner = m_pRacer->m_pUser;
			if ((fireA != 0 || fireB != 0) && owner != 0)
			{
				const int step = static_cast<signed char>(owner->m_tutorialShown);
				if (step == TUTORIAL_PICK_UPS || (step > TUTORIAL_DRIFT_BOOST_1 && step <= TUTORIAL_FIREWORK))
				{
					owner->SetTutorialState(step, 1);
				}
			}
		}
		else if (fireA == 0 && fireB == 0 && fireC == 0)
		{
			m_pRacer->m_weaponDebounce = 0;
		}
		else
		{
			fireA = 0;
			fireB = 0;
			fireC = 0;
		}
		RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.UpdateLauncher(m_pRacer, fireA, fireB, fireC, stuntUp, stuntDown);
		if (RaceHandler::CoopInventory() != 0 && share)
		{
			Inventory* const inventory = static_cast<Inventory*>(m_pRacer->m_services.GetService(ServiceHash_INVENTORY));
			if (inventory != 0)
			{
				inventory->ShareWeapon();
			}
		}
	}
}

void BehaviourHuman::UpdateControls()
{
	const int control = m_pRacer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}
	SlInputDevice* const pad = m_pRacer->GetGamepad();
	if (m_pRacer->m_controlFlip > -1)
	{
		m_pRacer->m_pRacerStats->m_swirlTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_pRacer->m_pRacerStats->m_swirlTime;
		const double time = m_pRacer->m_pRacerStats->m_swirlTime;
		if (static_cast<double>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("SEGA Swirled")) < time)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "SEGA Swirled", 1, 0);
		}
	}
	float accel = 0.0f;
	if (pad != 0)
	{
		const ControlScheme* const scheme = m_pRacer->GetControlScheme();
		if (pad->GetType() == SlInputDeviceType_Gamepad && static_cast<SlGamepad*>(pad)->m_touchConnected > 0)
		{
			m_pRacer->GetControlScheme()->UpdateTouchTrackers(static_cast<SlGamepad*>(pad));
		}
		float brake = 0.0f;
		float reverse = 0.0f;
		int gear = 0;
		float steer = 0.0f;
		unsigned int fireB = 0;
		float drift = 0.0f;
		int transforming = 0;
		float pitch = 0.0f;
		int stunt = eStuntDirection_None;
		float flightY = 0.0f;
		float flightX = 0.0f;
		float handbrake;
		const int touch = m_pRacer->IsUsingTouchControls();
		if ((m_pRacer->m_statusController.m_activeStatusMask & status_Eliminated) != 0)
		{
			handbrake = 1.0f;
		}
		else
		{
			const int tilt = m_pRacer->IsUsingTiltControls();
			if (tilt != m_tiltSteering)
			{
				m_tiltSteering = tilt;
				if (tilt != 0)
				{
					SlInput::ms_uMasterPowerMask |= SlInput::kPower_Tilt;
				}
				else
				{
					SlInput::ms_uMasterPowerMask &= ~SlInput::kPower_Tilt;
				}
				SlInput::RefreshPower();
			}
			if (m_tiltSteering != 0)
			{
				ReadMotionControls(&pitch, &steer, &stunt, SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
				flightX = steer;
				flightY = pitch;
			}
			else
			{
				steer = scheme->GetInputAmount(eControlFunction_SteerRight, pad, eControlButtonType_Down, 0) + 0.0f;
				steer = steer - scheme->GetInputAmount(eControlFunction_SteerLeft, pad, eControlButtonType_Down, 0);
				pitch = 0.0f - scheme->GetInputAmount(eControlFunction_FlyUp, pad, eControlButtonType_Down, 0);
				pitch = scheme->GetInputAmount(eControlFunction_FlyDown, pad, eControlButtonType_Down, 0) + pitch;
				flightY = scheme->GetInputAmount(eControlFunction_FlyUp, pad, eControlButtonType_Down, 0) + flightY;
				flightY = flightY - scheme->GetInputAmount(eControlFunction_FlyDown, pad, eControlButtonType_Down, 0);
				flightX = scheme->GetInputAmount(eControlFunction_SteerRight, pad, eControlButtonType_Down, 0) + flightX;
				flightX = flightX - scheme->GetInputAmount(eControlFunction_SteerLeft, pad, eControlButtonType_Down, 0);
			}
			accel = scheme->GetInputAmount(eControlFunction_Accelerate, pad, eControlButtonType_Down, 0);
			brake = scheme->GetInputAmount(eControlFunction_Brake, pad, eControlButtonType_Down, 0);
			reverse = scheme->GetInputAmount(eControlFunction_Reverse, pad, eControlButtonType_Down, 0);
			handbrake = scheme->GetInputAmount(eControlFunction_Handbrake, pad, eControlButtonType_Down, 0);
			gear = (scheme->GetInputAmount(eControlFunction_GearUp, pad, eControlButtonType_Pressed, 0) > 0.5f);
			gear = gear - ((scheme->GetInputAmount(eControlFunction_GearDown, pad, eControlButtonType_Pressed, 0) > 0.5f));
			drift = scheme->GetInputAmount(eControlFunction_Drift, pad, eControlButtonType_Down, 0);
			unsigned int fireA = (scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Pressed, 0) > 0.5f);
			fireB = (scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Down, 0) > 0.5f);
			unsigned int fireC = (scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Released, 0) > 0.5f);
			if (fireA == 0 && fireB == 0 && fireC == 0)
			{
				fireA = (scheme->GetInputAmount(eControlFunction_UseWeapon2, pad, eControlButtonType_Pressed, 0) > 0.5f);
				fireB = (scheme->GetInputAmount(eControlFunction_UseWeapon2, pad, eControlButtonType_Down, 0) > 0.5f);
				fireC = (scheme->GetInputAmount(eControlFunction_UseWeapon2, pad, eControlButtonType_Released, 0) > 0.5f);
			}
			if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 && GameManager::ms_pSE_RTTI_SINGLETON->m_debug == 0 &&
				GameManager::ms_pSE_RTTI_SINGLETON->m_rightStickSteering != 0)
			{
				steer = scheme->GetInputAmount(eControlFunction_SteerRight2, pad, eControlButtonType_Down, 0) + steer;
				steer = steer - scheme->GetInputAmount(eControlFunction_SteerLeft2, pad, eControlButtonType_Down, 0);
				flightY = scheme->GetInputAmount(eControlFunction_FlyUp2, pad, eControlButtonType_Down, 0) + flightY;
				flightY = flightY - scheme->GetInputAmount(eControlFunction_FlyDown2, pad, eControlButtonType_Down, 0);
				flightX = scheme->GetInputAmount(eControlFunction_SteerRight2, pad, eControlButtonType_Down, 0) + flightX;
				flightX = flightX - scheme->GetInputAmount(eControlFunction_SteerLeft2, pad, eControlButtonType_Down, 0);
				steer = steer < -1.0f ? -1.0f : (steer > 1.0f ? 1.0f : steer);
				const float length = flightY * flightY + flightX * flightX;
				if (length > 1.0f)
				{
					const float scale = 1.0f / sqrtf(length);
					flightY = scale * flightY;
					flightX = scale * flightX;
				}
			}
			const ::User* const user = m_pRacer->m_pUser;
			if (user != 0 && user->m_controlOptions.m_invertFlight != 0)
			{
				flightY = -flightY;
				pitch = -pitch;
			}
			if (m_freeCamAllowed == 0)
			{
				const ::User* const owner = m_pRacer->m_pUser;
				if (owner != 0)
				{
					const int held = ReadStuntButtons(scheme, pad, owner);
					if (held != eStuntDirection_None)
					{
						stunt = held;
					}
				}
			}
			else
			{
				stunt = eStuntDirection_Left;
			}
			TransformButton* const transform = static_cast<TransformButton*>(m_pRacer->m_services.GetService(ServiceHash_TRANSFORMBUTTON));
			if (transform != 0 && transform->m_pending != 0)
			{
				transforming = 1;
				if (fireA != 0 && transform->DoTransform())
				{
					m_pRacer->RequestBoost(BoostType_Pad, 0xFFFFFFFF, -1.0f, 1, 1.0f);
				}
			}
			m_pRacer->m_stuntPressed = scheme->GetInputAmount(eControlFunction_LookBack, pad, eControlButtonType_Down, 0) > 0.5f ? 1 : 0;
			// not in the original: the weapon's fire at each of the behaviour's ticks (SeTickRate::kPart_RacerBehaviour):
			// the weapons manager updates at each tick too (World::Update, after the cars) and the weapons move at
			// each physics step (WeaponManager::OnPostIntegrate), so a weapon launched now takes its first step from
			// the car's place now. The fire buttons are read in the input's view of the part (each tick's presses
			// and releases; held to the 60 Hz tick, the 60 Hz view's since the last one: SlInput_UseView), a
			// transform pending at any tick of the part's blocking them.
			m_weaponTransforming |= static_cast<unsigned int>(transforming);
			{
				SeTickRate::TickPart weaponPart(SeTickRate::kPart_RacerBehaviour, SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
				if (weaponPart.m_runs != 0)
				{
					UpdateWeaponControls(scheme, pad, m_weaponTransforming);
					m_weaponTransforming = 0;
				}
			}
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->m_flags = 8;
		}
		if (g_GameConfig.m_mirrored != 0)
		{
			steer = -steer;
			flightX = -flightX;
			if (stunt == eStuntDirection_Left)
			{
				stunt = eStuntDirection_Right;
			}
			else if (stunt == eStuntDirection_Right)
			{
				stunt = eStuntDirection_Left;
			}
		}
		m_pRacer->m_pGhostLine->Update(flightX, flightY);
		UpdateAssist();
		const StateBase* const assist = m_stateMachine.m_pCurrent;
		if (assist != 0 && assist->m_id != 0)
		{
			AssistPedals(&accel, &brake, steer);
			BlendFlightWithAssist(&steer, &flightY);
			flightX = steer;
		}
		if (m_pRacer->m_driveMode == eDriveMode_Plane && m_pRacer->IsBoosting() == 0 && m_pRacer->GetIsPerformingStunt() != 0)
		{
			accel = 0.0f;
		}
		m_pRacer->HandleInputAccel(accel);
		m_pRacer->HandleInputBrake(brake);
		m_pRacer->HandleInputSteer(steer, m_tiltSteering != 0 || touch != 0);
		m_pRacer->HandleInputFlightStick(flightX, flightY);
		m_pRacer->HandleInputPitch(-pitch);
		m_pRacer->HandleInputDrift(drift);
		m_pRacer->HandleInputReverse(reverse);
		m_pRacer->HandleInputHandBrake(handbrake);
		m_pRacer->HandleInputClutch(0.0f);
		m_pRacer->HandleInputGear(gear);
		// not in the original: the physics steps since the last update set the stunt from fresher reads of the pad
		// (StepStuntInput), so this tick's older read is not put back over them
		if (m_pRacer->m_stuntStepRead == 0)
		{
			m_pRacer->HandleInputStunt(stunt);
		}
		m_pRacer->m_stuntStepRead = 0;
		UpdateCameras(scheme, static_cast<SlGamepad*>(pad));
		UpdateDebugControls(scheme, static_cast<SlGamepad*>(pad));
		const GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
		// not in the original: a test run (a race from its menu presses too, split screen's every player) hands an idle
		// car to the AI at once, so it races with the field
		const bool testRun = SartTestHooks::AutoRace() || SartTestHooks::AutoMenu() != 0;
		if (game != 0 && (GameManager::ms_pSE_RTTI_SINGLETON->m_takeover != 0 || testRun) &&
			(m_pRacer->m_statusController.m_activeStatusMask & status_AutoPilot) == 0)
		{
			if (accel == 0.0f && brake == 0.0f && reverse == 0.0f && steer == 0.0f && handbrake == 0.0f && fireB == 0)
			{
				// (a 60 Hz tick's 0.016 s for each update: a tick's share of it, SeTickRate)
				m_idleTime = m_idleTime + SeTickRate::PerTick(0.016f, SeTickRate::NForDt(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime));
				if (m_idleTime > 5.0f || testRun)
				{
					m_pRacer->SwitchToAIControl();
				}
			}
			else
			{
				m_idleTime = 0.0f;
			}
		}
	}
	else if (SartTestHooks::AutoRace() || SartTestHooks::AutoMenu() != 0)
	{
		// not in the original: a test run's player with no device (split screen's second player) goes to the AI too
		m_pRacer->SwitchToAIControl();
	}
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		return;
	}
	if (m_tutorialHintActive != 0)
	{
		if (accel == 0.0f)
		{
			if (m_tutorialHintTime > 0.0f)
			{
				m_tutorialHintTime = m_tutorialHintTime - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
				::User* const user = m_pRacer->m_pUser;
				if (m_tutorialHintTime <= 0.0f && user != 0)
				{
					user->ActivateTutorial(TUTORIAL_ACCELERATING, 0.0f, 0);
				}
			}
		}
		else
		{
			::User* const user = m_pRacer->m_pUser;
			if (user != 0)
			{
				user->SetTutorialState(TUTORIAL_ACCELERATING, 1);
				m_tutorialHintActive = 0;
			}
		}
	}
	::User* user = m_pRacer->m_pUser;
	if (user != 0 && user->HasPassedTutorial(TUTORIAL_STUNTS_LAND) == 0 && 3 < m_pRacer->m_pUser->m_ratedGames)
	{
		const float left = m_pRacer->m_stuntTime - m_pRacer->GetStuntTimeRemaining();
		// (the stunt's time so far summed at each update: a tick adds its share of a 60 Hz tick's, SeTickRate)
		m_stuntHeldTime = left <= 0.0f ? 0.0f : SeTickRate::PerTick(left, SeTickRate::NForDt(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime)) + m_stuntHeldTime;
		user = m_pRacer->m_pUser;
		const signed char step = static_cast<signed char>(user->m_tutorialShown);
		if (step == -1)
		{
			if (m_pRacer->m_driveMode != eDriveMode_Plane && m_stuntHeldTime > 8.0f)
			{
				user->ActivateTutorial(TUTORIAL_STUNTS_LAND, 4.0f, 0);
			}
		}
		else if (step == TUTORIAL_STUNTS_LAND)
		{
			if (m_pRacer->m_driveMode == eDriveMode_Plane || m_stuntHeldTime == 0.0f)
			{
				user->DeactivateTutorial(TUTORIAL_STUNTS_LAND, 1.0f);
			}
		}
	}
	user = m_pRacer->m_pUser;
	if (Siff::NavData::Navigation::s_pNavigation == 0 || user == 0 || user->m_ratedGames == 0)
	{
		return;
	}
	const int first = user->HasPassedTutorial(TUTORIAL_DRIFTING);
	const int second = m_pRacer->m_pUser->HasPassedTutorial(TUTORIAL_DRIFT_BOOST_1);
	if (first != 0 && second != 0)
	{
		return;
	}
	const int step = static_cast<signed char>(m_pRacer->m_pUser->m_tutorialShown);
	if (CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_Drift, 1) != 0 && step == -1)
	{
		if (first == 0)
		{
			m_pRacer->m_pUser->ActivateTutorial(TUTORIAL_DRIFTING, 10.0f, 1);
			return;
		}
		if (second == 0)
		{
			m_pRacer->m_pUser->ActivateTutorial(TUTORIAL_DRIFT_BOOST_1, 10.0f, 1);
		}
	}
}
