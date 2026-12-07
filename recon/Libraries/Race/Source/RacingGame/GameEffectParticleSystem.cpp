#include "SeCore/Common/SePtrBase.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeParticle/Common/SeParticleEmitter.h"

#include "SlParticle/Common/SlParticleEmitter.h"

#include "SlParticle/Common/SlParticleSystem.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleEmitterParams.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeParticle/Common/SeParticleSystem.h"
#include "SlParticle/Common/SlParticle.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kAllEmitters = 0xFFFFFFFF;

	const int kModifier_Run = 1;
	const int kParent_Car = 2;

	// Guessed: the names.
	enum
	{
		kModifierType_Velocity = 0,
		kModifierType_Scale = 2
	};
}

// Whether any emitter of the node's particle system still has live
// particles in the buffer the renderer is not using (the double-buffer index, read atomically; each emitter
// keeps two 0x60-byte halves, with the count). A node without a particle system has none.

// The speed-driven modifiers: the racer's speed is placed in the type's speed range (the first
// pair) as a fraction from 0 to 1, which picks the value in the type's value range (the second
// pair); every emitter gets it.

SePtr<SeInstanceParticleSystemNode >* GameEffectParticleSystem::GetSystem()
{
	return &m_pParticleInstance;
}

void GameEffectParticleSystem::SetStopSpawnTime(float time)
{
	m_stop = time;
}

// Starting and stopping switch the node's particle system with the effect; the modifier ranges
// are kept per modifier type in two pairs of floats: the speed range and the value range.
void GameEffectParticleSystem::SetModifierMinMax(int type, float minA, float maxA, float minB, float maxB)
{
	m_speedRange[type][0] = minA;
	m_speedRange[type][1] = maxA;
	m_valueRange[type][0] = minB;
	m_valueRange[type][1] = maxB;
}

int GameEffectParticleSystem::GetEmitterCount(SeInstanceParticleSystemNode* node)
{
	if (node != 0 && node->m_pSystem != 0)
	{
		return static_cast<int>(node->m_pSystem->m_emitters.m_uCount);
	}
	return 0;
}

SlInstanceParticleEmitter* GameEffectParticleSystem::GetEmitter(SeInstanceParticleSystemNode* node, unsigned int index)
{
	if (node != 0 && node->m_pSystem != 0)
	{
		return static_cast<SlInstanceParticleEmitter*>(node->m_pSystem->m_emitters.m_ppData[index]);
	}
	return 0;
}

int GameEffectParticleSystem::IsValid()
{
	return m_pParticleInstance.Get() != 0 && m_pParticleInstance->m_pSystem != 0;
}

GameEffectParticleSystem::GameEffectParticleSystem()
{
	m_timeLeft = -1.0f;
	m_stop = -1.0f;
	m_spawnTimeEnd = -1.0f;
	m_kind = kKind_ParticleSystem;
	m_isActive = false;
	m_pCarEntity = 0;
	m_pRacer = 0;
	m_pRelativeTo = 0;
	m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
	m_velocityMode = 0;
	m_lifeMode = 0;
	m_scaleMode = 0;
	m_spawnMode = 0;
	m_parentMode = 0;
}

// instances the named particle system definition; with an emitter name, the system without its
// own emitters and that emitter definition instanced count times into it. The instance goes
// under the parent unless it already has one.
void GameEffectParticleSystem::OnInstance(SeInstanceNode* parent, const char* systemName, const char* emitterName,
	unsigned int count)
{
	SePtr<SeDefinitionNode> system;
	SePtr<SeDefinitionNode> emitter;
	system = SePtr<SeDefinitionNode>(SeApp::ms_pSingleton->FindNodeByName(systemName, 1, 1));
	if (emitterName != 0)
	{
		emitter = SePtr<SeDefinitionNode>(SeApp::ms_pSingleton->FindNodeByName(emitterName, 1, 1));
	}
	if (system.Get() == 0)
	{
		return;
	}
	if (emitter.Get() == 0)
	{
		if (emitterName != 0)
		{
			return;
		}
		m_pParticleInstance = SePtr<SeInstanceParticleSystemNode>(system->Instance(0, 0, 1));
	}
	else
	{
		m_pParticleInstance = SePtr<SeInstanceParticleSystemNode>(system->Instance(0, 0, 0));
		for (unsigned int i = 0; i < count; ++i)
		{
			emitter->Instance(0, m_pParticleInstance.Get(), 1);
		}
	}
	if (parent != 0)
	{
		SeInstanceParticleSystemNode* const node = m_pParticleInstance.Get();
		if (node->GetParent().Get() == 0)
		{
			parent->AddChildHead(SePtr<SeGraphNode>(node));
		}
	}
}

