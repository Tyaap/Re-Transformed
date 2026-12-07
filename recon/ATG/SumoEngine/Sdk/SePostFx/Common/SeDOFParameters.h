#pragma once
// The depth of field node's parameters (SeDOFInstanceNode). The first 0x38 bytes of the node's data are
// copied whole to the render thread each frame.
#include "SeCore/Common/SePtr.h"

class SeNodeBase;

struct SeDOFParameters
{
	SeDOFParameters();                          // 0x0052C7E0

	int m_disable;                              // +0x00 "Disable_DOF"
	unsigned int m_fullResolutionBlur;          // +0x04
	float m_nearUnblurredDist;                  // +0x08
	float m_nearBlurredDist;                    // +0x0C
	float m_farUnblurredDist;                   // +0x10
	float m_farBlurredDist;                     // +0x14
	float m_nearBlurStrength;                   // +0x18
	float m_farBlurStrength;                    // +0x1C
	float m_blend0;                             // +0x20
	float m_blend1;                             // +0x24
	float m_blend2;                             // +0x28
	SePtr<SeNodeBase > m_target;           // +0x2C
	unsigned int m_targetUid;                   // +0x34
};

// A depth of field target's own focus (SeDOFTargetInstanceNode +0x160).
struct SeDOFTargetParameters
{
	SeDOFTargetParameters();                    // 0x0052B7A0

	float m_nearUnblurredDist;                  // +0x00
	float m_nearBlurredDist;                    // +0x04
	float m_farUnblurredDist;                   // +0x08
	float m_farBlurredDist;                     // +0x0C
	float m_nearBlurStrength;                   // +0x10
	float m_farBlurStrength;                    // +0x14
};
