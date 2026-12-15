#pragma once
#include "ServiceBase.h"

class Message;

class RacerAirShield : public ServiceBase
{
public:
	virtual ~RacerAirShield(); // 0x008B8770
	virtual void OnMsg(Message*) override; // 0x0068CB30
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void*); // 0x008B8730
	virtual void PreUpdateService(float); // 0x0068CB30
	virtual void UpdateService(float); // 0x008B86D0
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void PostUpdateService(float); // 0x0068CB30
	virtual void UpdateServicePreIntegrate(float); // 0x0068CB30
	virtual void UpdateServicePostIntegrate(float); // 0x0068CB30
	virtual void SynchronisedUpdateService(); // 0x0075B850
	virtual void Render(); // 0x0075B850
	virtual void OnGameStop(); // 0x0075B850

	RacerAirShield();  // 0x008B8740

	float m_maxCharge; // +0x14
	float m_charge; // +0x18
	float m_rechargeDelay; // +0x1C
	void* m_pServiceObject; // +0x20

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run after each physics step by
	// StepService (Racer_StepServices: the recharge counts down and grows with each step); the 60 Hz update then has
	// nothing left to do.
	void AdvanceService(float dt);
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
