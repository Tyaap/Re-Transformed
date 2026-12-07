#pragma once
// Hand-written (docs/Overrides.csv: include;SeInstanceNodeVapourTrail;VapourTrailParams.h): the
// parameters a vapour trail starts from.
// Known: the 0x50-byte layout, the constructor, the copy (GenericWeaponEffect::CreateAsset),
// SeInstanceNodeVapourTrail::SetParams and GenericWeaponEffect_CreateVapourTrail. The two vectors are
// aligned copies.
// Known: the class name VapourTrailParams (the original's symbols).
// Guessed: the member names. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <stddef.h>

namespace SlSimdMath { class SlVector4; }

class SeInstanceNode;

class VapourTrailParams
{
public:
	VapourTrailParams();                            // 0x0069E2D0

	SeInstanceNode* m_pNode;                      // +0x00 the node the trail follows
	// +0x04 padding (copies skip it)
	SlSimdMath::SlVector4 m_offset;              // +0x10 from the node
	SlSimdMath::SlVector4 m_colour;              // +0x20 0..1
	float m_maxAlpha;                               // +0x30
	float m_width;                                  // +0x34
	float m_decayRate;                              // +0x38
	float m_fadeDistance;                              // +0x3C
	float m_fadeTime;                               // +0x40
	unsigned int m_splineIntervals;                          // +0x44
	unsigned int m_materialHash;                    // +0x48
	unsigned int m_textureHash;                     // +0x4C the default texture when 0
};
