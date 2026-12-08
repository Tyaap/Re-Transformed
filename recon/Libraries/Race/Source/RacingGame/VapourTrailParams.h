#pragma once
// the parameters a vapour trail starts from. The two vectors are aligned copies. Guessed: the member names.
#include "SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

class SeInstanceNode;

class VapourTrailParams
{
public:
	VapourTrailParams();  // 0x0069E2D0

	SeInstanceNode* m_pNode; // +0x00 the node the trail follows
	// +0x04 padding (copies skip it)
	SlSimdMath::SlVector4 m_offset; // +0x10 from the node
	SlSimdMath::SlVector4 m_colour; // +0x20 0..1
	float m_maxAlpha; // +0x30
	float m_width; // +0x34
	float m_decayRate; // +0x38
	float m_fadeDistance; // +0x3C
	float m_fadeTime; // +0x40
	unsigned int m_splineIntervals; // +0x44
	unsigned int m_materialHash; // +0x48
	unsigned int m_textureHash; // +0x4C the default texture when 0
};
