#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class SeNodeBase;

class RacerCollisionSphere : public ServiceBase
{
public:
	virtual ~RacerCollisionSphere(); // 0x007BEE80
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void*); // 0x007BEDC0
	virtual void UpdateService(float); // 0x007BEC00
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void Enable(float);  // 0x007BEDD0
	void Disable();  // 0x007BEDF0
	RacerCollisionSphere();  // 0x007BEE00

	SePtr<SeNodeBase> m_pServiceNode; // +0x14
	unsigned int m_unknown1C; // +0x1C
	float m_fRadius; // +0x20
	Racer* m_pRacer; // +0x24
	unsigned char m_bTouching[10]; // +0x28
	unsigned char m_bEnabled; // +0x32

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run after each physics step by
	// StepService (Racer_StepServices: the game type hears of two cars touching at the step they first come within the
	// radius, as the triggers do); the 60 Hz update then has nothing left to do.
	void AdvanceService(float dt);
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