void GameEffectParticleSystem::SetColourModifier(SeInstanceParticleSystemNode* node, float r, float g, float b, float a,
	int emitter)
{
	if (node == 0)
	{
		return;
	}

	const unsigned int count = static_cast<unsigned int>(GetEmitterCount(node));
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, i);
		if (node->m_pSystem != 0 && target != 0 && (emitter == kAllEmitters || emitter == i))
		{
			target->m_colourMul.X() = r;
			target->m_colourMul.Y() = g;
			target->m_colourMul.Z() = b;
			target->m_colourMul.W() = a;
		}
	}
}

void GameEffectParticleSystem::SetScaleModifier(SeInstanceParticleSystemNode* node, float scale, int emitter)
{
	if (node == 0)
	{
		return;
	}

	const unsigned int count = static_cast<unsigned int>(GetEmitterCount(node));
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, i);
		if (node->m_pSystem != 0 && target != 0 && (emitter == kAllEmitters || emitter == i))
		{
			SlSimdMath::SlVec::Splat(scale).Store(target->m_scaleMul);
		}
	}
}

void GameEffectParticleSystem::SetLifeModifier(SeInstanceParticleSystemNode* node, float life, int emitter)
{
	if (node == 0)
	{
		return;
	}

	const unsigned int count = static_cast<unsigned int>(GetEmitterCount(node));
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, i);
		if (node->m_pSystem != 0 && target != 0 && (emitter == kAllEmitters || emitter == i))
		{
			target->m_fLifeMul = life;
		}
	}
}

void GameEffectParticleSystem::SetVelModifier(SeInstanceParticleSystemNode* node, float velocity, int emitter)
{
	if (node == 0)
	{
		return;
	}

	const unsigned int count = static_cast<unsigned int>(GetEmitterCount(node));
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, i);
		if (node->m_pSystem != 0 && target != 0 && (emitter == kAllEmitters || emitter == i))
		{
			SlSimdMath::SlVec::Splat(velocity).Store(target->m_velocityMul);
		}
	}
}

void GameEffectParticleSystem::SetSpawnModifier(SeInstanceParticleSystemNode* node, float spawn, int emitter)
{
	if (node == 0)
	{
		return;
	}

	const unsigned int count = static_cast<unsigned int>(GetEmitterCount(node));
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, i);
		if (node->m_pSystem != 0 && target != 0 && (emitter == kAllEmitters || emitter == i))
		{
			target->m_fSpawnRateModifier = spawn;
		}
	}
}

// A node goes to the position of the node it is relative to (x, y, z of the local translation; its
// own w stays) and updates; that node is kept. Nothing happens unless all three exist.

void GameEffectParticleSystem::AttachNode(SeInstanceTransformNode* node, SeInstanceTransformNode* parent, SeInstanceTransformNode* relativeTo)
{
	if (node != 0 && parent != 0 && relativeTo != 0)
	{
		const __m128 position = SlSimdMath::SlVec(relativeTo->m_local.row[3]).m;
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		const __m128 high = _mm_unpackhi_ps(position, SlSimdMath::SlVec(node->m_local.row[3]).m);
		SlSimdMath::SlVec(_mm_shuffle_ps(position, high, 0xC4)).Store(node->m_local.row[3]);
		node->OnUpdateWorldTransform();
		m_pRelativeTo = relativeTo;
	}
}

