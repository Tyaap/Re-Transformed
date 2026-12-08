#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeRender/Common/SeTexture.h"
#include "SeToneMappingRefNode.h"
#include "SeToneMappingRefNode_Attributes.h"

class SeMenu;

SeManagerBase* SeToneMappingRefDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeToneMappingRefDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeToneMappingRefDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeToneMappingRefDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeToneMappingRefInstanceNode::GetSE_RTTI() const
{
	return &SeToneMappingRefInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeToneMappingRefInstanceNode::GetSE_RTTIPtr() const
{
	return &SeToneMappingRefInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeToneMappingRefInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeToneMappingRefInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeToneMappingRefInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeToneMappingRefInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeToneMappingRefDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

void SeToneMappingRefInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("ToneMapping", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Filmic_ToneMapping", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const shoulderStrength = attributes->AddChild("Shoulder_Strength", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_curve[0], 1, -1, -1, 0);
	shoulderStrength->m_type.m_fMin = 0.0011f;
	SeAttribute* const linearStrength = attributes->AddChild("Linear_Strength", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_curve[1], 1, -1, -1, 0);
	linearStrength->m_type.m_fMin = 0.0001f;
	SeAttribute* const linearAngle = attributes->AddChild("Linear_Angle", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_curve[2], 1, -1, -1, 0);
	linearAngle->m_type.m_fMin = 0.001f;
	SeAttribute* const toeStrength = attributes->AddChild("Toe_Strength", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_curve[3], 1, -1, -1, 0);
	toeStrength->m_type.m_fMin = 0.001f;
	SeAttribute* const toeNumerator = attributes->AddChild("Toe_Numerator", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_toe[0], 1, -1, -1, 0);
	toeNumerator->m_type.m_fMin = 0.0001f;
	SeAttribute* const toeDenominator = attributes->AddChild("Toe_Denominator", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_toe[1], 1, -1, -1, 0);
	toeDenominator->m_type.m_fMin = 0.0001f;
	SeAttribute* const linearWhitePoint = attributes->AddChild("LinearWhitePointValue", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_toe[2], 1, -1, -1, 0);
	linearWhitePoint->m_type.m_fMin = 0.0001f;
	attributes->AddChild("ExposureMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_toe[3], 1, -1, -1, 0);
	attributes->AddChild("Maximum_Exposure", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_filter[1], 1, -1, -1, 0);
	attributes->AddChild("Minimum_Exposure", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_filter[0], 1, -1, -1, 0);
	attributes->AddChild("AdaptSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_adaptSpeed, 1, -1, -1, 0);
	attributes->AddChild("Bloom", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const bloomScale = attributes->AddChild("Bloom_Scale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_bloomScale, 1, -1, -1, 0);
	bloomScale->m_type.m_fMin = 0.0f;
	SeAttribute* const bloomOffset = attributes->AddChild("Bloom_Offset", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_bloomOffset, 1, -1, -1, 0);
	bloomOffset->m_type.m_fMin = 0.0f;
	SeAttribute* const bloomThreshold = attributes->AddChild("Bloom_Threshold", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_bloomThreshold, 1, -1, -1, 0);
	bloomThreshold->m_type.m_fMin = 0.0f;
	SeAttribute* const bloomShowOnly = attributes->AddChild("Bloom_Show_Only", SeDataType(0x307, 0, 0x7FFFFFFF), &m_params.m_filter[2], 1, -1, -1, 0);
	bloomShowOnly->m_type.m_fMin = 0.0f;
	attributes->AddChild("Colour_Grading", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("ColourGradingTexture", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_params.m_colourGradingTexture, 1, -1, -1,
		0)->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	SeAttribute* const colourGrading = attributes->AddChild("ColourGrading", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_colourGrading[3], 1, -1, -1, 0);
	colourGrading->m_type.m_fMin = 0.0f;
	attributes->AddChild("Feature_Control", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const exposureKeyValue = attributes->AddChild("ExposureKeyValue", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_grade[1], 1, -1, -1, 0);
	exposureKeyValue->m_type.m_fMin = 0.0f;
	SeAttribute* const vitaToneMappingValue = attributes->AddChild("VITAToneMappingValue", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_grade[2], 1, -1, -1, 0);
	vitaToneMappingValue->m_type.m_fMin = 0.0f;
	SeAttribute* const colourBalance = attributes->AddChild("ColourBalance", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_colourBalance[3], 1, -1, -1, 0);
	colourBalance->m_type.m_fMin = 0.0f;
	attributes->AddChild("Motion_Blur", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_Enabled", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_params.m_motionBlurEnabled, 1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_GameUpdate", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_params.m_motionBlurGameUpdate, 1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_Blend", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_motionBlur[0], 1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_Range", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_motionBlur[1], 1, -1, -1, 0);
	attributes->AddChild("Starting_blend_distance", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_motionBlur[2], 1, -1, -1, 0);
	attributes->AddChild("SSAO", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const ssaoEnabled = attributes->AddChild("Enabled", SeDataType(0x307, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[0], 1, -1, -1, 0);
	ssaoEnabled->m_type.m_fMin = 0.0f;
	SeAttribute* const ssaoBlurEnabled = attributes->AddChild("Blur_enabled", SeDataType(0x307, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[1], 1, -1, -1, 0);
	ssaoBlurEnabled->m_type.m_fMin = 0.0f;
	SeAttribute* const ssaoPostBlurGaussEnabled = attributes->AddChild("Post_blur_gauss_enabled", SeDataType(0x307, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[3], 1, -1, -1, 0);
	ssaoPostBlurGaussEnabled->m_type.m_fMin = 0.0f;
	SeAttribute* const ssaoShowOnly = attributes->AddChild("Show_only", SeDataType(0x307, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[2], 1, -1, -1, 0);
	ssaoShowOnly->m_type.m_fMin = 0.0f;
	attributes->AddChild("TintColour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_params.m_ssao.m_tintColour, 1, -1, -1, 0);
	attributes->AddChild("Radius_1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_ssao.m_radius1, 1, -1, -1, 0);
	attributes->AddChild("Falloff_Mul_1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_ssao.m_falloffMul1, 1, -1, -1, 0);
	attributes->AddChild("Radius_2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_ssao.m_radius2, 1, -1, -1, 0);
	attributes->AddChild("Falloff_Mul_2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_ssao.m_falloffMul2, 1, -1, -1, 0);
	attributes->AddChild("Range", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_ssao.m_range, 1, -1, -1, 0);
}

float g_SlSharedFloat_0_3 = 0.3f;  // 0x00BC3190 (0.3)

// The parameter block at its defaults: key 0.5, exposure 1, bright pass 50 / 1, two more (1/4.1, 3.5), a 1/30 frame
// time and adaptation rate 2, motion blur off but scaled, the filmic curve (0.22, 0.3, 0.1, 0.2, 0.01, 0.3, white
// 11.2, 1), the filter (3, 20), the grading (1, 0.2, 0.25, 2.2) and the second grading (four 1s, four 0s), the
// luminance (four 1s), the motion blur (2, 0.2, 0.1, 0; scales 1), the SSAO settings (0.3, 4, 0.3, 4, 0.2, 12000,
// 1.45, ...) and strengths (none); two words are filled with 0x0BADF00D.
SeToneMappingRefParams::SeToneMappingRefParams()
{
	m_middleGrey = 0.5f;
	m_bloomScale = 1.0f;
	m_bloomOffset = 50.0f;
	m_bloomThreshold = 1.0f;
	m_bloomSettingA = 1.0f / 4.1f;
	m_bloomSettingB = 3.5f;
	m_adaptFrameTime = 1.0f / 30.0f;
	m_motionBlurEnabled = 0;
	m_motionBlurGameUpdate = 1;
	m_adaptSpeed = 2.0f;
	m_curve[0] = 0.22f;
	m_curve[1] = g_SlSharedFloat_0_3;
	m_curve[2] = 0.1f;
	m_curve[3] = 0.2f;
	m_toe[0] = 0.01f;
	m_toe[1] = g_SlSharedFloat_0_3;
	m_toe[2] = 11.2f;
	m_toe[3] = 1.0f;
	m_filter[0] = 3.0f;
	m_filter[1] = 20.0f;
	m_filter[2] = 0.0f;
	m_filter[3] = 0.0f;
	m_grade[0] = 1.0f;
	m_grade[1] = 0.2f;
	m_grade[2] = 0.25f;
	m_grade[3] = 2.2f;
	m_colourBalance[0] = 1.0f;
	m_colourBalance[1] = 1.0f;
	m_colourBalance[2] = 1.0f;
	m_colourBalance[3] = 1.0f;
	m_colourOffset[0] = 0.0f;
	m_colourOffset[1] = 0.0f;
	m_colourOffset[2] = 0.0f;
	m_colourOffset[3] = 0.0f;
	m_colourGrading[0] = 1.0f;
	m_colourGrading[1] = 1.0f;
	m_colourGrading[2] = 1.0f;
	m_colourGrading[3] = 1.0f;
	m_motionBlur[0] = 2.0f;
	m_motionBlur[1] = 0.2f;
	m_motionBlur[2] = 0.1f;
	m_motionBlur[3] = 0.0f;
	m_ssaoFlags = 0;
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_motionBlurScale[i] = 1.0f;
	}
	m_ssao.m_radius1 = g_SlSharedFloat_0_3;
	m_ssao.m_falloffMul1 = 4.0f;
	m_ssao.m_falloffMul2 = 4.0f;
	m_ssao.m_radius2 = g_SlSharedFloat_0_3;
	m_ssao.m_nearDistance = 0.2f;
	m_ssao.m_farDistance = 12000.0f;
	m_ssao.m_unknown18[0] = 0.0f;
	m_ssao.m_unknown18[1] = 0.0f;
	m_ssao.m_range = 1.45f;
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_ssao.m_unknown24[i] = 0.0f;
	}
	m_ssao.m_tintColour[0] = 0.0f;
	m_ssao.m_tintColour[1] = 0.0f;
	m_ssao.m_tintColour[2] = 0.0f;
	m_ssao.m_tintColour[3] = 1.0f;
	m_ssaoSwitches[0] = 0.0f;
	m_ssaoSwitches[1] = 0.0f;
	m_ssaoSwitches[2] = 0.0f;
	m_ssaoSwitches[3] = 0.0f;
	m_guard[0] = 0x0BADF00D;
	m_guard[1] = 0x0BADF00D;
}

// The destructor has nothing of its own to do: the texture name, the grading texture and its node
// pointer go with their members, then the instance node's destructor runs.
SeToneMappingRefInstanceNode::~SeToneMappingRefInstanceNode()
{
}

SE_RTTI* SeToneMappingRefDefinitionNode::GetSE_RTTI() const
{
	return &SeToneMappingRefDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeToneMappingRefDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeToneMappingRefDefinitionNode::m_SE_RTTI;
}
