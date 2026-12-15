#pragma once
#include "ServiceBase.h"

class Racer;

class TransformButton : public ServiceBase
{
public:
	virtual ~TransformButton(); // 0x007BB8A0
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void*); // 0x00609E50
	virtual void UpdateService(float); // 0x007BB8E0
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void Render(); // 0x007BB920

	void DoSlowdown();

	void RequestPrompt(unsigned int);  // 0x007BB760
	bool DoTransform();  // 0x007BB780
	TransformButton();  // 0x007BB880

	Racer* m_pRacer; // +0x14
	unsigned int m_target; // +0x18
	float m_timer; // +0x1C
	char m_pending; // +0x20

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run after each physics step by
	// StepService (Racer_StepServices: the transform gate's timer, and a transform not pressed for starts at the step
	// its time runs out, as a trigger's does); the 60 Hz update then has nothing left to do.
	void AdvanceService(float dt);
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
