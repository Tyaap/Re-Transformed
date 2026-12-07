#pragma once
// Hand-written. The spawn flags word of SlParticleEmitterSpawnParams (+0x44) as bit fields: the
// emitter's attributes (SeParticleEmitter_Attributes.cpp) give LinkPosAndVel bit 0, InterFrameInterpolation
// bit 1, EmitterVelocity bit 2 and NormaliseVelocity bit 3 and the whole word as SpawnParamsFlags; the
// copy assignment copies the four low bits one by one, then the rest.
//
// Known: the bit positions and the attribute names. Assumed: the member spelling.

struct SlParticleSpawnFlagBits
{
	unsigned int m_linkPosAndVel : 1;       // bit 0
	unsigned int m_interFrameInterpolation : 1; // bit 1
	unsigned int m_emitterVelocity : 1;     // bit 2
	unsigned int m_normaliseVelocity : 1;   // bit 3
	unsigned int m_reservedBits : 28;
};
