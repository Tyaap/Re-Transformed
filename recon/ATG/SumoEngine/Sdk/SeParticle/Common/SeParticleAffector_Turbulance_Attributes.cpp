// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticleAffector_Turbulance.h"
#include "SeParticleAffector_Collision.h"

class SeMenu;

void SeInstanceParticleAffectorTurbulanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SumoEngine\\SeInstanceParticleAffectorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SumoEngine\\SeInstanceParticleAffectorNode.bmp";
}

void SeDefinitionParticleAffectorTurbulanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionParticleAffectorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionParticleAffectorNode.bmp";
	attributes->AddChild("Magnitude", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_magnitude, 1, -1, -1, 0);
	attributes->AddChild("Frequency", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_frequency, 1, -1, -1, 0);
	attributes->AddChild("Speed", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_speed, 1, -1, -1, 0);
	attributes->AddChild("Offset", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_offset, 1, -1, -1, 0);
}
