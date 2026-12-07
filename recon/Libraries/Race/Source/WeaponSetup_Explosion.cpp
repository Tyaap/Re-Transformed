// An explosion's setup (0x24 bytes): has collision (bool), time, blast radius, reaction animation (-1..2),
// blast repel enabled, repel strength max, repel strength min, effect parent position only (bool),
// racer offset Y.
// The group holds three of them: "Land", "Water" and "Air".
// The generated classes have no members; offsets are
// read directly. The member names are from the XML names.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponSetup_Explosion.h"
#include "WeaponSetup_ExplosionGroup.h"
#include "Libraries/Race/Source/WeaponFx.h"

class SlXMLAttribute;

// One surface's explosion defaults; the XML may override them.
WeaponSetup_Explosion::WeaponSetup_Explosion()
{
	m_hasCollision = 1;
	m_time = 2.0f;
	m_blastRadius = 5.0f;
	m_explosionReactionAnim = kReaction_Detonate;
	m_blastRepelEnabled = 0;
	m_strengthMax = 25.0f;
	m_strengthMin = 15.0f;
	m_effectParentPositionOnly = 1;
	m_racerOffsetY = 0.0f;
}

void WeaponSetup_Explosion::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	if (group == 0)
	{
		return;
	}

	SlXML::AccessF32(group, "Time", &m_time, flags, 0.0f, 360.0f, 0.25f);
	SlXML::AccessBool(group, "HasCollision", &m_hasCollision, flags);
	SlXML::AccessF32(group, "Blast_Radius", &m_blastRadius, flags, 0.0f, 60.0f, 0.25f);
	SlXML::AccessS32(group, "Explosion_Reaction_Anim", &m_explosionReactionAnim, flags, -1, 2);
	SlXML::AccessBool(group, "Effect_Parent_Position_Only", &m_effectParentPositionOnly, flags);

	SlXML::AccessGap(group, "BlastRepel", flags);
	SlXML::AccessBool(group, "Blast_Repel_Enabled", &m_blastRepelEnabled, flags);
	SlXML::AccessF32(group, "Strength_Max", &m_strengthMax, flags, 0.0f, 200.0f, 0.5f);
	SlXML::AccessF32(group, "Strength_Min", &m_strengthMin, flags, 0.0f, 200.0f, 0.5f);

	SlXML::AccessGap(group, "ImpactOffset", flags);
	SlXML::AccessF32(group, "RacerOffsetY", &m_racerOffsetY, flags, 0.0f, 10.0f, 0.01f);
}

void WeaponSetup_ExplosionGroup::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);

	m_land.Serialise(group, "Land", flags);
	m_water.Serialise(group, "Water", flags);
	m_air.Serialise(group, "Air", flags);
}
