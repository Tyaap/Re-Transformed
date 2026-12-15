#pragma once
#include "Libraries/Race/Source/RacingGame/SlowdownOriginator.h"
#include "RacerSlowdownSetup.h"
#include "ServiceBase.h"

class Message;
class Racer;
class SlXMLAttribute;
class SlowdownSeverity;

class RacerSlowdownService : public ServiceBase
{
public:
	virtual ~RacerSlowdownService(); // 0x007BCC20
	virtual void OnMsg(Message*) override; // 0x0068CB30
	virtual void InitialiseService(); // 0x007BC540
	virtual void SetServiceObject(void*); // 0x00609E50
	virtual void UpdateService(float); // 0x007BCC60
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void Render(); // 0x0075B850

	float GetPositionModifier(const RacerSlowdownSetup::SlowdownModifier* modifier) const;  // 0x007BC610
	int IsSlowing() const;  // 0x007D7290
	static RacerSlowdownSetup defaultSetup;  // 0x00C4BEF0

	void Reset();  // 0x007BC5B0
	float GetImmunityDuration(unsigned int);  // 0x007BC690
	RacerSlowdownService();  // 0x007BCBB0
	void ActivateSlowdown(SlowdownSeverity, SlowdownOriginator);  // 0x007BCE30
	static void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x007BD620

	Racer* m_pRacer; // +0x14
	int m_initialised; // +0x18
	RacerSlowdownSetup* m_pSetup; // +0x1C
	int m_lastSeverity; // +0x20
	float m_timeSinceSlowdown; // +0x24
	int m_activeSeverity; // +0x28
	int m_surfaceKind; // +0x2C
	float m_timeLeft; // +0x30
	float m_timeSinceHit; // +0x34
	float m_hitStamp; // +0x38
	float m_clock; // +0x3C

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run at each physics step by
	// StepService (Racer_StepServices); the 60 Hz update then has nothing left to do.
	void AdvanceSlowdown(float dt);
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
