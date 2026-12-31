#pragma once
#include "SlInterlockedS32.h"

class SlParticleInitParams;

class SlParticle
{
public:
	static SlInterlockedS32 ms_ParticleThreadsActive;  // 0x00BC6618
	static void EndFrame();  // 0x0061B710
	static void StartUpdate();  // 0x0061B740
	static void Init(const SlParticleInitParams& params);  // 0x0061B760
	static SlInterlockedS32 ms_ContainerWriteBuffer;  // 0x00BC661C
	static float ms_fSpawnRateMultiplier;  // 0x00B15468
};

// the value noise the turbulence affector and the emitters' rates sample: four tables of values and the two
// byte tables that hash a lattice point into them
class SlNoise
{
public:
	void Init();  // 0x00650EA0

	int m_initialised; // +0x0

	static SlNoise g_SlInterpolatedNoiseSingleton;  // 0x00BC6AFC
	static const float m_Values[256];  // 0x009F4608
	static const float m_ValuesAltA[256];  // 0x009F4A08
	static const float m_ValuesAltB[256];  // 0x009F4E08
	static const float m_ValuesAltC[256];  // 0x009F5208
	static const unsigned char m_ScrambleTable[256];  // 0x009F5608
	static const unsigned char m_ScrambleTableAltA[256];  // 0x009F5708
};

// the particle classes' unset marker
const unsigned int kFill = 0xADADADAD;
