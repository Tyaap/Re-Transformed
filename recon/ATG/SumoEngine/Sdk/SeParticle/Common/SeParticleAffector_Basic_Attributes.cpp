// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticleAffector_Basic.h"
#include "SeParticleAffector_Basic_Attributes.h"

class SeMenu;

void SeInstanceParticleAffectorBasicNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SumoEngine\\SeInstanceParticleAffectorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SumoEngine\\SeInstanceParticleAffectorNode.bmp";
}

// 0x005195A0 folded into SeInstanceParticleAffectorCollisionNode::OnDelete on PC (identical code)
void SeInstanceParticleAffectorBasicNode::OnDelete()
{
	if (m_pAffector == 0)
	{
		return;
	}
	m_pAffector->Shutdown();
	SlInstanceParticleAffector* const affector = m_pAffector;
	if (affector != 0)
	{
		affector->~SlInstanceParticleAffector();
		g_SlParticleAllocator.m_pFree(affector);
	}
	m_pAffector = 0;
}

void SeDefinitionParticleAffectorBasicNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionParticleAffectorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionParticleAffectorNode.bmp";
	SeAttribute* const forceMode = attributes->AddChild("Force_Mode", SeDataType(0x505, 0, 0x7FFFFFFF), &m_forceMode, 1, -1, -1, 0);
	forceMode->AddEnumValue("GRAVITY", SlParticleAffectorForce_Gravity);
	forceMode->AddEnumValue("DIRECTION", SlParticleAffectorForce_Direction);
	forceMode->AddEnumValue("POINT", SlParticleAffectorForce_Point);
	forceMode->AddEnumValue("TWIST", SlParticleAffectorForce_Twist);
}
