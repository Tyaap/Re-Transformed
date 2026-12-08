#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeShadow.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeShadow_Attributes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeDefinitionShadowNode.h"
#include <new>

// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.

class SeMenu;

void SeShadowManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0054AF70
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionShadowNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0054AF80
{
	m_SE_RTTI.m_pszNamePrefix = "SE_Shadow_";
}

void SeInstanceShadowNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("ShadowMapSetup", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("CascadDimensions0", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[0], 1, -1, -1, 0);
	attributes->AddChild("CascadDimensions1", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[1], 1, -1, -1, 0);
	attributes->AddChild("CascadDimensions2", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[2], 1, -1, -1, 0);
	attributes->AddChild("CascadDimensions3", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[3], 1, -1, -1, 0);
	attributes->AddChild("ShadowMapTask", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("NumSplits", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_iNumSplits, 1, -1, -1, 0);
	attributes->AddChild("AutoSplitDistances", SeDataType(0x305, 0, 0x7FFFFFFF), &m_settings.m_bAutoSplitDistances, 1, -1, -1, 0);
	attributes->AddChild("AutoSplitLambda", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fAutoSplitLambda, 1, -1, -1, 0);
	attributes->AddChild("AutoSplitMaxDist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fAutoSplitMaxDist, 1, -1, -1, 0);
	SeAttribute* const manualSplitDistance0 = attributes->AddChild("ManualSplitDistance0", SeDataType(kDataType_Float, 0, 0x7FFFFFFF),
		&m_settings.m_fManualSplitDistance[0], 1, -1, -1, 0);
	manualSplitDistance0->m_type.m_fMin = 0.1f;
	SeAttribute* const manualSplitDistance1 = attributes->AddChild("ManualSplitDistance1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF),
		&m_settings.m_fManualSplitDistance[1], 1, -1, -1, 0);
	manualSplitDistance1->m_type.m_fMin = 0.1f;
	SeAttribute* const manualSplitDistance2 = attributes->AddChild("ManualSplitDistance2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF),
		&m_settings.m_fManualSplitDistance[2], 1, -1, -1, 0);
	manualSplitDistance2->m_type.m_fMin = 0.1f;
	SeAttribute* const manualSplitDistance3 = attributes->AddChild("ManualSplitDistance3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF),
		&m_settings.m_fManualSplitDistance[3], 1, -1, -1, 0);
	manualSplitDistance3->m_type.m_fMin = 0.1f;
	attributes->AddChild("Artifacts", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const lightDist = attributes->AddChild("LightDist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fLightDist, 1, -1, -1, 0);
	lightDist->m_type.m_fMin = 0.0f;
	attributes->AddChild("ShadowMaskTask", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const filterScale0 = attributes->AddChild("FilterScale0", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[0], 1, -1, -1, 0);
	filterScale0->m_type.m_fMin = 0.0f;
	SeAttribute* const filterScale1 = attributes->AddChild("FilterScale1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[1], 1, -1, -1, 0);
	filterScale1->m_type.m_fMin = 0.0f;
	SeAttribute* const filterScale2 = attributes->AddChild("FilterScale2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[2], 1, -1, -1, 0);
	filterScale2->m_type.m_fMin = 0.0f;
	SeAttribute* const filterScale3 = attributes->AddChild("FilterScale3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[3], 1, -1, -1, 0);
	filterScale3->m_type.m_fMin = 0.0f;
	SeAttribute* const blendFactor = attributes->AddChild("BlendFactor", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fBlendFactor, 1, -1, -1, 0);
	blendFactor->m_type.m_fMin = 0.0f;
	SeAttribute* const biasOffset = attributes->AddChild("BiasOffset", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fBiasOffset, 1, -1, -1, 0);
	biasOffset->m_type.m_fMin = 0.0f;
	SeAttribute* const biasScale = attributes->AddChild("BiasScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_settings.m_fBiasScale, 1, -1, -1, 0);
	biasScale->m_type.m_fMin = 0.0f;
}

// the SeShadowSettings and SeInstanceShadowNode constructors are in SeShadow.cpp, before
// OnUpdateShadowParams and the SeCreateNode instances.
int SeInstanceShadowNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x00536700 folded on PC with HUD::DisplayListNode::OnCreate
int SeInstanceShadowNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return SeInstanceNode::OnCreate();
}
