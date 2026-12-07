#include "GameEffectDriftBoostParticles.h"
#include "SeParticle/Common/SeParticleAffector.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlMathsConstants.h"

// The types are in Libraries/Race/Source/RacingGame/GameEffectDriftBoostParticles.h. Not verified against the
// running game.

namespace
{
	const unsigned int kSystemDefinitionFlag_1 = 1;
	const unsigned int kNumBoost = 3;
	const unsigned int kNumSparks = 6;
}

extern const char* g_DriftBoostParticles_BoostDefinitions[6] = {
	"SeDefinitionParticleSystem_DriftBoost_01", "SeDefinitionParticleSystem_DriftBoost_02", "SeDefinitionParticleSystem_DriftBoost_03", "SeDefinitionParticleSystem_DriftBoost_04",
	"SeDefinitionParticleSystem_DriftBoost_05", "SeDefinitionParticleSystem_DriftBoost_06"
};         // 0x00B94374 ("SeDefinitionParticleSystem_DriftBoost_01".."_06")
extern const char* g_DriftBoostParticles_ReadyDefinitions[3] = { "SeDefinitionParticleSystem_DriftReady_01", "SeDefinitionParticleSystem_DriftReady_02", "SeDefinitionParticleSystem_DriftReady_03" };         // 0x00B9438C ("SeDefinitionParticleSystem_DriftReady_01".."_03")
extern const char* g_DriftBoostParticles_BuildDefinitions[3] = { "SeDefinitionParticleSystem_DriftBuild_01", "SeDefinitionParticleSystem_DriftBuild_02", "SeDefinitionParticleSystem_DriftBuild_03" };         // 0x00B94398 ("SeDefinitionParticleSystem_DriftBuild_01".."_03")
float g_DriftBoostParticles_ReadyDelay = 0.05f;                              // 0x00B943A4 (0.05)

// the instances leave the graph; the records and instances are forgotten
void GameEffectDriftBoostParticles::Effect::Reset()
{
	for (unsigned int i = 0; i < m_instances.GetSize(); ++i)
	{
		m_instances[i]->RemoveFromGraph(1);
	}
	m_emitters.m_uSize = 0;
	m_affectors.m_uSize = 0;
	m_instances.m_count = 0;
}

void GameEffectDriftBoostParticles::Effect::SetScale(float scale)
{
	for (unsigned int i = 0; i < m_emitters.m_uSize; ++i)
	{
		SlInstanceParticleEmitter* const emitter = m_emitters[i].m_pEmitterNode->m_pEmitter;
		if (emitter != 0)
		{
			emitter->m_fLifeMul = scale;
			SlSimdMath::SlVec::Splat(scale).Store(emitter->m_scaleMul);
		}
	}
}

GameEffectDriftBoostParticles::~GameEffectDriftBoostParticles()
{
}

// empty arrays (the instances growing by one, the records by 0x20), then reset; the records
// follow their locators until made otherwise
GameEffectDriftBoostParticles::Effect::Effect() : m_emitters(0, 0, 0, 0x20), m_affectors(0, 0, 0, 0x20)
{
	Reset();
	m_followLocators = 1;
}

void GameEffectDriftBoostParticles::Destroy()
{
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_boost[i].Reset();
		m_drift[i].Reset();
	}
	for (unsigned int i = 0; i < 6; ++i)
	{
		m_sparks[i].Reset();
	}
	m_smoke.Reset();
}

void GameEffectDriftBoostParticles::StartEffect(Effect* effects, int index)
{
	Effect& effect = effects[index];
	for (unsigned int i = 0; i < effect.m_emitters.m_uSize; ++i)
	{
		SeInstanceParticleEmitterNode* const node = effect.m_emitters[i].m_pEmitterNode;
		if (node->m_pEmitter != 0)
		{
			node->m_pEmitter->m_bOn = 1;
			node->m_pEmitter->Trigger();
		}
	}
}

void GameEffectDriftBoostParticles::StopEffect(Effect* effects, int index)
{
	Effect& effect = effects[index];
	for (unsigned int i = 0; i < effect.m_emitters.m_uSize; ++i)
	{
		SlInstanceParticleEmitter* const emitter = effect.m_emitters[i].m_pEmitterNode->m_pEmitter;
		if (emitter != 0)
		{
			emitter->m_bOn = 0;
		}
	}
}

void GameEffectDriftBoostParticles::ResetEffect()
{
	for (unsigned int i = 0; i < kNumBoost; ++i)
	{
		m_boost[i].ResetEffect();
		m_drift[i].ResetEffect();
	}
	for (unsigned int i = 0; i < kNumSparks; ++i)
	{
		m_sparks[i].ResetEffect();
	}
	m_smoke.ResetEffect();
	m_driftShown = 0;
	m_boostShown = 0;
	m_sparksShown = 0;
}

