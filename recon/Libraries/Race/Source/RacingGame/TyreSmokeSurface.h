#pragma once
// What GameEffectCarTyreSmoke keeps per surface type: its hash and the texture offset its emitter uses.
class SeInstanceParticleEmitterNode;
class SeInstanceParticleSystemNode;

struct TyreSmokeSurface
{
	unsigned int m_hash;    // +0x0
	float m_offsetU;        // +0x4
	float m_offsetV;        // +0x8
};
