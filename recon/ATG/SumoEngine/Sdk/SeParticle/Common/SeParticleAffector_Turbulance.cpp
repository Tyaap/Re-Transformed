// SlDefinitionParticleSystem::RemoveAffector sits in this file's PC block after OnCreate.
//
// Identifiers that are not from the matched symbols are the
// descriptive guesses listed in SeParticleAffector_Basic.cpp, plus kAffector_Block0..3 and
// CopyVector4.
#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector_Turbulance.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeParticleAffectorNode.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include <new>

// 0x00BC6620: the function pointer the SlParticle objects are allocated through (size, alignment).
#include "SlParticle/Common/SlParticleAllocator.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeParticleManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeParticle/Common/SeParticleAffector.h"

namespace
{
	const unsigned int kAffector_Alignment = 0x10;
}

// The game starting resets the affector's variables (its time), and the result (by value) has no flags.
SeOnGameResult SeInstanceParticleAffectorNode::OnGameStart(unsigned int)
{
	if (m_pAffector != 0)
	{
		m_pAffector->ResetVars();
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

// SeDefinitionParticleAffectorTurbulanceNode

SeManagerBase* SeDefinitionParticleAffectorTurbulanceNode::GetManager() const
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionParticleAffectorTurbulanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleAffectorTurbulanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleAffectorTurbulanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Lets the base class run first, then copies this node's four vectors into the affector.
void SeDefinitionParticleAffectorTurbulanceNode::ReflectAttributeChanges()
{
	SeDefinitionParticleAffectorNode::ReflectAttributeChanges();

	if (m_pAffector != 0)
	{
		static_cast<SlDefinitionParticleAffector_Turbulance*>(m_pAffector.Get())->m_magnitude = m_magnitude;
		static_cast<SlDefinitionParticleAffector_Turbulance*>(m_pAffector.Get())->m_frequency = m_frequency;
		static_cast<SlDefinitionParticleAffector_Turbulance*>(m_pAffector.Get())->m_speed = m_speed;
		static_cast<SlDefinitionParticleAffector_Turbulance*>(m_pAffector.Get())->m_offset = m_offset;
	}
}
// Creates the SlParticle affector this node wraps.
int SeDefinitionParticleAffectorTurbulanceNode::OnCreate()
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlDefinitionParticleAffector_Turbulance), kAffector_Alignment);
	SlDefinitionParticleAffector_Turbulance* const affector = new (memory) SlDefinitionParticleAffector_Turbulance();

	m_pAffector = affector;
	if (m_pAffector != 0)
	{
		m_pAffector->Init();
		return 1;
	}
	return 0;
}

// Swap-removes an affector definition from the library system's list: the last entry moves into the
// found one's place.
void SlDefinitionParticleSystem::RemoveAffector(SlDefinitionParticleAffector* affector)
{
	const int index = m_affectors.Find(affector);
	if (index != -1)
	{
		m_affectors.m_ppData[index] = m_affectors.m_ppData[m_affectors.m_uCount - 1];
		--m_affectors.m_uCount;
	}
}

// Creates the instance node for this definition, under the given name or else under the
// definition's own name, and fills it in from the definition.
SePtr<SeInstanceNode > SeDefinitionParticleAffectorTurbulanceNode::Instance(const char* name, SeInstanceNode* parent,
	unsigned int flags)
{
	SePtr<SeInstanceParticleAffectorTurbulanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleAffectorTurbulanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceParticleAffectorTurbulanceNode>(this, GetName(), m_uid);
	}
	SeDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	InstanceData(instance);                                 // SeDefinitionTransformNode, direct call
	// The local is released after the result has taken its own reference
	// (presumably a conversion from the SePtr of the derived node class).
	return SePtr<SeInstanceNode >(instance.Get());
}

// SeInstanceParticleAffectorTurbulanceNode

SE_RTTI* SeInstanceParticleAffectorTurbulanceNode::GetSE_RTTI() const
{
	return &SeInstanceParticleAffectorTurbulanceNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleAffectorTurbulanceNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleAffectorTurbulanceNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleAffectorTurbulanceNode::GetManager() const
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceParticleAffectorTurbulanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleAffectorTurbulanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleAffectorTurbulanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// a turbulence affector: magnitude, frequency and speed 1, no offset
// SeDefinitionParticleAffectorTurbulanceNode() is defined in the SE_RTTI part of this file (SeParticleAffector_Turbulance_SE_RTTI.cpp; inlined by SeCreateObject / SePlacementNew)

SE_RTTI* SeInstanceParticleAffectorNode::GetSE_RTTI() const
{
	return &SeInstanceParticleAffectorNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleAffectorNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleAffectorNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleAffectorTurbulanceNode::GetSE_RTTI() const
{
	return &SeDefinitionParticleAffectorTurbulanceNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleAffectorTurbulanceNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleAffectorTurbulanceNode::m_SE_RTTI;
}

int SeDefinitionParticleAffectorTurbulanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeInstanceParticleAffectorTurbulanceNode::OnCreatedObjectFromFile()
{
	return 1;
}
