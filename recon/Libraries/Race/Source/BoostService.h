#pragma once
#include "BoostRecord.h"
#include "BoostType.h"
#include "ServiceBase.h"

class Racer;

class BoostService : public ServiceBase
{
public:
	virtual ~BoostService(); // 0x007BFED0
	virtual void InitialiseService(); // 0x007BFB50
	virtual void SetServiceObject(void*); // 0x00609E50
	virtual void UpdateService(float); // 0x007C06B0
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void Reset();  // 0x007BFA10
	float GetBoostTimeRemaining() const;  // 0x007BFB60
	void ResetBoostOfType(BoostType);  // 0x007BFD00
	BoostService();  // 0x007BFEB0
	void RequestBoost(BoostType, unsigned int, float, unsigned int, float);  // 0x007BFF10
	void UpdateBoostSetup();  // 0x007C00F0
	void PlayBoostEffects();  // 0x007C0540
	// Not in the original (the physics group, SeTickRate): UpdateService split. AdvanceRecords counts the boosts down,
	// works out the level and sets the vehicle's boost setup (kChange_* back); PlayChangeSounds plays the sounds and
	// rumble of the changes. StepService runs AdvanceRecords at each physics step (Racer_StepServices), and the 60 Hz
	// update then only plays the steps' changes.
	enum { kChange_Rose = 1, kChange_Ended = 2, kChange_Stepped = 0x80000000u };
	unsigned int AdvanceRecords(float dt);
	void PlayChangeSounds(unsigned int changes);
	virtual void StepService(float dt) override;

	Racer* m_pRacer; // +0x14
	BoostRecord m_records[10]; // +0x18
	float m_soundTimer; // +0x108
	unsigned int m_boostLevel; // +0x10C
	float m_strength; // +0x110
	unsigned int m_boostFlags; // +0x114
	float m_boostTime; // +0x118
	int m_played; // +0x11C
	unsigned int m_stepChanges;  // not in the original: the physics steps' kChange_* since the last 60 Hz update
};

class BoostSystemSetup;
extern BoostSystemSetup* g_pBoostSystemSetup;