void GameEffectParticleSystem::ModifyVelocitySpeed()
{
	if (m_pRacer == 0 || m_pParticleInstance == 0)
	{
		return;
	}
	const SlSimdMath::SlVec velocity = SlSimdMath::SlVec(m_pRacer->GetLinVelocity());
	const float speed = SlSimdMath::Sqrt(SlSimdMath::Dot3(velocity, velocity)).X();
	const float minSpeed = m_speedRange[kModifierType_Velocity][0];
	const float maxSpeed = m_speedRange[kModifierType_Velocity][1];
	const float minValue = m_valueRange[kModifierType_Velocity][0];
	const float maxValue = m_valueRange[kModifierType_Velocity][1];
	float fraction = (speed - minSpeed) / (maxSpeed - minSpeed);
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	SetVelModifier(m_pParticleInstance, minValue + (maxValue - minValue) * fraction, -1);
}

void GameEffectParticleSystem::ModifySpawnSpeed()
{
	if (m_pRacer == 0 || m_pParticleInstance == 0)
	{
		return;
	}
	const SlSimdMath::SlVec velocity = SlSimdMath::SlVec(m_pRacer->GetLinVelocity());
	const float speed = SlSimdMath::Sqrt(SlSimdMath::Dot3(velocity, velocity)).X();
	const float minSpeed = m_speedRange[3][0];
	const float maxSpeed = m_speedRange[3][1];
	const float minValue = m_valueRange[3][0];
	const float maxValue = m_valueRange[3][1];
	float fraction = (speed - minSpeed) / (maxSpeed - minSpeed);
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	SetSpawnModifier(m_pParticleInstance, minValue + (maxValue - minValue) * fraction, -1);
}

// The node is switched off and taken out of the graph (RemoveFromGraph(1)), then
// released; GameEffect's destructor follows.
GameEffectParticleSystem::~GameEffectParticleSystem()
{
	if (m_pParticleInstance.Get() != 0)
	{
		SetSystemActive(m_pParticleInstance.Get(), false);
		m_pParticleInstance.Get()->RemoveFromGraph(1);
	}
	m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
}

// life (type 1) and spawn rate (type 3) work the same way; their setters are SetLifeModifier
// and SetSpawnModifier.
void GameEffectParticleSystem::ModifyLifeSpeed()
{
	if (m_pRacer == 0 || m_pParticleInstance == 0)
	{
		return;
	}
	const SlSimdMath::SlVec velocity = SlSimdMath::SlVec(m_pRacer->GetLinVelocity());
	const float speed = SlSimdMath::Sqrt(SlSimdMath::Dot3(velocity, velocity)).X();
	const float minSpeed = m_speedRange[1][0];
	const float maxSpeed = m_speedRange[1][1];
	const float minValue = m_valueRange[1][0];
	const float maxValue = m_valueRange[1][1];
	float fraction = (speed - minSpeed) / (maxSpeed - minSpeed);
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	SetLifeModifier(m_pParticleInstance, minValue + (maxValue - minValue) * fraction, -1);
}

void GameEffectParticleSystem::ModifyScaleSpeed()
{
	if (m_pRacer == 0 || m_pParticleInstance == 0)
	{
		return;
	}
	const SlSimdMath::SlVec velocity = SlSimdMath::SlVec(m_pRacer->GetLinVelocity());
	const float speed = SlSimdMath::Sqrt(SlSimdMath::Dot3(velocity, velocity)).X();
	const float minSpeed = m_speedRange[kModifierType_Scale][0];
	const float maxSpeed = m_speedRange[kModifierType_Scale][1];
	const float minValue = m_valueRange[kModifierType_Scale][0];
	const float maxValue = m_valueRange[kModifierType_Scale][1];
	float fraction = (speed - minSpeed) / (maxSpeed - minSpeed);
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	SetScaleModifier(m_pParticleInstance, minValue + (maxValue - minValue) * fraction, -1);
}

