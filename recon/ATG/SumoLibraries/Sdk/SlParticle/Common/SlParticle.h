#pragma once
#include "SlInterlockedS32.h"

class SlParticleInitParams;

class SlParticle
{
public:
	static SlInterlockedS32 ms_ParticleThreadsActive;  // 0x00BC6618
	static void EndFrame();  // 0x0061B710
	static void StartUpdate();  // 0x0061B740
	static void Init(const SlParticleInitParams&);  // 0x0061B760
	static SlInterlockedS32 ms_ContainerWriteBuffer;  // 0x00BC661C
	static float ms_fSpawnRateMultiplier;  // 0x00B15468
};

class SlParticleStaticInit
{
public:
	void Init();  // 0x00650EA0

	int m_initialised; // +0x0
};

// the particle classes' unset marker
const unsigned int kFill = 0xADADADAD;
