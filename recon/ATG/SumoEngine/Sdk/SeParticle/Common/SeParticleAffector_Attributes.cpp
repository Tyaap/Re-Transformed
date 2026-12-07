#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticle/Common/SeParticleAffector.h"

#include "SeParticle/Common/SeParticleSystem.h"
#include "SeParticleAffectorNode.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SlCore/Common/SlDebug.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files).

class SeMenu;

int SeDefinitionParticleAffectorNode::OnCreatedObjectFromFile()
{
	SeGraphNode* const system = static_cast<SeGraphNode*>(this)->FindAncestorThatDerivesFrom(SeDefinitionParticleSystemNode::m_SE_RTTI);
	m_pSystem = system;
	OnCreate();
	if (m_tuning.m_range == 0.0f && m_tuning.m_falloff == SlParticleAffectorFalloff_Default)
	{
		const char* name = GetName();
		SlDebugPrintf(SlDebugLevel_Error, "Falloff radius is zero, please fix. Converting To No-Falloff: %s", name);
		m_tuning.m_falloff = SlParticleAffectorFalloff_None;
	}
	ReflectAttributeChanges();
	return 1;
}

void SeInstanceParticleAffectorNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	m_SE_RTTI.m_managerListVisible = 0;
	attributes->AddChild("ForceMultiplier", SeDataType(7, 0, 0x7FFFFFFF), &m_scale, 1, -1, -1, 0);
}

int SeInstanceParticleAffectorNode::OnCreatedObjectFromFile()
{
	SeGraphNode* const system = static_cast<SeGraphNode*>(this)->FindAncestorThatDerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI);
	m_pSystem = system;
	if (GetDefinitionPtr() != 0 && m_pAffector == 0)
	{
		SlInstanceParticleSystem* const systemInstance = m_pSystem != 0 ? static_cast<SeInstanceParticleSystemNode*>(m_pSystem.Get())->m_pSystem.Get() : 0;
		if (systemInstance == 0)
		{
			const char* name = GetName();
			SlDebugPrintf(SlDebugLevel_Info, "Instance (%s). Definition not resolved yet. Should Happen later.", name);
		}
		else
		{
			SlDefinitionParticleAffector* const affector = static_cast<const SeDefinitionParticleAffectorNode*>(m_pDefinition.Get())->m_pAffector;
			SlInstanceParticleAffector* const created = affector->Instance(systemInstance);
			if (m_pAffector != created)
			{
				m_pAffector = created;
				return 1;
			}
		}
	}
	return 1;
}

void SeDefinitionParticleAffectorNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	m_SE_RTTI.m_managerListVisible = 0;
	attributes->AddChild("Force", SeDataType(7, 0, 0x7FFFFFFF), &m_tuning.m_strength, 1, -1, -1, 0);
	attributes->AddChild("Force_Rand", SeDataType(7, 0, 0x7FFFFFFF), &m_tuning.m_noiseAmplitude, 1, -1, -1, 0);
	attributes->AddChild("Random_Speed", SeDataType(7, 0, 0x7FFFFFFF), &m_tuning.m_noiseSpeed, 1, -1, -1, 0);
	attributes->AddChild("Falloff_Power", SeDataType(7, 0, 0x7FFFFFFF), &m_tuning.m_falloffExponent, 1, -1, -1, 0);
	attributes->AddChild("RadiusA", SeDataType(7, 0, 0x7FFFFFFF), &m_tuning.m_range, 1, -1, -1, 0);
	SeAttribute* const child6 = attributes->AddChild("Falloff_Mode", SeDataType(1285, 0, 0x7FFFFFFF), &m_tuning.m_falloff, 1, -1, -1, 0);
	child6->AddEnumValue("NONE", SlParticleAffectorFalloff_None);
	child6->AddEnumValue("DEFAULT", SlParticleAffectorFalloff_Default);
	child6->AddEnumValue("DSQRD", SlParticleAffectorFalloff_DSqrd);
	attributes->AddChild("AffectorSetID", SeDataType(5, 0, 0x7FFFFFFF), &m_styleBit, 1, -1, -1, 0);
}
