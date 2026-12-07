// The setup holds ten DriveModeWeaponEffectSetupParams of 0x80 bytes: the car, boat and plane
// WeaponEffectSetupParams (0x20 bytes each) and a fourth that is only constructed. The entry order follows
// the table of names (Default, HomingMissile, IceCannon, ExplosionBomb,
// ExplosionMine, ExplosionRocket, ExplosionNonHomingRocket, ExplosionAllStarMine,
// ExplosionAllStarRocket, FirstPlaceAttack).
// The order does not matter to the result except for the XML element order.
// Identifiers that are not from the matched symbols are
// descriptive guesses: the members of WeaponEffectSetupParams (named after the XML names in
// w31.overrides.csv), kNumEffects
// and the parameter names. The trailing arguments of SlXML::Access* are read as
// (flags; minimum, maximum, step), as in BoostTypeSetup.cpp.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponEffectSetup.h"
#include "WeaponEffectSetupParams.h"
#include <stdio.h>
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlPhysics/Common/SlXMLFileLoader.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/WeaponFx.h"

// names of the ten weapon effects
const char* g_WeaponEffectNames[10] = {
	"Default", "HomingMissile", "IceCannon", "ExplosionBomb", "ExplosionMine", "ExplosionRocket",
	"ExplosionNonHomingRocket", "ExplosionAllStarMine", "ExplosionAllStarRocket", "FirstPlaceAttack"
};    // 0x00A3B204

namespace
{
	const int kNumEffects = 10;

	const unsigned int kNameBufferSize = 256;

	// flags of SlXML::AccessAttribute: the effect element may be missing when loading
	const unsigned int kAttributeCreate = 1;
}

// The table only constructs its parameter blocks.
WeaponEffectSetup::WeaponEffectSetup()
{
}
// The defaults of one effect's parameters for one vehicle type.
WeaponEffectSetupParams::WeaponEffectSetupParams()
{
	m_totalDuration = 0.25f;
	m_applyPhysicsForce = 0;
	m_playerDurationModifier = 1.0f;
	m_animatedEffectDuration = 2.0f;
	m_accnUp = 277.0f;
	m_accnAway = 635.0f;
	m_accnAwayComOffsetZ = 0.6f;
	m_strengthIncCooldown = 2.0f;
}

void WeaponEffectSetupParams::Serialise(SlXMLAttribute* attribute, const char* prefix, unsigned int flags)
{
	char name[kNameBufferSize];

	sprintf(name, "%s_%s", prefix, "Total_Duration");
	SlXML::AccessF32(attribute, name, &m_totalDuration, flags, 0.0f, 10.0f, 0.001f);

	sprintf(name, "%s_%s", prefix, "Player_Duration_Modifier");
	SlXML::AccessF32(attribute, name, &m_playerDurationModifier, flags, 0.0f, 10.0f, 0.001f);

	sprintf(name, "%s_%s", prefix, "Animated_Effect_Duration");
	SlXML::AccessF32(attribute, name, &m_animatedEffectDuration, flags, 0.0f, 60.0f, 0.001f);

	sprintf(name, "%s_%s", prefix, "Strength_Inc_Cooldown");
	SlXML::AccessF32(attribute, name, &m_strengthIncCooldown, flags, 0.0f, 10.0f, 0.001f);

	sprintf(name, "%s_%s", prefix, "Apply_Physics_Force");
	SlXML::AccessBool(attribute, name, &m_applyPhysicsForce, flags);

	sprintf(name, "%s_%s", prefix, "Physics_Force");
	SlXML::AccessGap(attribute, name, flags);

	sprintf(name, "%s_%s", prefix, "Accn_Up");
	SlXML::AccessF32(attribute, name, &m_accnUp, flags, 0.0f, 100000.0f, 0.01f);

	sprintf(name, "%s_%s", prefix, "Accn_Away");
	SlXML::AccessF32(attribute, name, &m_accnAway, flags, 0.0f, 100000.0f, 0.01f);

	sprintf(name, "%s_%s", prefix, "Accn_Away_COM_OffsetZ");
	SlXML::AccessF32(attribute, name, &m_accnAwayComOffsetZ, flags, -5.0f, 5.0f, 0.001f);
}

// One effect: the car, boat and plane parameters, each after a gap labelled with its vehicle.
void DriveModeWeaponEffectSetupParams::Serialise(SlXMLAttribute* attribute, unsigned int flags)
{
	SlXML::AccessGap(attribute, "Car", flags);
	m_car.Serialise(attribute, "Car", flags);
	SlXML::AccessGap(attribute, "Boat", flags);
	m_boat.Serialise(attribute, "Boat", flags);
	SlXML::AccessGap(attribute, "Plane", flags);
	m_plane.Serialise(attribute, "Plane", flags);
}

void WeaponEffectSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	for (int effect = kNumEffects - 1; effect >= 0; --effect)
	{
		SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, g_WeaponEffectNames[effect], flags, kAttributeCreate);
		if (attribute != 0)
		{
			m_effects[effect].Serialise(attribute, flags);
		}
	}
}

// Serialise(): reads the "WeaponEffects" attribute of the weapon effects XML (the loaded file
// 0x00BD02A8, size 0x00BD02C8; nothing when the file has no root), writes it back into a new
// "WeaponEffects" attribute and exposes that to the tuning listener.
void WeaponEffectSetup::Serialise()
{
	SlXMLFileLoader loader(static_cast<const unsigned char*>(GameDatabase::m_pWeaponEffectXMLFile), GameDatabase::m_weaponEffectXMLFileSize);
	SlXMLAttribute* effects = 0;
	if (loader.m_roots.m_count != 0)
	{
		effects = SlXML::AccessAttribute(loader.m_roots[0], "WeaponEffects", 1, 1);
	}
	Serialise(effects, 1);
	SlXMLAttribute attribute(SlStringT<char>("WeaponEffects"));
	Serialise(&attribute, 0);
	attribute.ExposeVariabes(SlPhysicsManager::ms_pConnectionListener, 0, 0, 0, 3);
}

// the "WeaponEffects" variables taken off the connection listener again (UnexposeVariables is an
// empty body in this build)
void WeaponEffectSetup::DestroyExposedVars()
{
	SlXMLAttribute attribute(SlStringT<char>("WeaponEffects"));
	attribute.UnexposeVariables(SlPhysicsManager::ms_pConnectionListener, 0);
}
