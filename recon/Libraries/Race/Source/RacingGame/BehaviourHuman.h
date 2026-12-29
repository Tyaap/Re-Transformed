#pragma once
#include "Libraries/Race/Source/StateMachine.h"
#include "string.h"

class BehaviourHumanInputHistory
{
public:
	BehaviourHumanInputHistory()
	{
		memset(m_times, 0, sizeof(m_times));
		memset(m_values, 0, sizeof(m_values));
		m_next = 0;
		m_count = 0;
	}
	void Add(float, float);  // 0x0083A660
	void GetRateAndRange(float, float*, float*);  // 0x0083A6C0

	float m_values[240]; // +0x0
	float m_times[240]; // +0x3C0
	unsigned int m_next; // +0x780
	unsigned int m_count; // +0x784
};

#include "Libraries/Race/Source/BehaviourBase.h"

class Message;
class ControlScheme;
class SlInputDevice;
class User;

class BehaviourHuman : public BehaviourBase
{
public:
	virtual ~BehaviourHuman(); // 0x0083B090
	virtual void OnMsg(Message*) override; // 0x0083A840
	virtual void OnEnter() override; // 0x0083A8B0
	virtual void OnUpdate() override; // 0x0083A100
	virtual void OnExit() override; // 0x0083A950
	virtual void Reset() override; // 0x0083A400
	virtual void UpdateControls() override; // 0x0083B6E0

	float GetPilotAidAssist() const;  // 0x0083A420
	void UpdateAssist();  // 0x0083A970
	void ReadMotionControls(float* pitch, float* steer, int* stunt, float dt);  // 0x0083B140
	void BlendFlightWithAssist(float* steer, float* pitch);  // 0x0083AD30
	void AssistPedals(float*, float*, float);  // 0x0083A480

	// Not in the original: the stunt bindings held, as UpdateControls reads them: the last held of left, right, back
	// and forward, back and forward swapped by the owner's invert stunts option (eStuntDirection_None if none; no owner:
	// not swapped)
	static int ReadStuntButtons(const ControlScheme* scheme, SlInputDevice* pad, const ::User* owner);
	// Not in the original: the stunt stick read at a physics step (Racer_StepStuntInput, SeTickRate): 1 when the
	// racer's stunt direction was set from a side read of its pad (SlGamepadVirtual_Platform::BeginSideRead), 0
	// when it is left to UpdateControls (tilt or touch controls, free cam, eliminated, no user or pad, or no device read)
	int StepStuntInput();
	// Not in the original: the weapon's fire (UpdateControls, at the behaviour part's ticks: SeTickRate::kPart_RacerBehaviour)
	void UpdateWeaponControls(const ControlScheme* scheme, SlInputDevice* pad, unsigned int transforming);

	BehaviourHuman();  // 0x0083AEC0

	float m_idleTime; // +0xBC
	float m_tutorialHintTime; // +0xC0
	float m_stuntHeldTime; // +0xC4
	int m_tutorialHintActive; // +0xC8
	int m_tiltSteering; // +0xCC
	float m_enterTimer; // +0xD0
	StateMachine m_stateMachine; // +0xD4
	float m_filterState[4]; // +0x120
	// Guessed names: the pad's motion readings and the rates taken from the first two
	BehaviourHumanInputHistory m_motionHistoryX; // +0x130
	BehaviourHumanInputHistory m_motionHistoryY; // +0x8B8
	BehaviourHumanInputHistory m_motionHistoryZ; // +0x1040
	BehaviourHumanInputHistory m_motionRateHistoryX; // +0x17C8
	BehaviourHumanInputHistory m_motionRateHistoryY; // +0x1F50
	int m_sideFlickArmed; // +0x26D8
	int m_verticalFlickArmed; // +0x26DC
	// not in the original: a transform pending at a tick since the weapon's fire was last read (UpdateControls)
	unsigned int m_weaponTransforming;
};