// An Effect made from a particle system definition: for each locator an instance, under the
// locator with the locator's world scale taken out of its local matrix, or under `parent` (the
// records then following the locators). The definition's flag 1 is cleared. Each emitter node of
// an instance gets a record (with its local matrix as its rest transform) and stops emitting;
// each affector node likewise, switched off: the children are checked against the definition
// affector class, which no instance node derives from. The delay is
// given to every record of an Effect made under `parent`.

void GameEffectDriftBoostParticles::CreateEffect(SeInstanceNode* parent, const Se_TPointerArray<SeInstanceTransformNode >& locators,
	SeDefinitionNode* definition, Effect& effect, unsigned int underLocators, float delay)
{
	using namespace SlSimdMath;
	if (definition == 0)
	{
		return;
	}
	const unsigned int followLocators = underLocators == 0;
	for (unsigned int i = 0; i < locators.GetSize(); ++i)
	{
		SeInstanceNode* owner = parent;
		if (underLocators != 0)
		{
			owner = locators[i];
		}
		effect.m_followLocators = followLocators;
		SeInstanceParticleSystemNode* const instance =
			static_cast<SeInstanceParticleSystemNode*>(definition->Instance(0, owner, 1).Get());
		effect.m_instances.Add(instance);
		if (instance == 0)
		{
			return;
		}
		SeDefinitionParticleSystemNode* const systemDefinition = (instance->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0
			? static_cast<SeDefinitionParticleSystemNode*>(instance->m_pDefinition.Get()) : 0;
		systemDefinition->m_flags &= ~kSystemDefinitionFlag_1;
		for (SeGraphNode* child = instance->m_pFirstChild.Get(); child != 0; child = child->m_pNextSibling.Get())
		{
			if (child->DerivesFrom(SeInstanceParticleEmitterNode::m_SE_RTTI) != 0)
			{
				const SePtr<SeInstanceParticleEmitterNode> emitter(static_cast<SeInstanceParticleEmitterNode*>(child));
				SeInstanceTransformNode* const locator = locators[i];
				const SlMat rest(emitter->m_local);
				effect.m_emitters.Reserve(effect.m_emitters.m_uSize + 1);
				NodeRecord& record = effect.m_emitters.m_pData[effect.m_emitters.m_uSize];
				rest.Store(record.m_rest);
				record.m_delay = 0.0f;
				record.m_pNode = emitter.Get();
				record.m_pLocator = locator;
				record.m_pSystem = instance;
				record.m_pEmitterNode = emitter.Get();
				++effect.m_emitters.m_uSize;
				if (emitter->m_pEmitter != 0)
				{
					emitter->m_pEmitter->m_bOn = 0;
				}
			}
			else if (child->DerivesFrom(SeDefinitionParticleAffectorNode::m_SE_RTTI) != 0)
			{
				const SePtr<SeInstanceParticleAffectorNode> affector(static_cast<SeInstanceParticleAffectorNode*>(child));
				SeInstanceTransformNode* const locator = locators[i];
				const SlMat rest(affector->m_local);
				effect.m_affectors.Reserve(effect.m_affectors.m_uSize + 1);
				NodeRecord& record = effect.m_affectors.m_pData[effect.m_affectors.m_uSize];
				rest.Store(record.m_rest);
				record.m_delay = 0.0f;
				record.m_pNode = affector.Get();
				record.m_pLocator = locator;
				record.m_pSystem = instance;
				record.m_pAffectorNode = affector.Get();
				++effect.m_affectors.m_uSize;
				if (affector->m_pAffector != 0)
				{
					affector->m_pAffector->m_enabled = 0;
				}
			}
		}
		if (effect.m_followLocators == 0)
		{
			// the locator's scale taken out: the identity's rows divided by its axes' lengths
			const SlMatrix4& world = locators[i]->m_world;
			const float lengthX = Sqrt(LengthSq3(SlVec(world.row[0]))).X();
			const float lengthY = Sqrt(LengthSq3(SlVec(world.row[1]))).X();
			const float lengthZ = Sqrt(LengthSq3(SlVec(world.row[2]))).X();
			const float inverseX = lengthX > 0.0f ? 1.0f / lengthX : 0.0f;
			const float inverseY = lengthY > 0.0f ? 1.0f / lengthY : 0.0f;
			const float inverseZ = lengthZ > 0.0f ? 1.0f / lengthZ : 0.0f;
			const SlMat identity(g_SlMatrix4_Identity);
			SlMatN(SlVec::Splat(inverseX) * identity.r[0], SlVec::Splat(inverseY) * identity.r[1],
				SlVec::Splat(inverseZ) * identity.r[2], identity.r[3]).Store(instance->m_local);
			instance->m_bLocalChanged = 1;
			instance->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(instance->m_initialMatrix, instance->m_local);
			}
		}
		else
		{
			for (unsigned int r = 0; r < effect.m_emitters.m_uSize; ++r)
			{
				effect.m_emitters[r].m_delay = delay;
			}
			for (unsigned int r = 0; r < effect.m_affectors.m_uSize; ++r)
			{
				effect.m_affectors[r].m_delay = delay;
			}
		}
	}
}

