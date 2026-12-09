#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlParticleStyleTypes.h"
#include "SlUtils/Common/SlRamp.h"
#include "SlCore/Common/SeWeakPtr.h"

class SlDefinitionParticleEmitter;
namespace SlSimdMath { class SlVector4; }

class SlParticleStyle : public SlParticleStyleBasics
{
public:
	SlParticleStyle();  // 0x0061E9E0
	void Init();  // 0x0075B850 (empty body)
	void Update();  // empty on PC
	void Shutdown();  // 0x0075B850 (empty body)

	SlParticleStyleParams m_params; // +0x50
	SlSimdMath::SlVector4 m_cameraOffset; // +0xC0
	SeWeakPtr<SlRampVector4> m_pColourRamp; // +0xD0
	SeWeakPtr<SlRampVector4> m_pScaleRamp; // +0xD8
	SeWeakPtr<SeParticleStyleRenderParams> m_pRenderParams; // +0xE0
	SeWeakPtr<SlDefinitionParticleEmitter> m_pDeathEmitter; // +0xE8
	int m_type; // +0xF0
	unsigned int m_count; // +0xF4
	unsigned int m_affectorMask; // +0xF8
	unsigned int m_padFC; // +0xFC
};
