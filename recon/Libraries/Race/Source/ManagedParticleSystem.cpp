#include "ManagedParticleSystem.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"

#include "Libraries/Race/Source/Racer.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

ManagedParticleSystem::ManagedParticleSystem()
{
	m_duration = 0.0f;
	m_fadeTime = 0.0f;
	m_timeLeft = 0.0f;
	m_pRacer = 0;
	m_pEntity = 0;
}

void ManagedParticleSystem::Shutdown()
{
	SeInstanceParticleSystemNode* const system = m_pSystem.Get();
	if (system != 0)
	{
		system->RemoveFromGraph(1);
		m_pSystem = static_cast<SeInstanceParticleSystemNode*>(0);
	}
}

// Helpers on a particle system node: SetActive sets every emitter in the list to full rate (1) and its active bit (bit 0);
// Trigger triggers the node and every node under it (children, siblings, at most 128 pending). A managed system triggers when
// its timer has run out: moved under the racer's entity first when asked and the entity changed, reset, activated, triggered and
// timed. Its update switches it off once its time has started and, inside the fade time before the end, turns its emitters'
// rate to 0.
void ParticleSystemHelpers::SetActive(SePtr<SeInstanceParticleSystemNode > system, unsigned int active)
{
	if (system.Get() != 0)
	{
		const SlInstanceParticleSystem* const particles = system->m_pSystem;
		const int count = particles == 0 ? 0 : particles->m_emitters.m_uCount;
		for (int i = 0; i != count; ++i)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_pSystem->m_emitters.m_ppData[i]);
			if (emitter != 0)
			{
				emitter->m_fSpawnRateModifier = 1.0f;
				emitter->m_bOn = active;
			}
		}
	}
}

void ParticleSystemHelpers::Trigger(SePtr<SeInstanceParticleSystemNode > system)
{
	if (system.Get() == 0)
	{
		return;
	}
	system->OnTrigger();
	if (system->m_pFirstChild == 0)
	{
		return;
	}
	// the nodes still to visit: a fixed stack, a push onto a full one is dropped
	struct NodeStack
	{
		SeGraphNode* m_nodes[128];
		int m_count;
	};
	NodeStack pending;
	pending.m_nodes[0] = system->m_pFirstChild;
	pending.m_count = 1;
	do
	{
		--pending.m_count;
		SeGraphNode* const node = pending.m_nodes[pending.m_count];
		node->OnTrigger();
		if (node->m_pFirstChild != 0 && pending.m_count < 0x80)
		{
			pending.m_nodes[pending.m_count] = node->m_pFirstChild;
			++pending.m_count;
		}
		if (node->m_pNextSibling != 0 && pending.m_count < 0x80)
		{
			pending.m_nodes[pending.m_count] = node->m_pNextSibling;
			++pending.m_count;
		}
	} while (pending.m_count != 0);
}

void ManagedParticleSystem::Trigger(unsigned int attach)
{
	if (m_pSystem.Get() != 0 && m_timeLeft <= 0.0f)
	{
		SeInstanceTransformNode* const entity = m_pRacer->GetEntity(::eVehicleType_Current);
		if (entity != m_pEntity && attach != 0)
		{
			m_pSystem.Get()->RemoveFromGraph(1);
			const SePtr<SeGraphNode > child(m_pSystem);
			entity->AddChildTail(child);
			m_pEntity = entity;
		}
		m_pSystem->OnReset();
		ParticleSystemHelpers::SetActive(m_pSystem, 1);
		m_timeLeft = -1.0f;
		m_pSystem->OnTrigger();
		m_timeLeft = m_duration;
	}
}

// The system made for the racer (under `parent`, the racer's entity when none): an instance of
// the particle definition of that name hash, every emitter directly under it placed at
// `position`, with its duration and fade time; it starts switched off with no time running.
void ManagedParticleSystem::Initialise(Racer* racer, unsigned int hash, float duration, float fadeTime,
	const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4&,
	SeInstanceTransformNode* parent)
{
	if (racer == 0)
	{
		return;
	}
	if (parent == 0)
	{
		parent = racer->GetEntity(::eVehicleType_Current);
	}
	SeParticleManager* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
	const SePtr<SeDefinitionParticleSystemNode > definition(manager->FindDefinition(hash));
	if (definition.Get() != 0)
	{
		SeDefinitionParticleSystemNode* const node = definition.Get();
		const SePtr<SeInstanceParticleSystemNode > system(node->Instance(0, parent, 1));
		SePtr<SeGraphNode > child(system->m_pFirstChild);
		while (child.Get() != 0)
		{
			if (child.Get()->DerivesFrom(SeInstanceParticleEmitterNode::m_SE_RTTI) != 0)
			{
				SeInstanceParticleEmitterNode* const emitter = static_cast<SeInstanceParticleEmitterNode*>(child.Get());
				emitter->SignalDirty();
				emitter->m_bLocalChanged = 1;
				emitter->m_local.row[3] = position;
			}
			child = SePtr<SeGraphNode >(child->m_pNextSibling);
		}
		m_pSystem = system;
		m_duration = duration;
		m_fadeTime = fadeTime;
		m_pRacer = racer;
		m_pEntity = parent;
	}
	ParticleSystemHelpers::SetActive(m_pSystem, 0);
	m_timeLeft = -1.0f;
}

void ManagedParticleSystem::Update(float dt)
{
	if (m_timeLeft >= 0.0f)
	{
		m_timeLeft -= dt;
		ParticleSystemHelpers::SetActive(m_pSystem, 0);
		m_timeLeft = -1.0f;
	}
	if (m_fadeTime >= 0.0f && m_timeLeft >= 0.0f && m_timeLeft < m_duration - m_fadeTime)
	{
		const SeInstanceParticleSystemNode* const node = m_pSystem.Get();
		if (node != 0)
		{
			const SlInstanceParticleSystem* const particles = node->m_pSystem;
			const int count = particles == 0 ? 0 : particles->m_emitters.m_uCount;
			for (int i = 0; i != count; ++i)
			{
				SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(m_pSystem->m_pSystem->m_emitters.m_ppData[i]);
				if (emitter != 0)
				{
					emitter->m_fSpawnRateModifier = 0.0f;
				}
			}
		}
	}
}