// A record following its locator: the locator's world matrix taken into the space of the system
// instance (times the inverse of the system's world: the adjugate rows over the determinant and
// the position taken back), its frame made orthonormal (x and y normalised, z = x cross y,
// y = z cross x), and the node's local matrix set to its rest matrix in that frame, moved back by
// the record's m_delay along z.
void GameEffectDriftBoostParticles::NodeRecord::Update()
{
	using namespace SlSimdMath;
	const SlSimdMath::SlMatrix4& system = m_pSystem->m_world;
	const SlVec r0(system.row[0]);
	const SlVec r1(system.row[1]);
	const SlVec r2(system.row[2]);
	const SlVec position(system.row[3]);
	const SlVec c0 = Cross3(r1, r2);
	const SlVec c2 = Cross3(r0, r1);
	const SlVec inv = Recip(SplatX(Dot3(r0, c0)));
	const SlVec c1 = Cross3(r2, r0);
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

	const SlSimdMath::SlMatrix4& locator = m_pLocator->m_world;
	const SlVec x = Normalise3(Transform(SlVec(locator.row[0]), inverse.AsMatrix4()));
	const SlVec y = Normalise3(Transform(SlVec(locator.row[1]), inverse.AsMatrix4()));
	const SlVec origin = Transform(SlVec(locator.row[3]), inverse.AsMatrix4());
	const SlVec z = Cross3(x, y);
	const SlVec u = Cross3(z, x);
	const SlMatN frame(x, u, z, origin);

	SlSimdMath::SlMatrix4 local;
	MultiplyN(m_rest, frame).Store(local);
	local.row[3].Z() = local.row[3].Z() - m_delay;
	SeInstanceTransformNode* const node = m_pNode;
	SlSimdMath::CopyMatrix(node->m_local, local);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_pNode->m_initialMatrix, m_pNode->m_local);
	}
}

// One group of effects at a level (0: none, else the effect at level - 1): a changed level stops
// the shown effect and starts the new one; the shown effect's records then follow their locators
// when its instances are not under them.

void GameEffectDriftBoostParticles::UpdateEffects(Effect* effects, int level, int shown)
{
	if (level != shown)
	{
		if (shown != 0)
		{
			StopEffect(effects, shown - 1);
		}
		if (level == 0)
		{
			return;
		}
		StartEffect(effects, level - 1);
	}
	if (level != 0)
	{
		effects[level - 1].SetMatrix(false);
	}
}

// The smoke of a failed drift: started at the given scale, its records following their locators
// when its instances are not under them.
void GameEffectDriftBoostParticles::TriggerSmokeFail(float scale)
{
	StartEffect(&m_smoke, 0);
	m_smoke.SetScale(scale);
	m_smoke.SetMatrix(false);
}

GameEffectDriftBoostParticles::GameEffectDriftBoostParticles()
{
	m_driftShown = 0;
	m_boostShown = 0;
	m_sparksShown = 0;
	ResetEffect();
}

// the records following their locators (always when forced), when the instances are not under them
void GameEffectDriftBoostParticles::Effect::SetMatrix(bool force)
{
	if (m_followLocators != 0 || force)
	{
		for (unsigned int i = 0; i < m_emitters.m_uSize; ++i)
		{
			m_emitters[i].Update();
		}
		for (unsigned int i = 0; i < m_affectors.m_uSize; ++i)
		{
			m_affectors[i].Update();
		}
	}
}

// the emitters stop emitting, the affectors are switched off and the instances' particles reset,
// then every record is brought up to date
void GameEffectDriftBoostParticles::Effect::ResetEffect()
{
	for (unsigned int i = 0; i < m_emitters.m_uSize; ++i)
	{
		SlInstanceParticleEmitter* const emitter = m_emitters[i].m_pEmitterNode->m_pEmitter;
		if (emitter != 0)
		{
			emitter->m_bOn = 0;
		}
	}
	for (unsigned int i = 0; i < m_affectors.m_uSize; ++i)
	{
		SlInstanceParticleAffector* const affector = m_affectors[i].m_pAffectorNode->m_pAffector;
		if (affector != 0)
		{
			affector->m_enabled = 0;
		}
	}
	for (unsigned int i = 0; i < m_instances.GetSize(); ++i)
	{
		SlInstanceParticleSystem* const system = m_instances[i]->m_pSystem;
		if (system != 0)
		{
			system->ResetParticles();
		}
	}
	SetMatrix(true);
}

