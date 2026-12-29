// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticleManager.h"

class SeMenu;

void SeParticleManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	attributes->AddChild("MaxClipParticleSize", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_paramsScale, 1, -1, -1, 0);
	attributes->AddChild("MaxClipParticleDisabled", SeDataType(0x305, 0, 0x7FFFFFFF), &m_maxClipParticleDisabled, 1, -1, -1, 0);
}
