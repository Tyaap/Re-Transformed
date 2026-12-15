#pragma once
#include "ServiceBase.h"

class Racer;

class RacerStunt : public ServiceBase
{
public:
	virtual ~RacerStunt(); // 0x007C17F0
	virtual void InitialiseService(); // 0x007C1770
	virtual void SetServiceObject(void*); // 0x00609E50
	virtual void UpdateService(float); // 0x007C1B80
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void Render(); // 0x0075B850

	int GetNumStuntsThisJump();  // 0x007C17A0
	RacerStunt();  // 0x007C17B0
	void OnFaliedStunt(unsigned int, unsigned int);  // 0x007C1830
	void OnSuccessfulStunt();  // 0x007C1910
	void InvalidateStunt(unsigned int, unsigned int);  // 0x007C1B70

	Racer* m_pRacer; // +0x14
	int m_enabled; // +0x18
	int m_direction; // +0x1C
	int m_stickReleased; // +0x20
	int m_pending; // +0x24
	int m_active; // +0x28
	unsigned int m_transformedStunt; // +0x2C
	int m_inAir; // +0x30
	int m_failShouted; // +0x34

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run after each physics step by
	// StepService (Racer_StepServices: a stunt is asked for, and lands or fails, at a step); the 60 Hz update then has
	// nothing left to do.
	void AdvanceStunt();
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
