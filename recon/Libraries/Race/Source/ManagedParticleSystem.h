#pragma once
#include "SeCore/Common/SePtr.h"

class Racer;
class SeInstanceParticleSystemNode;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class ManagedParticleSystem
{
public:
	ManagedParticleSystem();  // 0x007584B0
	void Shutdown();  // 0x007584D0
	void Trigger(unsigned int attach);  // 0x00758660
	void Initialise(Racer* racer, unsigned int hash, float duration, float fadeTime, const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4&,
		SeInstanceTransformNode* parent);  // 0x00758780
	void Update(float dt);  // 0x007589D0

	SePtr<SeInstanceParticleSystemNode> m_pSystem; // +0x0
	Racer* m_pRacer; // +0x8
	SeInstanceTransformNode* m_pEntity; // +0xC
	float m_duration; // +0x10
	float m_fadeTime; // +0x14
	float m_timeLeft; // +0x18
};

class ParticleSystemHelpers
{
public:
	static void SetActive(SePtr<SeInstanceParticleSystemNode> system, unsigned int active);  // 0x007584F0
	static void Trigger(SePtr<SeInstanceParticleSystemNode> system);  // 0x00758560
};
