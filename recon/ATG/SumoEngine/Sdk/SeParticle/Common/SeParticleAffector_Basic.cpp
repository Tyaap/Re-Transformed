// Identifiers that are not from the matched symbols are descriptive guesses: the two g_*_RTTI names, g_SlParticleAlloc,
// g_SeNodeDirtyBits, NodeVirtualReturningInt, Affector, AtOffset, RttiField, kNoName, every k* constant and all locals and
// parameter names; also SeNodeBase::SetNameInternal, SeNodeBase::RegisterWithOwner and the SeInstanceParticleAffectorNode
// constructor (requested in the manual file).
#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector_Basic.h"
#include "SeParticle/Common/SeParticleAffector_Basic_Attributes.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeParticleAffectorNode.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include <new>

// 0x00BC6620: the function pointer the SlParticle objects are allocated through (size, alignment).
#include "SlParticle/Common/SlParticleAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"
#include "SeParticle/Common/SeParticleAffector_Collision_Attributes.h"
#include "SeParticle/Common/SeParticleAffector.h"

#include "SeParticle/Common/SeParticleAffector_Turbulance.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeParticleManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"

namespace
{
	const unsigned int kAffector_Alignment = 0x10;
}

// SeDefinitionParticleAffectorBasicNode

SeManagerBase* SeDefinitionParticleAffectorBasicNode::GetManager() const
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionParticleAffectorBasicNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleAffectorBasicNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleAffectorBasicNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Copies this node's one attribute into the affector, then lets the base class do the rest.
void SeDefinitionParticleAffectorBasicNode::ReflectAttributeChanges()
{
	if (m_pAffector != 0)
	{
		static_cast<SlDefinitionParticleAffector_Basic*>(m_pAffector.Get())->m_kind = m_forceMode;
	}
	SeDefinitionParticleAffectorNode::ReflectAttributeChanges();
}

// Creates the SlParticle affector this node wraps.
int SeDefinitionParticleAffectorBasicNode::OnCreate()
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlDefinitionParticleAffector_Basic), kAffector_Alignment);
	SlDefinitionParticleAffector_Basic* const affector = new (memory) SlDefinitionParticleAffector_Basic();

	m_pAffector = affector;
	if (m_pAffector != 0)
	{
		m_pAffector->Init();
		return 1;
	}
	return 0;
}

// Creates the instance node for this definition, under the given name or else under the
// definition's own name, and fills it in from the definition.
SePtr<SeInstanceNode > SeDefinitionParticleAffectorBasicNode::Instance(const char* name, SeInstanceNode* parent,
	unsigned int flags)
{
	SePtr<SeInstanceParticleAffectorBasicNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleAffectorBasicNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceParticleAffectorBasicNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	InstanceData(instance);                                 // SeDefinitionTransformNode, direct call
	// The local is released after the result has taken its own reference
	// (presumably a conversion from the SePtr of the derived node class).
	return SePtr<SeInstanceNode >(instance.Get());
}

// SeInstanceParticleAffectorBasicNode

SE_RTTI* SeInstanceParticleAffectorBasicNode::GetSE_RTTI() const
{
	return &SeInstanceParticleAffectorBasicNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleAffectorBasicNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleAffectorBasicNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleAffectorBasicNode::GetManager() const
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceParticleAffectorBasicNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleAffectorBasicNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleAffectorBasicNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionParticleAffectorBasicNode::GetSE_RTTI() const
{
	return &SeDefinitionParticleAffectorBasicNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleAffectorBasicNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleAffectorBasicNode::m_SE_RTTI;
}

int SeDefinitionParticleAffectorBasicNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeInstanceParticleAffectorBasicNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x005198A0 folded into SeDefinitionParticleAffectorCollisionNode::OnDelete on PC (identical code)
void SeDefinitionParticleAffectorBasicNode::OnDelete()
{
	SlDefinitionParticleAffector* const affector = m_pAffector;
	if (affector != 0)
	{
		if (affector->m_pSystem != 0)
		{
			affector->m_pSystem->RemoveAffector(affector);
			affector->m_pSystem = 0;
		}
		m_pAffector->Shutdown();
		SlDefinitionParticleAffector* const object = m_pAffector;
		if (object != 0)
		{
			object->~SlDefinitionParticleAffector();
			g_SlParticleAllocator.m_pFree(object);
		}
		m_pAffector = 0;
	}
	SeDefinitionNode::OnDelete();
}