// Init: the effects created under the node at its locators. Each drift level gets its build
// system under the locators and its ready system following them (after the ready delay); the six
// boost levels and the fail smoke follow the locators. The smoke's emitter and affector records
// are then turned half a turn about z (the quaternion of a half angle of pi/2): each rest matrix
// becomes that rotation times it.
void GameEffectDriftBoostParticles::Init(SeInstanceNode* parent, const Se_TPointerArray<SeInstanceTransformNode >& locators)
{
	using namespace SlSimdMath;
	for (unsigned int i = 0; i < 3; ++i)
	{
		SeDefinitionNode* const ready = static_cast<SeManagerBase*>(SeParticleManager::ms_pSE_RTTI_SINGLETON)->FindDefinition(g_DriftBoostParticles_ReadyDefinitions[i]).Get();
		CreateEffect(parent, locators, ready, m_boost[i], 0, g_DriftBoostParticles_ReadyDelay);
		SeDefinitionNode* const build = static_cast<SeManagerBase*>(SeParticleManager::ms_pSE_RTTI_SINGLETON)->FindDefinition(g_DriftBoostParticles_BuildDefinitions[i]).Get();
		CreateEffect(parent, locators, build, m_drift[i], 1, 0.0f);
	}
	for (unsigned int i = 0; i < 6; ++i)
	{
		SeDefinitionNode* const boost = static_cast<SeManagerBase*>(SeParticleManager::ms_pSE_RTTI_SINGLETON)->FindDefinition(g_DriftBoostParticles_BoostDefinitions[i]).Get();
		CreateEffect(parent, locators, boost, m_sparks[i], 0, 0.0f);
	}
	SeDefinitionNode* const fail = static_cast<SeManagerBase*>(SeParticleManager::ms_pSE_RTTI_SINGLETON)->FindDefinition("SeDefinitionParticleSystem_DriftFail").Get();
	CreateEffect(parent, locators, fail, m_smoke, 0, 0.0f);

	SlVector4 quat;
	QuaternionAxisAngle(SlVec(g_SlVector4_ZAxis), kHalfPi).Store(quat);
	SlVec r0;
	SlVec r1;
	SlVec r2;
	QuaternionRows(quat, r0, r1, r2);
	const SlVec r3(0.0f, 0.0f, 0.0f, 1.0f);
	for (unsigned int i = 0; i < m_smoke.m_emitters.m_uSize; ++i)
	{
		SlMatrix4& rest = m_smoke.m_emitters.m_pData[i].m_rest;
		SlMatN(Transform(r0, rest), Transform(r1, rest), Transform(r2, rest), Transform(r3, rest)).Store(rest);
	}
	for (unsigned int i = 0; i < m_smoke.m_affectors.m_uSize; ++i)
	{
		SlMatrix4& rest = m_smoke.m_affectors.m_pData[i].m_rest;
		SlMatN(Transform(r0, rest), Transform(r1, rest), Transform(r2, rest), Transform(r3, rest)).Store(rest);
	}
}

// The shown levels: drift 0..3 (0 none), boost 1 above the drift level while boosting, sparks
// 0..6; a drift that ends at level 1 without a boost shows the failed smoke.
void GameEffectDriftBoostParticles::Update(unsigned int drift, unsigned int boosting, unsigned int sparks, float)
{
	if (static_cast<int>(drift) >= 3)
	{
		drift = 3;
	}
	if (static_cast<int>(sparks) >= 6)
	{
		sparks = 6;
	}
	const int boost = boosting != 0 ? static_cast<int>(drift) + 1 : 0;
	UpdateEffects(m_sparks, static_cast<int>(sparks), static_cast<int>(m_sparksShown));
	UpdateEffects(m_boost, static_cast<int>(drift), static_cast<int>(m_boostShown));
	UpdateEffects(m_drift, boost, m_driftShown);
	if (boost != m_driftShown && boost == 0 && m_driftShown == 1)
	{
		TriggerSmokeFail(1.0f);
	}
	m_driftShown = boost;
	m_sparksShown = sparks;
	m_boostShown = drift;
}

// the affector and emitter records go, then the instances (deleted first when the array owns
// them) and their array
GameEffectDriftBoostParticles::Effect::~Effect()
{
}
