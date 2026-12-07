#pragma once
// Hand-written: the description of a lens flare, kept by the definition node and copied to
// each window's render task.
// Names: the editor attribute names the definition node registers (SeDefinitionLensFlareNode::OnRegisterAttributes:
// "Flare%02i_Pos", "ColourMul", ...); m_textureHash and the unused words are not attributes.

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

// one element of the flare (0x50 bytes)

struct SlLensFlareElement
{
	// the values of a new flare (everything else is cleared)
	void SetDefaults(const __m128& wholeTexture)
	{
		const __m128 white = SlSimdMath::SlVec(g_SlVector4_One).m;
		m_alphaMax = 1.0f;
		m_aspectRatio = 1.0f;
		m_flags |= 3;
		m_colour = white;
		m_scaleMaxY = 0.25f;
		m_uvs = wholeTexture;
		m_debugFill4C = 0xBAADF00D;
		m_glintScale = 1.0f;
	}

	SlLensFlareElement& operator=(const SlLensFlareElement& source)
	{
		m_uvs = source.m_uvs;
		m_colour = source.m_colour;
		m_pos = source.m_pos;
		m_scaleMinX = source.m_scaleMinX;
		m_scaleMaxX = source.m_scaleMaxX;
		m_scaleMinY = source.m_scaleMinY;
		m_scaleMaxY = source.m_scaleMaxY;
		m_alphaMin = source.m_alphaMin;
		m_alphaMax = source.m_alphaMax;
		m_aspectRatio = source.m_aspectRatio;
		m_noRotation = source.m_noRotation;
		m_alphaLerp = source.m_alphaLerp;
		m_radialFade = source.m_radialFade;
		m_flagsRest = source.m_flagsRest;
		m_flags = source.m_flags;
		m_glintScale = source.m_glintScale;
		m_glintOffset = source.m_glintOffset;
		m_debugFill4C = source.m_debugFill4C;
		return *this;
	}

	union
	{
		__m128 m_uvs;          // +0x00 texture rectangle
		struct
		{
			float m_u;
			float m_v;
			float m_uSize;
			float m_vSize;
		};
	};
	__m128 m_colour;            // +0x10 rgba
	float m_pos;     // +0x20 along the line through the screen centre
	float m_scaleMinX;           // +0x24
	float m_scaleMaxX;           // +0x28
	float m_scaleMinY;     // +0x2C
	float m_scaleMaxY;     // +0x30
	float m_alphaMin;           // +0x34
	float m_alphaMax;           // +0x38
	float m_aspectRatio;          // +0x3C
	union
	{
		unsigned int m_flags;   // +0x40
		struct
		{
			unsigned int m_noRotation : 1;  // no rotation towards the centre
			unsigned int m_alphaLerp : 1;
			unsigned int m_radialFade : 1;
			unsigned int m_flagsRest : 29;
		};
	};
	float m_glintScale;      // +0x44
	float m_glintOffset;       // +0x48
	unsigned int m_debugFill4C;    // +0x4C 0xBAADF00D
};

class SlLensFlareState
{
public:
	SlLensFlareState();                                     // 0x00530E80
	void Copy(const SlLensFlareState& other);               // 0x00530F30

	SlLensFlareElement m_elements[16];  // +0x000
	__m128 m_colourMul;                    // +0x500
	unsigned int m_textureHash;         // +0x510
	float m_brightnessMul;                  // +0x514
	int m_stretchAspect;                // +0x518
	float m_aspectRatio;                       // +0x51C
	float m_maxLightBrightness;              // +0x520
	float m_scaleMul;                      // +0x524
	unsigned int m_debugFill528;           // +0x528 0xBAADF00D
	unsigned int m_debugFill52C;           // +0x52C 0xBAADF00D
};
