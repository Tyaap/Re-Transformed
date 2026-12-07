// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"
#include "SeParticle/Common/SeParticleAffector_Collision_Attributes.h"
#include "SeParticleAffectorNode.inl"

class SeMenu;

void SeInstanceParticleAffectorCollisionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SumoEngine\\SeInstanceParticleAffectorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SumoEngine\\SeInstanceParticleAffectorNode.bmp";
}

void SeDefinitionParticleAffectorCollisionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionParticleAffectorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionParticleAffectorNode.bmp";
	attributes->AddChild("Sphere_Radius", SeDataType(16, 0, 0x7FFFFFFF), &m_sphereRadius, 1, -1, -1, 0);
	attributes->AddChild("Plane_Rect", SeDataType(16, 0, 0x7FFFFFFF), &m_planeRect, 1, -1, -1, 0);
	SeAttribute* const child3 = attributes->AddChild("Collision_Shape", SeDataType(1285, 0, 0x7FFFFFFF), &m_shape, 1, -1, -1, 0);
	child3->AddEnumValue("SPHERE", 0);
	child3->AddEnumValue("QUAD", 1);
	SeAttribute* const child4 = attributes->AddChild("Collision_Type", SeDataType(1285, 0, 0x7FFFFFFF), &m_response, 1, -1, -1, 0);
	child4->AddEnumValue("KILL", 0);
	child4->AddEnumValue("REFLECT", 1);
}
