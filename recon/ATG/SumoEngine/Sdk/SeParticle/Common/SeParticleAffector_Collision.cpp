#include "SeCore/Common/SeRTTI.h"
#include "SeParticleAffector_Collision.h"
#include "SeParticleAffector_Collision_Attributes.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeParticleAffector.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SeParticleAffector_Turbulance.h"
#include "SlParticle/Common/SlParticleAllocator.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeParticleManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include <new>

SeManagerBase* SeDefinitionParticleAffectorCollisionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionParticleAffectorCollisionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleAffectorCollisionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleAffectorCollisionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceParticleAffectorCollisionNode::GetSE_RTTI() const
{
	return &SeInstanceParticleAffectorCollisionNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleAffectorCollisionNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleAffectorCollisionNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleAffectorCollisionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceParticleAffectorCollisionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleAffectorCollisionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleAffectorCollisionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the edited plane rectangle, collision shape and response go to the
// run-time affector.
void SeDefinitionParticleAffectorCollisionNode::ReflectAttributeChanges()
{
	SeDefinitionParticleAffectorNode::ReflectAttributeChanges();
	SlDefinitionParticleAffector_Collision* const affector = static_cast<SlDefinitionParticleAffector_Collision*>(m_pAffector.Get());
	if (affector != 0)
	{
		affector->m_minX = m_planeRect.X();
		affector->m_minY = m_planeRect.Y();
		affector->m_maxX = m_planeRect.Z();
		affector->m_maxY = m_planeRect.W();
		affector->m_shape = m_shape;
		affector->m_response = m_response;
	}
}

// OnDelete (the turbulence instance): its run-time affector is shut down, destroyed and freed with
// the particle allocator.
void SeInstanceParticleAffectorTurbulanceNode::OnDelete()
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

// the run-time collision affector (16-aligned from the particle allocator), initialised
int SeDefinitionParticleAffectorCollisionNode::OnCreate()
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlDefinitionParticleAffector_Collision), 16);
	m_pAffector = new (memory) SlDefinitionParticleAffector_Collision();
	if (m_pAffector != 0)
	{
		m_pAffector->Init();
		return 1;
	}
	return 0;
}

// OnDelete (an affector definition: turbulence, basic and collision share it): its run-time
// affector leaves its particle system, is shut down, destroyed and freed with the particle
// allocator
void SeDefinitionParticleAffectorTurbulanceNode::OnDelete()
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

// the instance node is made under the given name, or else under the definition's own
// name ("NoName" without one) and its timestamp, then filled in from the definition.
SePtr<SeInstanceNode> SeDefinitionParticleAffectorCollisionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceParticleAffectorCollisionNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleAffectorCollisionNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceParticleAffectorCollisionNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	InstanceData(instance);
	return SePtr<SeInstanceNode>(instance.Get());
}

SE_RTTI* SeDefinitionParticleAffectorCollisionNode::GetSE_RTTI() const
{
	return &SeDefinitionParticleAffectorCollisionNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleAffectorCollisionNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleAffectorCollisionNode::m_SE_RTTI;
}

int SeDefinitionParticleAffectorCollisionNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeInstanceParticleAffectorCollisionNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x005195A0
void SeInstanceParticleAffectorCollisionNode::OnDelete()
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

// 0x005198A0
void SeDefinitionParticleAffectorCollisionNode::OnDelete()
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
