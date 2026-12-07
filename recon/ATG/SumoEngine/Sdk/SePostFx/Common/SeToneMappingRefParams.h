#pragma once
// Hand-written (docs/Overrides.csv: hand). The tone mapping reference node's parameter block (of
// SeToneMappingRefInstanceNode, 0x128 bytes), constructed at its defaults and edited through the node's
// attributes. Members with an attribute carry its name; the others are named after their default and use
// where seen, marked "(no attribute)".
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSSAOSettings.h"

class SeNodeBase;
class SlTexture;
class SeWindowNode;

class SeToneMappingRefParams
{
public:
	SeToneMappingRefParams();           // 0x00403BF0

	float m_middleGrey;                 // +0x00 (no attribute) 0.5
	float m_bloomScale;                 // +0x04 "Bloom_Scale"
	float m_bloomOffset;                // +0x08 "Bloom_Offset"
	float m_bloomThreshold;             // +0x0C "Bloom_Threshold"
	float m_bloomSettingA;              // +0x10 (no attribute) 0.244
	float m_bloomSettingB;              // +0x14 (no attribute) 3.5
	SeWeakPtr<SeWindowNode> m_pWindow; // +0x18 (8 bytes) (no attribute) the window rendered to last (OnRender)
	float m_adaptFrameTime;             // +0x20 (no attribute) 1/30
	float m_adaptSpeed;                 // +0x24 "AdaptSpeed"
	int m_motionBlurEnabled;            // +0x28 "Motion_Blur_Enabled"
	int m_motionBlurGameUpdate;         // +0x2C "Motion_Blur_GameUpdate"
	// the four-float groups below are copied whole into the window's tone mapping task. They are not the
	// aligned vector: the PC copies them word by word (no movaps), from 16-aligned slots too, and the
	// constructor uses no SSE. Typed as the engine's plain four-float type, SlColourf (assumed: no symbol
	// names the type of these members)
	SlColourf<0, 1, 2, 3> m_curve;    // +0x30 the filmic curve: x "Shoulder_Strength", y "Linear_Strength",
	//       z "Linear_Angle", w "Toe_Strength"
	SlColourf<0, 1, 2, 3> m_toe;      // +0x40 x "Toe_Numerator", y "Toe_Denominator", z "LinearWhitePointValue",
	//       w "ExposureMul"
	SlColourf<0, 1, 2, 3> m_filter;   // +0x50 x "Minimum_Exposure", y "Maximum_Exposure", z "Bloom_Show_Only",
	//       w (no attribute) 0
	SlColourf<0, 1, 2, 3> m_grade;    // +0x60 x (no attribute) 1, y "ExposureKeyValue", z "VITAToneMappingValue",
	//       w (no attribute) the gamma 2.2
	SlColourf<0, 1, 2, 3> m_colourBalance;  // +0x70 x, y, z (no attribute) 1, 1, 1, w "ColourBalance"
	SlColourf<0, 1, 2, 3> m_colourOffset;   // +0x80 (no attribute) 0
	SlColourf<0, 1, 2, 3> m_colourGrading;  // +0x90 x, y, z (no attribute) 1, 1, 1, w "ColourGrading"
	SePtr<SeNodeBase > m_colourGradingTexture;   // +0xA0 "ColourGradingTexture" (the texture node)
	SlResPtr<SlTexture > m_colourGradingResource;  // +0xA8 the texture itself
	unsigned int m_guard[2];            // +0xAC 0x0BADF00D, 0x0BADF00D
	unsigned int m_unknownB4;             // +0xB4 (no attribute, not set)
	SlColourf<0, 1, 2, 3> m_motionBlur;  // +0xB8 x "Motion_Blur_Blend", y "Motion_Blur_Range",
	//       z "Starting_blend_distance", w (no attribute) 0
	float m_motionBlurScale[3];         // +0xC8 (no attribute) 1, 1, 1
	unsigned int m_ssaoFlags;           // +0xD4 (no attribute) 0
	SlSSAOSettings m_ssao;            // +0xD8 copied to the window's SSAO task
	// the SSAO task's switches (a value of at least 1 turns a switch on): x "Enabled",
	// y "Blur_enabled", z "Show_only", w "Post_blur_gauss_enabled"
	SlColourf<0, 1, 2, 3> m_ssaoSwitches;   // +0x118
};
