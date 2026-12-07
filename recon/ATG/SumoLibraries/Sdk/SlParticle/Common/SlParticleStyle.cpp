#include "SlMemory/Common/SlMemory.h"
#include "SlParticleStyle.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleStyleTypes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlParticle/Common/SlParticle.h"

SlParticleStyleParams::SlParticleStyleParams()
{
	SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, 1.0f, 1.0f)).Store(m_uvTilesRect);
	m_uvMode = SlParticleUVMode_Static;
	m_tileAnimStart = 0.0f;
	m_tileAnimDuration = 1.0f;
	m_alphaMode = SlParticleFadeMode_None;
	m_alphaFadeStart = 0.0f;
	m_alphaFadeDuration = 1.0f;
	m_alphaFadeValA = 0.0f;
	m_alphaFadeValB = 1.0f;
	m_scaleMode = SlParticleFadeMode_None;
	m_scaleFadeStart = 0.0f;
	m_scaleFadeDuration = 1.0f;
	m_scaleFadeValA = 0.0f;
	m_scaleFadeValB = 1.0f;
	m_acceleration = 0.0f;
	m_scalePerSecond = 0.0f;
	m_flags = 0x8080F;
	m_alphaNoiseBase = 0.0f;
	m_alphaNoiseRange = 1.0f;
	m_alphaNoiseSpeed = 1.0f;
	m_scaleNoiseBase = 0.0f;
	m_scaleNoiseRange = 1.0f;
	m_scaleNoiseSpeed = 1.0f;
	m_rotOffsetX = 0.0f;
	m_rotOffsetY = 0.0f;
}

// (the first block, SlParticleStyleBasics, is built by its inline constructor)
SlParticleStyle::SlParticleStyle()
{
	m_cameraOffset = g_SlVector4_Zero;
	m_type = 0;
	m_count = 0x100;
	m_affectorMask = 0xFFFFFFFF;
	m_unknownFC = kFill;
}

SlParticleStyle::~SlParticleStyle()
{
}
