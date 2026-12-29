// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeLight.h"
#include "SeLightData.h"

class SeMenu;

// A light loaded without light group flags (bits 15 .. 26 of its light flags, the SeLightData base) lights
// every group.
int SeInstanceLightNode::OnCreatedObjectFromFile()
{
	if ((m_lightFlags & (kLightFlag_LayerLowMask | kLightFlag_LayerHighMask)) == 0)
	{
		SetLightGroupFlags(0x3FFFF);
	}
	return 1;
}

void SeDefinitionLightNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszNamePrefix = "SE_LIGHT_";
}

void SeLightManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	attributes->AddChild("Debug", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Show_Range", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_showRange, -1, -1, -1, 0);
}

void SeInstanceLightNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("LightDataFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_lightFlags, 1, -1, -1, 0);
	attributes->AddChild("Light Type", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	SeAttribute* const lightType = attributes->AddChild("Light_Type", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_lightFlags, 3, 0, 7, 0);
	lightType->AddEnumValue("Ambient", 0);
	lightType->AddEnumValue("Directional", 1);
	lightType->AddEnumValue("Point", 2);
	lightType->AddEnumValue("Spot", 3);
	attributes->AddChild("Box_Light", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 0, 14, 0);
	attributes->AddChild("All Lights", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	attributes->AddChild("Colour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	attributes->AddChild("SpecularMultiplier", SeDataType(0x10007, 0, 0x7FFFFFFF), &m_colour[3], 1, -1, -1, 0);
	attributes->AddChild("IntensityMultiplyer", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_intensity, 1, -1, -1, 0);
	attributes->AddChild("Positional Lights", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	attributes->AddChild("Inner_Radius", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_range, 1, -1, -1, 0);
	attributes->AddChild("Outer_Radius", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_falloff, 1, -1, -1, 0);
	SeAttribute* const falloff = attributes->AddChild("Falloff", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_attenuation, 1, -1, -1, 0);
	falloff->m_type.m_fMin = 0.0f;
	attributes->AddChild("Spot Lights", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	attributes->AddChild("Inner_Cone_Angle", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_innerAngle, 1, -1, -1, 0);
	attributes->AddChild("Outer_Cone_Angle", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_outerAngle, 1, -1, -1, 0);
	attributes->AddChild("Shadows", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	attributes->AddChild("Shadow_Light", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 7, -1, 0);
	attributes->AddChild("Light Groups", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), &m_colour, 1, -1, -1, 0);
	attributes->AddChild("LightGroup0", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 15, -1, 0);
	attributes->AddChild("LightGroup1", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 16, -1, 0);
	attributes->AddChild("LightGroup2", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 17, -1, 0);
	attributes->AddChild("LightGroup3", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 18, -1, 0);
	attributes->AddChild("LightGroup4", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 19, -1, 0);
	attributes->AddChild("LightGroup5", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 20, -1, 0);
	attributes->AddChild("LightUser0", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 23, -1, 0);
	attributes->AddChild("LightUser1", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 24, -1, 0);
	attributes->AddChild("LightOverlays", SeDataType(0x305, 0, 0x7FFFFFFF), &m_lightFlags, 1, 25, -1, 0);
}
