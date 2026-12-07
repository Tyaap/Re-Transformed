#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeRender/Common/SeShadow.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "SeRender/Common/SeShadow_Attributes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeDefinitionShadowNode.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).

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
	attributes->AddChild("ShadowMapSetup", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("CascadDimensions0", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[0], 1, -1, -1, 0);
	attributes->AddChild("CascadDimensions1", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[1], 1, -1, -1, 0);
	attributes->AddChild("CascadDimensions2", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[2], 1, -1, -1, 0);
	attributes->AddChild("CascadDimensions3", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_uCascadeDimensions[3], 1, -1, -1, 0);
	attributes->AddChild("ShadowMapTask", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("NumSplits", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_settings.m_iNumSplits, 1, -1, -1, 0);
	attributes->AddChild("AutoSplitDistances", SeDataType(773, 0, 0x7FFFFFFF), &m_settings.m_bAutoSplitDistances, 1, -1, -1, 0);
	attributes->AddChild("AutoSplitLambda", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fAutoSplitLambda, 1, -1, -1, 0);
	attributes->AddChild("AutoSplitMaxDist", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fAutoSplitMaxDist, 1, -1, -1, 0);
	SeAttribute* const child11 = attributes->AddChild("ManualSplitDistance0", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fManualSplitDistance[0], 1, -1, -1, 0);
	child11->m_type.m_fMin = 0.1f;
	SeAttribute* const child12 = attributes->AddChild("ManualSplitDistance1", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fManualSplitDistance[1], 1, -1, -1, 0);
	child12->m_type.m_fMin = 0.1f;
	SeAttribute* const child13 = attributes->AddChild("ManualSplitDistance2", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fManualSplitDistance[2], 1, -1, -1, 0);
	child13->m_type.m_fMin = 0.1f;
	SeAttribute* const child14 = attributes->AddChild("ManualSplitDistance3", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fManualSplitDistance[3], 1, -1, -1, 0);
	child14->m_type.m_fMin = 0.1f;
	attributes->AddChild("Artifacts", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child16 = attributes->AddChild("LightDist", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fLightDist, 1, -1, -1, 0);
	child16->m_type.m_fMin = 0.0f;
	attributes->AddChild("ShadowMaskTask", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child18 = attributes->AddChild("FilterScale0", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[0], 1, -1, -1, 0);
	child18->m_type.m_fMin = 0.0f;
	SeAttribute* const child19 = attributes->AddChild("FilterScale1", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[1], 1, -1, -1, 0);
	child19->m_type.m_fMin = 0.0f;
	SeAttribute* const child20 = attributes->AddChild("FilterScale2", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[2], 1, -1, -1, 0);
	child20->m_type.m_fMin = 0.0f;
	SeAttribute* const child21 = attributes->AddChild("FilterScale3", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fFilterScale[3], 1, -1, -1, 0);
	child21->m_type.m_fMin = 0.0f;
	SeAttribute* const child22 = attributes->AddChild("BlendFactor", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fBlendFactor, 1, -1, -1, 0);
	child22->m_type.m_fMin = 0.0f;
	SeAttribute* const child23 = attributes->AddChild("BiasOffset", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fBiasOffset, 1, -1, -1, 0);
	child23->m_type.m_fMin = 0.0f;
	SeAttribute* const child24 = attributes->AddChild("BiasScale", SeDataType(7, 0, 0x7FFFFFFF), &m_settings.m_fBiasScale, 1, -1, -1, 0);
	child24->m_type.m_fMin = 0.0f;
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
