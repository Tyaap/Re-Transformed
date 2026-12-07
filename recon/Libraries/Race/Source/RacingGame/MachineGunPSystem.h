#pragma once
// Hand-written. The machine gun's impact particles (the template WeaponObject_MachineGun::PSystem<?> of
// the original; no generated definition): four instances of one particle system, fired in turn on the
// racers hit, each following its racer at a random offset.
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class Racer;
class SeDefinitionNode;
class SeInstanceParticleSystemNode;

class MachineGunPSystem
{
public:
	MachineGunPSystem();
	~MachineGunPSystem();                                                   // 0x006F8C70

	void Create(SePtr<SeDefinitionNode > definition);                  // 0x006F8190
	void Trigger(Racer* racer);                                           // 0x006F82C0
	void Update(float elapsed);                                             // 0x006F8560

	SePtr<SeInstanceParticleSystemNode > m_systems[4];                 // +0x00
	Racer* m_racers[4];                                                   // +0x20
	SlSimdMath::SlVector4 m_offsets[4];                                   // +0x30
	unsigned int m_turn;                                                    // +0x70
};
