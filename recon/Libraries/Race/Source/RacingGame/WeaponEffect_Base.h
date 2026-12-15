#pragma once
#include "Libraries/Race/Source/DriveModeWeaponEffectSetupParams.h"
#include "SlowdownOriginator.h"
#include "SlowdownSeverity.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/status_type.h"
#include "Libraries/Race/Source/ServiceBase.h"

class GameEffect;
class Racer;
class WeaponEffectSetup;
namespace SlSimdMath { class SlVector4; }

class WeaponEffect_Base : public ServiceBase
{
public:
	virtual ~WeaponEffect_Base(); // 0x008A7720
	virtual void InitialiseService(); // 0x008A7120
	virtual void SetServiceObject(void* value) { m_pRacer = static_cast<Racer*>(value); } // 0x008B8730
	virtual void UpdateService(float); // 0x008A77C0
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void SetStatusEffect(status_type); // 0x008A7BF0
	virtual void SetSlowdownSeverity(SlowdownSeverity, SlowdownOriginator); // 0x007F4E40
	virtual void CancelEffects(); // 0x008A74A0
	virtual int ReadyToDisable() { return 1; } // 0x0052CCC0
	virtual int GetCollisionDir(const SlSimdMath::SlVector4&); // 0x008A78D0
	virtual int GetCollisionMag(const SlSimdMath::SlVector4&); // 0x006A7780
	virtual void Reset(); // 0x008A70F0
	virtual void EffectEnabled(); // 0x008A7D90
	virtual void UpdateEffect(float); // 0x0068CB30
	virtual void StartStatusParticleEffect(GenHashTable_GameEffectHashes); // 0x008A74B0
	virtual void StopStatusParticleEffect(); // 0x008A7530
	virtual void InitialiseSetupParams(WeaponEffectSetup*); // 0x008A7490
	virtual unsigned int GetSlowdownHalved(int)
	{
		return 0;
	}  // the base returns 0 and TriggerSlowdown passes it on as it is.
	virtual void ApplyStatus(unsigned int); // 0x008A72C0
	virtual unsigned int StatusActive(); // 0x008A71F0

	WeaponEffectSetupParams* GetVehicleSetup();  // 0x008A7290
	static WeaponEffectSetup m_setup;  // 0x00C550C0

	void TriggerLocalHitEffect(GenHashTable_GameEffectHashes, GenHashTable_GameEffectHashes);  // 0x008A7150
	void CheckForEnable();  // 0x008A7200
	void GetCollisionInfo(unsigned int*, unsigned int*);  // 0x008A7260
	void StartParticleSystem(char*, float, float);  // 0x008A7340
	WeaponEffect_Base(GenHashTable_GameEffectHashes);  // 0x008A7620
	void TriggerSlowdown();  // 0x008A77F0
	void ApplyPhysicsForce();  // 0x008A7A40

	DriveModeWeaponEffectSetupParams* m_pSetup; // +0x14
	unsigned int m_unknown18; // +0x18
	unsigned char m_effectEnabled; // +0x1C
	Racer* m_pRacer; // +0x20
	unsigned char m_hitPending; // +0x24
	SlSimdMath::SlVector4 m_origin; // +0x30
	SlSimdMath::SlVector4 m_hitPoint; // +0x40
	SlSimdMath::SlVector4 m_direction; // +0x50
	SlSimdMath::SlVector4 m_unknown60; // +0x60
	float m_unknown70; // +0x70
	unsigned int m_hitInfoA; // +0x74
	unsigned int m_hitInfoB; // +0x78
	unsigned int m_statusMask; // +0x7C
	unsigned char m_unknown80; // +0x80
	unsigned char m_playHitAnim; // +0x81
	int m_level; // +0x84
	int m_severity; // +0x88
	GameEffect* m_pStatusEffect; // +0x8C
	unsigned int m_effectHash; // +0x90
	unsigned int m_statusParticles; // +0x94
	SlowdownOriginator m_originator; // +0x98

	// Not in the original (the physics group, SeTickRate): the effect switched on and off and run at each physics step
	// (a hit's control effects, lift, spin and push start and end at a step), and the 60 Hz update then left alone
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps ran it since the last 60 Hz update
};

class WeaponEffectHelpers
{
public:
	static void CancelRacerWeaponEffects(Racer&);  // 0x008A7C50
};
