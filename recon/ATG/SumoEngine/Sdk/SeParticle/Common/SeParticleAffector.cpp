#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleAffector.h"

#include "SeParticleAffectorNode.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlRender/Common/SlInterlocked.h"
#include <math.h>
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeParticleManager.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"

#include "SlParticle/Common/SlParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlParticle/Common/SlParticle.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive.
// The affector nodes and their library objects. A definition node keeps its library affector (the system
// it belongs to, and that system's affector list with its count and capacity) and the particle system
// definition above it (found by RTTI; its library system). Its tuning block (eight words) and one more
// word are mirrored into the library affector. An instance node keeps its library affector instance (its
// owner, enabled flag, a field set from another, and matrix) and the particle system node above it (found
// by RTTI; its library instance, list, count and capacity). Both list pushes grow the array when full.
// The affector instance's matrix is the node's world matrix when the system simulates in world space (flag
// 1 of its flags), the node's local matrix when the system is the direct parent, and otherwise the world
// matrix taken into the system's space (the inverse of the system's world matrix, built from its
// normalised and re-squared axes with the adjugate over the determinant).
// While the particle manager defers deletions an instance removed from the graph is stopped and handed to
// the manager to delete later. OnPostLoadResolve answers the base's result, and'ed with whether the system
// was found.

SlInterlockedS32 SlParticle::ms_ParticleThreadsActive;                      // 0x00BC6618

namespace
{
	const unsigned int kSystemFlag_WorldSpace = 0x1;        // SeDefinitionParticleSystemNode::m_flags

	const unsigned int kUnset = 0xADADADAD;
}

// The destructors are inline (SeParticleAffectorNode.inl).

SeManagerBase* SeDefinitionParticleAffectorNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionParticleAffectorNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleAffectorNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleAffectorNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeInstanceParticleAffectorNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceParticleAffectorNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleAffectorNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleAffectorNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeInstanceParticleAffectorNode::RemoveFromGraph(unsigned int deleting)
{
	if (deleting != 0 && InterlockedExchangeAdd(&SlParticle::ms_ParticleThreadsActive.m_value, 0) != 0)
	{
		OnStopTrigger();
		{
			SePtr<SeNodeBase > self(this);
			SeParticleManager::ms_pSE_RTTI_SINGLETON->AddDeletingNode(self);
		}
		m_refCount.Get();
		return;
	}
	SeGraphNode::RemoveFromGraph(deleting);
}

// Adding the affector definition to a graph applies its attributes (virtual ReflectAttributeChanges).
void SeDefinitionParticleAffectorNode::OnAddedToGraph()
{
	ReflectAttributeChanges();
}

int SeDefinitionParticleAffectorNode::OnPostLoadResolve()
{
	const int resolved = SeGraphNode::OnPostLoadResolve();
	ReflectAttributeChanges();
	return resolved;
}

void SeDefinitionParticleAffectorNode::ReflectAttributeChanges()
{
	SlDefinitionParticleAffector* const affector = m_pAffector;
	if (affector == 0)
	{
		return;
	}
	affector->m_tuning = m_tuning;
	affector->m_styleBit = m_styleBit;
}

void SeInstanceParticleAffectorNode::OnRemovedFromGraph()
{
	SeGraphNode::OnRemovedFromGraph();
	if (m_pAffector != 0)
	{
		m_pAffector->SlInstanceParticleAffector::Shutdown();
	}
}