void GameEffectParticleSystem::ModifySpawnTime()
{
	if (!(m_stop >= 0.0f) || !(m_timeLeft < m_spawnTimeEnd - m_stop) || m_pParticleInstance.Get() == 0)
	{
		return;
	}
	SlInstanceParticleSystem* const system = m_pParticleInstance->m_pSystem;
	const unsigned int count = system == 0 ? 0 : system->m_emitters.m_uCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (system != 0)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[i]);
			if (emitter != 0)
			{
				emitter->m_fSpawnRateModifier = 0.0f;
			}
		}
	}
}

void GameEffectParticleSystem::EmitterEnable(SeInstanceParticleSystemNode* node, unsigned int emitter)
{
	if (node != 0 && node->m_pSystem != 0 && emitter < static_cast<unsigned int>(GetEmitterCount(node)))
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, emitter);
		if (target != 0)
		{
			target->m_bOn = 1;
		}
	}
}

void GameEffectParticleSystem::EmitterDisable(SeInstanceParticleSystemNode* node, unsigned int emitter)
{
	if (node != 0 && node->m_pSystem != 0 && emitter < static_cast<unsigned int>(GetEmitterCount(node)))
	{
		SlInstanceParticleEmitter* const target = GetEmitter(node, emitter);
		if (target != 0)
		{
			target->m_bOn = 0;
		}
	}
}

void GameEffectParticleSystem::SetSystemActive(SeInstanceParticleSystemNode* node, bool active)
{
	if (node == 0)
	{
		return;
	}

	for (unsigned int i = 0; i < static_cast<unsigned int>(GetEmitterCount(node)); ++i)
	{
		// EmitterEnable/EmitterDisable inline (they are members; this function is static)
		SlInstanceParticleEmitter* const target = node->m_pSystem != 0 && i < static_cast<unsigned int>(GetEmitterCount(node)) ? GetEmitter(node, i) : 0;
		if (target != 0)
		{
			if (active)
			{
				target->m_bOn = 1;
			}
			else
			{
				target->m_bOn = 0;
			}
		}
	}
}

// the longest start + length over the emitters
float GameEffectParticleSystem::GetSystemDuration()
{
	float duration = 0.0f;
	if (m_pParticleInstance.Get() == 0)
	{
		return duration;
	}
	const SeInstanceParticleSystemNode* const node = m_pParticleInstance.Get();
	for (unsigned int i = 0; node->m_pSystem != 0 && i < node->m_pSystem->m_emitters.m_uCount; ++i)
	{
		const SlInstanceParticleEmitter* const emitter = static_cast<const SlInstanceParticleEmitter*>(node->m_pSystem->m_emitters.m_ppData[i]);
		if (emitter == 0)
		{
			continue;
		}
		const SlParticleEmitterTimingParams timing = emitter->m_pDefinition->m_timingParams;
		const float end = timing.m_fSpawnDuration + timing.m_fSpawnDelay;
		if (end > duration)
		{
			duration = end;
		}
	}
	return duration;
}

void GameEffectParticleSystem::SetDuration(float duration)
{
	if (duration < 0.0f)
	{
		duration = GetSystemDuration();
	}
	m_duration = duration;
}

// the particle instance moved under the parent (only taken out of the graph without one)
void GameEffectParticleSystem::Reparent(SeInstanceNode* parent)
{
	if (m_pParticleInstance.Get() != 0)
	{
		m_pParticleInstance->RemoveFromGraph(0);
		if (parent != 0)
		{
			parent->AddChildTail(SePtr<SeGraphNode>(m_pParticleInstance));
		}
	}
}

void GameEffectParticleSystem::Restart()
{
	const unsigned int count = m_pParticleInstance.Get() == 0 ? 0 : static_cast<unsigned int>(GetEmitterCount(m_pParticleInstance.Get()));
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_pParticleInstance.Get() != 0 && m_pParticleInstance.Get()->m_pSystem != 0)
		{
			SlInstanceParticleEmitter* const emitter = GetEmitter(m_pParticleInstance.Get(), i);
			if (emitter != 0)
			{
				emitter->ResetTimingVariables();
			}
		}
	}

	if (m_pParticleInstance.Get() != 0)
	{
		SlInstanceParticleSystem* const system = m_pParticleInstance.Get()->m_pSystem;
		if (system != 0)
		{
			system->ResetParticles();
		}
	}
	m_reparentTimer = 0.0f;
}

