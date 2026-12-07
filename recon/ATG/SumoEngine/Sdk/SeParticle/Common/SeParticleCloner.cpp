// Keeps one hidden instance of each particle system at the root of the scene, 20000 units up,
// behind a reference node: every clone is an instance of that reference.
//
// Guessed: the reason for the height.
#include "SeParticle/Common/SeParticleReference_Attributes.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeParticleCloner.h"
#include "SeParticleManager.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <xmmintrin.h>

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"

void SeParticleCloner::Clear()
{
	for (SeParticleClonerMap::iterator it = m_map.begin(); it != m_map.end(); ++it)
	{
		SeDefinitionParticleReferenceNode* const reference = it->second.Get();
		reference->m_referenceSystem->RemoveFromGraph(1);
		reference->m_referenceSystem = 0;
		reference->m_referenceSystemName.Clear();
		reference->m_hash = 0;
	}
	m_map.clear();
}

bool SeParticleCloner::Instance(unsigned int hash, SePtr<SeInstanceTransformNode>& clone, SeInstanceNode* parent)
{
	SeParticleClonerMap::iterator found = m_map.find(hash);
	SeDefinitionParticleReferenceNode* reference;
	if (found == m_map.end())
	{
		SePtr<SeDefinitionParticleSystemNode> system(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(hash));
		if (system.Get() == 0)
		{
			return false;
		}
		system->m_flags &= ~1u;
		if ((system->m_nodeFlags & SeNodeBaseFlag_NeedsToBeResolved) != 0)
		{
			return false;
		}
		SePtr<SeGraphNode> instance(system->Instance(0, 0, 1));
		SePtr<SeGraphNode> root(parent);
		while (root->GetParent().Get() != 0)
		{
			root = SePtr<SeGraphNode>(root->GetParent().Get());
		}
		static const __m128 hidden = { 0.0f, 20000.0f, 0.0f, 1.0f };
		const __m128 row0 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[0]).m;
		const __m128 row1 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[1]).m;
		const __m128 row2 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[2]).m;
		SeInstanceParticleSystemNode* const node = static_cast<SeInstanceParticleSystemNode*>(instance.Get());
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::SlVec(row0).Store(node->m_local.row[0]);
		SlSimdMath::SlVec(row1).Store(node->m_local.row[1]);
		SlSimdMath::SlVec(row2).Store(node->m_local.row[2]);
		SlSimdMath::SlVec(hidden).Store(node->m_local.row[3]);
		SlSimdMath::SlVec(row0).Store(node->m_initialMatrix.row[0]);
		SlSimdMath::SlVec(row1).Store(node->m_initialMatrix.row[1]);
		SlSimdMath::SlVec(row2).Store(node->m_initialMatrix.row[2]);
		SlSimdMath::SlVec(hidden).Store(node->m_initialMatrix.row[3]);
		node->SignalDirty();
		SlSimdMath::SlVec(row0).Store(node->m_world.row[0]);
		SlSimdMath::SlVec(row1).Store(node->m_world.row[1]);
		SlSimdMath::SlVec(row2).Store(node->m_world.row[2]);
		SlSimdMath::SlVec(hidden).Store(node->m_world.row[3]);
		root->AddChildTail(SePtr<SeGraphNode>(instance));
		node->OnUpdatedWorldMatrix();
		const int count = node->m_pSystem != 0 ? node->m_pSystem->m_emitters.m_uCount : 0;
		for (int i = 0; i != count; ++i)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(node->m_pSystem->m_emitters.m_ppData[i]);
			if (emitter != 0)
			{
				emitter->m_bOn = 1;
				emitter->m_fSpawnRateModifier = 1.0f;
			}
		}
		SePtr<SeDefinitionParticleReferenceNode> created(SeCreateNode<SeDefinitionParticleReferenceNode>(0, 0));
		reference = created.Get();
		reference->SetReferenceSystem(instance);
		m_map[hash] = created;
	}
	else
	{
		reference = found->second.Get();
	}
	clone = SePtr<SeInstanceTransformNode>(reference->Instance(0, 0, 1));
	SeInstanceTransformNode* const node = clone.Get();
	node->SignalDirty();
	const SlSimdMath::SlMatrix4* const world = parent->GetWorldMatrix();
	node->m_world.row[0] = world->row[0];
	node->m_world.row[1] = world->row[1];
	node->m_world.row[2] = world->row[2];
	node->m_world.row[3] = world->row[3];
	node->OnUpdatedWorldMatrix();
	parent->AddChildTail(SePtr<SeGraphNode>(clone));
	return true;
}

SeParticleCloner::~SeParticleCloner()
{
	Clear();
}
