// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticleAffector_Collision.h"
#include "SeParticleAffector_Collision_Attributes.h"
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
	attributes->AddChild("Sphere_Radius", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_sphereRadius, 1, -1, -1, 0);
	attributes->AddChild("Plane_Rect", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_planeRect, 1, -1, -1, 0);
	SeAttribute* const collisionShape = attributes->AddChild("Collision_Shape", SeDataType(0x505, 0, 0x7FFFFFFF), &m_shape, 1, -1, -1, 0);
	collisionShape->AddEnumValue("SPHERE", 0);
	collisionShape->AddEnumValue("QUAD", 1);
	SeAttribute* const collisionType = attributes->AddChild("Collision_Type", SeDataType(0x505, 0, 0x7FFFFFFF), &m_response, 1, -1, -1, 0);
	collisionType->AddEnumValue("KILL", 0);
	collisionType->AddEnumValue("REFLECT", 1);
}