bool GameEffectParticleSystem::GetSystemHasParticles(SeInstanceParticleSystemNode* node) const
{
	int inactive = 1;
	if (node->m_pSystem != 0)
	{
		unsigned int i = 0;
		do
		{
			const SlInstanceParticleSystem* const system = node->m_pSystem;
			if (i >= system->m_containers.m_uCount)
			{
				break;
			}
			const SlParticleContainer* const container = static_cast<const SlParticleContainer*>(system->m_containers.m_ppData[i]);
			const unsigned int buffer = static_cast<unsigned int>(g_SlParticle_BufferIndex.Get());
			const SlParticleContainerBuffer& drawn = container->m_buffers[buffer ^ 1];
			inactive = drawn.m_count == 0;
			++i;
		} while (inactive);
	}
	return !inactive;
}

// The scene node of an emitter of the system: the child of the system node that is an emitter node
// (SeInstanceParticleEmitterNode's SE_RTTI, tested through DerivesFrom) whose
// engine emitter is the system's emitter at that index. The children are the list
// linked through one word of each node; the search is repeated once per emitter of the system.

SeInstanceParticleEmitterNode* GameEffectParticleSystem::GetEngineEmitter(SeInstanceParticleSystemNode* node, unsigned int index)
{
	void* emitter = 0;
	if (node != 0 && node->m_pSystem != 0)
	{
		emitter = node->m_pSystem->m_emitters.m_ppData[index];
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(GetEmitterCount(node)); ++i)
	{
		if (emitter == 0 || node == 0)
		{
			continue;
		}
		SeGraphNode* const first = node->m_pFirstChild;
		unsigned int children = 0;
		for (const SeGraphNode* child = first; child != 0; child = child->m_pNextSibling)
		{
			++children;
		}
		if (children == 0)
		{
			continue;
		}
		for (SeGraphNode* child = first; child != 0; child = child->m_pNextSibling)
		{
			if (child->DerivesFrom(SeInstanceParticleEmitterNode::m_SE_RTTI) != 0
				&& static_cast<SeInstanceParticleEmitterNode*>(child)->m_pEmitter == emitter)
			{
				return static_cast<SeInstanceParticleEmitterNode*>(child);
			}
		}
	}
	return 0;
}

void GameEffectParticleSystem::SetLocalMatrix(SeInstanceParticleSystemNode* node, unsigned int emitter, SlSimdMath::SlMatrix4& matrix)
{
	if (node == 0)
	{
		return;
	}
	const SlSimdMath::SlMatrix4& m = matrix;
	if (emitter == 0xFFFFFFFF)
	{
		for (unsigned int i = 0; i < static_cast<unsigned int>(GetEmitterCount(node)); ++i)
		{
			SeInstanceParticleEmitterNode* const each = GetEngineEmitter(node, i);
			if (each != 0)
			{
				SlSimdMath::CopyMatrix(each->m_local, m);
				each->m_bLocalChanged = 1;
				each->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(each->m_initialMatrix, each->m_local);
				}
			}
		}
		return;
	}
	const SlInstanceParticleSystem* const system = node->m_pSystem;
	if (system == 0 || !(emitter < system->m_emitters.m_uCount))
	{
		return;
	}
	SeInstanceParticleEmitterNode* const one = GetEngineEmitter(node, emitter);
	if (one != 0)
	{
		SlSimdMath::CopyMatrix(one->m_local, m);
		one->m_bLocalChanged = 1;
		one->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(one->m_initialMatrix, one->m_local);
		}
	}
}

void GameEffectParticleSystem::Start(float delay)
{
	GameEffect::Start(delay);
	if (m_pParticleInstance != 0)
	{
		SetSystemActive(m_pParticleInstance, true);
	}
}

void GameEffectParticleSystem::Stop()
{
	GameEffect::Stop();
	if (m_pParticleInstance != 0)
	{
		SetSystemActive(m_pParticleInstance, false);
	}
}