void SeInstanceParticleAffectorNode::OnUpdatedWorldMatrix()
{
	SlInstanceParticleAffector* const affector = m_pAffector;
	const SeInstanceParticleSystemNode* const system = static_cast<const SeInstanceParticleSystemNode*>(m_pSystem.Get());
	if (affector == 0 || system == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4& out = affector->m_transform;
	const SeDefinitionParticleSystemNode* const systemDefinition = static_cast<const SeDefinitionParticleSystemNode*>(system->m_pDefinition.Get());
	if ((system->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && systemDefinition != 0 &&
		(systemDefinition->m_flags & kSystemFlag_WorldSpace) != 0)
	{
		SlSimdMath::CopyMatrix(affector->m_transform, m_world);
		return;
	}
	if (GetParent().Get() == system)
	{
		SlSimdMath::CopyMatrix(affector->m_transform, m_local);
		return;
	}

	// the system's frame: x normalised, z = x cross y (y normalised), y = z cross x
	using namespace SlSimdMath;
	const SlMatrix4& frame = system->m_world;
	const SlVec x = Normalise3(SlVec(frame.row[0]));
	const SlVec y = Normalise3(SlVec(frame.row[1]));
	const SlVec position(frame.row[3]);
	const SlVec z = Cross3(x, y);
	const SlVec u = Cross3(z, x);
	// the adjugate rows over the determinant, and the translation taken back
	const SlVec c0 = Cross3(u, z);
	const SlVec c1 = Cross3(z, x);
	const SlVec c2 = Cross3(x, u);
	const SlVec inv = Recip(SplatX(Dot3(c0, x)));
	__m128 t0 = c0.m, t1 = c1.m, t2 = c2.m, t3 = position.m;
	_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
	__declspec(align(64)) SlMatrix4R inverse;
	(inv * SlVec(t0)).Store(inverse.row[0]);
	inverse.row[0].w = 0.0f;
	(SlVec(t1) * inv).Store(inverse.row[1]);
	inverse.row[1].w = 0.0f;
	(SlVec(t2) * inv).Store(inverse.row[2]);
	inverse.row[2].w = 0.0f;
	Xor((SplatY(position) * SlVec(t1) + SplatX(position) * SlVec(t0) + SplatZ(position) * SlVec(t2)) * inv, SignMask()).Store(inverse.row[3]);
	inverse.row[3].w = 1.0f;
	const SlSimdMath::SlMatrix4& world4 = m_world;
	SlMatN(Transform(SlVec(world4.row[0]), inverse.AsMatrix4()), Transform(SlVec(world4.row[1]), inverse.AsMatrix4()),
		Transform(SlVec(world4.row[2]), inverse.AsMatrix4()), Transform(SlVec(world4.row[3]), inverse.AsMatrix4()))
		.Store(out);
}

// The base affector definition makes no instance: it returns an empty pointer.
SePtr<SeInstanceNode > SeDefinitionParticleAffectorNode::Instance(const char*, SeInstanceNode*, unsigned int)
{
	SePtr<SeInstanceNode > none;
	return none;
}

void SeDefinitionParticleAffectorNode::OnRemovedFromGraph()
{
	if (GetParent().Get() != 0)
	{
		return;
	}
	SlDefinitionParticleAffector* const affector = m_pAffector;
	if (affector == 0 || affector->m_pSystem == 0)
	{
		return;
	}
	affector->m_pSystem->RemoveAffector(affector);
	affector->m_pSystem = 0;
}

void SeDefinitionParticleAffectorNode::SetParent(const SePtr<SeGraphNode >& parent)
{
	ResetUnResolvedParent();
	m_pParent = parent;
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		m_pInitialParent = m_pParent;
	}
	SeGraphNode* const system = FindAncestorThatDerivesFrom(SeDefinitionParticleSystemNode::m_SE_RTTI);
	m_pSystem = system;
	if (m_pSystem != 0 && m_pAffector != 0 &&
		static_cast<SeDefinitionParticleSystemNode*>(m_pSystem.Get())->m_pSystem != 0)
	{
		m_pAffector->AddToSystem(static_cast<SeDefinitionParticleSystemNode*>(m_pSystem.Get())->m_pSystem);
	}
}

int SeInstanceParticleAffectorNode::FindAndAddToSystem()
{
	SeGraphNode* const system = FindAncestorThatDerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI);
	m_pSystem = system;
	const SeDefinitionParticleAffectorNode* const definition =
		(m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 ? static_cast<const SeDefinitionParticleAffectorNode*>(m_pDefinition.Get()) : 0;
	if (m_pSystem == 0)
	{
		return 0;
	}
	SlInstanceParticleSystem* const systemInstance = static_cast<SeInstanceParticleSystemNode*>(m_pSystem.Get())->m_pSystem;
	if (systemInstance == 0)
	{
		return 0;
	}
	if (m_pAffector == 0)
	{
		if (definition == 0 || definition->m_pAffector == 0)
		{
			return 0;
		}
		SlInstanceParticleAffector* const created = definition->m_pAffector->Instance(systemInstance);
		m_pAffector = created;
	}
	else
	{
		if (m_pAffector->m_pSystem != 0)
		{
			return 0;
		}
		m_pAffector->AddToSystem(systemInstance);
	}
	return m_pSystem != 0 && m_pAffector != 0;
}

void SeInstanceParticleAffectorNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	FindAndAddToSystem();
}

void SeInstanceParticleAffectorNode::SetParent(const SePtr<SeGraphNode >& parent)
{
	if (parent.Get() == GetParent().Get())
	{
		return;
	}
	ResetUnResolvedParent();
	m_pParent = parent;
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		m_pInitialParent = m_pParent;
	}
	if (m_pAffector != 0)
	{
		m_pAffector->SlInstanceParticleAffector::Shutdown();
	}
	if (*reinterpret_cast<SeGraphNode* const*>(&parent) != 0)
	{
		FindAndAddToSystem();
	}
}

int SeInstanceParticleAffectorNode::OnPostLoadResolve()
{
	int resolved = SeInstanceTransformNode::OnPostLoadResolve();
	if (m_pSystem == 0 || m_pAffector == 0)
	{
		resolved &= FindAndAddToSystem();
	}
	SlInstanceParticleAffector* const affector = m_pAffector;
	if (affector != 0)
	{
		const unsigned int flags = m_nodeFlags;
		affector->m_enabled = flags >> 2 & flags & SeNodeBaseFlag_Enabled;
		affector->m_scale = m_scale;
	}
	return resolved;
}

SeDefinitionParticleAffectorNode::SeDefinitionParticleAffectorNode()
{
	m_tuning.m_falloff = SlParticleAffectorFalloff_None;
	m_styleBit = 0;
	SetSystem(0);
	m_unknown104[0] = kUnset;
	m_unknown104[1] = kUnset;
	m_unknown104[2] = kUnset;
}

// an affector instance: full scale, no library affector or system yet; the last two words unset
SeInstanceParticleAffectorNode::SeInstanceParticleAffectorNode()
{
	m_scale = 1.0f;
	m_unknown16C = 0;
	SetSystem(0);
	m_unknown178[0] = kUnset;
	m_unknown178[1] = kUnset;
}

SE_RTTI* SeDefinitionParticleAffectorNode::GetSE_RTTI() const
{
	return &SeDefinitionParticleAffectorNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleAffectorNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleAffectorNode::m_SE_RTTI;
}
