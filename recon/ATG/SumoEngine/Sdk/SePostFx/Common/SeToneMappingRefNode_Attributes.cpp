// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeRender/Common/SeTexture.h"
#include "SePostFx/Common/SeToneMappingRefNode.h"
#include "SePostFx/Common/SeToneMappingRefNode_Attributes.h"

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
	attributes->AddChild("ToneMapping", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Filmic_ToneMapping", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child3 = attributes->AddChild("Shoulder_Strength", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_curve[0], 1, -1, -1, 0);
	child3->m_type.m_fMin = 0.0011f;
	SeAttribute* const child4 = attributes->AddChild("Linear_Strength", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_curve[1], 1, -1, -1, 0);
	child4->m_type.m_fMin = 0.0001f;
	SeAttribute* const child5 = attributes->AddChild("Linear_Angle", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_curve[2], 1, -1, -1, 0);
	child5->m_type.m_fMin = 0.001f;
	SeAttribute* const child6 = attributes->AddChild("Toe_Strength", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_curve[3], 1, -1, -1, 0);
	child6->m_type.m_fMin = 0.001f;
	SeAttribute* const child7 = attributes->AddChild("Toe_Numerator", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_toe[0], 1, -1, -1, 0);
	child7->m_type.m_fMin = 0.0001f;
	SeAttribute* const child8 = attributes->AddChild("Toe_Denominator", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_toe[1], 1, -1, -1, 0);
	child8->m_type.m_fMin = 0.0001f;
	SeAttribute* const child9 = attributes->AddChild("LinearWhitePointValue", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_toe[2], 1, -1, -1, 0);
	child9->m_type.m_fMin = 0.0001f;
	attributes->AddChild("ExposureMul", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_toe[3], 1, -1, -1, 0);
	attributes->AddChild("Maximum_Exposure", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_filter[1], 1, -1, -1, 0);
	attributes->AddChild("Minimum_Exposure", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_filter[0], 1, -1, -1, 0);
	attributes->AddChild("AdaptSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_adaptSpeed, 1, -1, -1, 0);
	attributes->AddChild("Bloom", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child15 = attributes->AddChild("Bloom_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_bloomScale, 1, -1, -1, 0);
	child15->m_type.m_fMin = 0.0f;
	SeAttribute* const child16 = attributes->AddChild("Bloom_Offset", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_bloomOffset, 1, -1, -1, 0);
	child16->m_type.m_fMin = 0.0f;
	SeAttribute* const child17 = attributes->AddChild("Bloom_Threshold", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_bloomThreshold, 1, -1, -1, 0);
	child17->m_type.m_fMin = 0.0f;
	SeAttribute* const child18 = attributes->AddChild("Bloom_Show_Only", SeDataType(775, 0, 0x7FFFFFFF), &m_params.m_filter[2], 1, -1, -1, 0);
	child18->m_type.m_fMin = 0.0f;
	attributes->AddChild("Colour_Grading", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("ColourGradingTexture", SeDataType(2582, 0, 0x7FFFFFFF), &m_params.m_colourGradingTexture, 1, -1, -1, 0)->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	SeAttribute* const child21 = attributes->AddChild("ColourGrading", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_colourGrading[3], 1, -1, -1, 0);
	child21->m_type.m_fMin = 0.0f;
	attributes->AddChild("Feature_Control", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child23 = attributes->AddChild("ExposureKeyValue", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_grade[1], 1, -1, -1, 0);
	child23->m_type.m_fMin = 0.0f;
	SeAttribute* const child24 = attributes->AddChild("VITAToneMappingValue", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_grade[2], 1, -1, -1, 0);
	child24->m_type.m_fMin = 0.0f;
	SeAttribute* const child25 = attributes->AddChild("ColourBalance", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_colourBalance[3], 1, -1, -1, 0);
	child25->m_type.m_fMin = 0.0f;
	attributes->AddChild("Motion_Blur", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_Enabled", SeDataType(5, 0, 0x7FFFFFFF), &m_params.m_motionBlurEnabled, 1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_GameUpdate", SeDataType(5, 0, 0x7FFFFFFF), &m_params.m_motionBlurGameUpdate, 1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_Blend", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_motionBlur[0], 1, -1, -1, 0);
	attributes->AddChild("Motion_Blur_Range", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_motionBlur[1], 1, -1, -1, 0);
	attributes->AddChild("Starting_blend_distance", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_motionBlur[2], 1, -1, -1, 0);
	attributes->AddChild("SSAO", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child33 = attributes->AddChild("Enabled", SeDataType(775, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[0], 1, -1, -1, 0);
	child33->m_type.m_fMin = 0.0f;
	SeAttribute* const child34 = attributes->AddChild("Blur_enabled", SeDataType(775, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[1], 1, -1, -1, 0);
	child34->m_type.m_fMin = 0.0f;
	SeAttribute* const child35 = attributes->AddChild("Post_blur_gauss_enabled", SeDataType(775, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[3], 1, -1, -1, 0);
	child35->m_type.m_fMin = 0.0f;
	SeAttribute* const child36 = attributes->AddChild("Show_only", SeDataType(775, 0, 0x7FFFFFFF), &m_params.m_ssaoSwitches[2], 1, -1, -1, 0);
	child36->m_type.m_fMin = 0.0f;
	attributes->AddChild("TintColour", SeDataType(17, 0, 0x7FFFFFFF), &m_params.m_ssao.m_tintColour, 1, -1, -1, 0);
	attributes->AddChild("Radius_1", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_ssao.m_radius1, 1, -1, -1, 0);
	attributes->AddChild("Falloff_Mul_1", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_ssao.m_falloffMul1, 1, -1, -1, 0);
	attributes->AddChild("Radius_2", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_ssao.m_radius2, 1, -1, -1, 0);
	attributes->AddChild("Falloff_Mul_2", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_ssao.m_falloffMul2, 1, -1, -1, 0);
	attributes->AddChild("Range", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_ssao.m_range, 1, -1, -1, 0);
}

// The reference node's parameter block (0x128 bytes, by word) constructed at its defaults: key 0.5, exposure
// 1, bright pass 50 / 1, two more (1/4.1, 3.5), a 1/30 frame time and adaptation rate 2, motion blur off but
// scaled, the filmic curve (0.22, 0.3, 0.1, 0.2, 0.01, 0.3, white 11.2, 1), the filter (3, 20), the grading
// (1, 0.2, 0.25, 2.2) and the second grading (four 1s, four 0s), the luminance (four 1s), the motion blur (2,
// 0.2, 0.1, 0; scales 1), the SSAO settings (0.3, 4, 0.3, 4, 0.2, 12000, 1.45, ...) and strengths (none); two
// words are filled with 0x0BADF00D.
float g_SlSharedFloat_0_3 = 0.3f;     // 0x00BC3190 (0.3)

SeToneMappingRefParams::SeToneMappingRefParams()
{
	const float third = g_SlSharedFloat_0_3;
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
	// the grading texture pointers start empty: their constructors clear them
	m_curve[0] = 0.22f;
	m_curve[1] = third;
	m_curve[2] = 0.1f;
	m_curve[3] = 0.2f;
	m_toe[0] = 0.01f;
	m_toe[1] = third;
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
	m_ssao.m_radius1 = third;
	m_ssao.m_falloffMul1 = 4.0f;
	m_ssao.m_falloffMul2 = 4.0f;
	m_ssao.m_radius2 = third;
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