void GameEffectParticleSystem::SetParticleSystemWorldTransform(const SlSimdMath::SlVector4& position, unsigned int update)
{
	if (m_pParticleInstance.Get() == 0)
	{
		return;
	}
	SeInstanceParticleSystemNode* const node = m_pParticleInstance.Get();
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlSimdMath::SetW(SlSimdMath::SlVec(position), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(node->m_local.row[3]);
	if (update != 0)
	{
		m_pParticleInstance->OnUpdateWorldTransform();
		m_pParticleInstance->TraverseUpdateWorldTransforms(false);
	}
}

void GameEffectParticleSystem::SetParticleSystemWorldTransform(const SlSimdMath::SlMatrix4& matrix, unsigned int update)
{
	if (m_pParticleInstance.Get() == 0)
	{
		return;
	}
	SeInstanceParticleSystemNode* const node = m_pParticleInstance.Get();
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	node->m_local = matrix;
	if (update != 0)
	{
		m_pParticleInstance->OnUpdateWorldTransform();
		m_pParticleInstance->TraverseUpdateWorldTransforms(false);
	}
}

void GameEffectParticleSystem::CalcLocalMatrix(SeInstanceParticleSystemNode* system, unsigned int emitter, SeInstanceTransformNode* follow)
{
	using namespace SlSimdMath;
	if (!m_isActive || system == 0 || follow == 0)
	{
		return;
	}
	const SlMatrix4& world = system->m_world;
	// the system's frame: x and y normalised, z = x cross y, then y = z cross x
	const SlVec x = Normalise3(SlVec(world.row[0]));
	const SlVec y = Normalise3(SlVec(world.row[1]));
	const SlVec z = Cross3(x, y);
	const SlMatN inverse = InverseN(SlMatN(x, Cross3(z, x), z, SlVec(world.row[3])));
	// the follow node's matrix taken into that frame
	const SlMatrix4& other = follow->m_world;
	SlMatrix4A local;
	SlMatN(TransformN(SlVec(other.row[0]), inverse), TransformN(SlVec(other.row[1]), inverse), TransformN(SlVec(other.row[2]), inverse),
		TransformN(SlVec(other.row[3]), inverse))
		.Store(local.Floats());
	SetLocalMatrix(system, emitter, local.AsMatrix4());
}

// 1 when the effect's time has run out; otherwise the modifiers run, the car entity is followed
// and the system is placed
int GameEffectParticleSystem::Update(float dt)
{
	Racer* const racer = m_pRacer;
	if (racer != 0 && m_pCarEntity == 0)
	{
		m_pCarEntity = racer->GetEntity(::eVehicleType_Current);
	}
	if (m_timeLeft > 0.0f)
	{
		const float left = m_timeLeft - dt;
		m_timeLeft = left;
		if (left < 0.0f)
		{
			return 1;
		}
	}
	switch (m_velocityMode)
	{
	case kModifier_Run:
		ModifyVelocitySpeed();
		break;
	}
	switch (m_lifeMode)
	{
	case kModifier_Run:
		ModifyLifeSpeed();
		break;
	}
	switch (m_scaleMode)
	{
	case kModifier_Run:
		ModifyScaleSpeed();
		break;
	}
	switch (m_spawnMode)
	{
	case kModifier_Run:
		ModifySpawnSpeed();
		break;
	}
	switch (m_parentMode)
	{
	case kParent_Car:
		if (racer != 0 && m_pParticleInstance != 0)
		{
			SeInstanceTransformNode* const entity = racer->GetEntity(::eVehicleType_Current);
			if (m_pCarEntity != entity)
			{
				m_pCarEntity = entity;
			}
		}
		break;
	}
	ModifySpawnTime();
	CalcLocalMatrix(m_pParticleInstance, 0xFFFFFFFF, m_pRelativeTo);
	return 0;
}

// the effect's particle system stops, is removed from the graph and let go
void GameEffectParticleSystem::Destroy()
{
	if (m_pParticleInstance.Get() != 0)
	{
		SetSystemActive(m_pParticleInstance, false);
		m_pParticleInstance->RemoveFromGraph(1);
		m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
	}
}
