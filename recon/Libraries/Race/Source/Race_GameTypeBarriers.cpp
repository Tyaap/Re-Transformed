#include "SeCore/Common/SePtrBase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"

#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypeBarriers.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include <new>

#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

// The generated classes have no member names for these
// values, so they are reached by offset (At); the XML names are the original strings.

static float BarrierHandicapTime = 0.3f;                        // 0x00B8BE98
static float BarrierLife = 15.0f;                       // 0x00B8BE9C
static float BarrierSeparationMin = 70.0f;                       // 0x00B8BEA0
static float BarrierSeparationMax = 200.0f;                      // 0x00B8BEA4
static float BarrierSpawnDistMin = 100.0f;                      // 0x00B8BEA8
static float BarrierSpawnDistMax = 200.0f;    // 0x00B8BEAC

// The mode's bookkeeping: a player record per racer, 200 barrier objects (state: 1 free, 2 in use),
// the elapsed time, whether the game nodes are on, the leader's track distance and a seed (1234).
// The barrier spacing and spawn distance shrink from their maxima to
// their minima over the first three minutes.
//
// Events: a weapon that hits a barrier sends RaceEventInterface event 0x40A075DE (mode event 0x10,
// barrier hit by a weapon), a racer that hits one 0xC17A3014 (mode event 4); mode event 8 ends the
// game; mode event 1 is the base class's.

static float BarrierSeparation = BarrierSeparationMax;  // 0x00C4BA04
static float BarrierSpawnDist = BarrierSpawnDistMax;    // 0x00C4BA08

namespace
{
	const unsigned int kNumScores = 8;
	const unsigned int kNumBarriers = 200;
	const int kEvent_HitByWeapon = 0x40A075DE;
	const int kEvent_HitByRacer = static_cast<int>(HASH_TargetSmash);
	// Guessed: the names.
	enum
	{
		kModeEvent_RacerHit = 4,
		kModeEvent_GameOver = 8,
		kModeEvent_WeaponHit = 0x10
	};

	const unsigned int kGameOverLap = 3;
	const double kDifficultyTime = 180.0;
	const int kSeed = 0x4D2;

	const unsigned int kExplosionAlignment = 0x10;
	const float kExplosionTime = 2.0f;

	const double kBehindLimit = -100.0;
	const double kAheadLimit = 400.0;
	const double kPullBack = 0.9f;
	const float kSurfaceBlend = 0.5f;

	const double kGrowRate = 0.9f;
	const double kGrowStart = 0.1f;
	const double kShrinkTime = 1.0;

	const double kBarrierSpacing = 4.1f;
}

// A row of barriers across the track: one in the middle and pairs either side every 4.1 units out
// to half the track's width, leaving one random gap (from the seed; the middle is
// never the gap when the row has more than three places). The location's vectors are fetched in
// the order up, direction, side and width; here they are GetPointOnCrossSection,
// GetTrackDir, GetTrackUp and GetTrackSide (the width).

void Race_GameTypeBarriers::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessF32(parent, "BarrierLife", &BarrierLife, flags, 2.0f, 600.0f, 1.0f);
		SlXML::AccessF32(parent, "BarrierHandicapTime", &BarrierHandicapTime, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "BarrierSeparationMin", &BarrierSeparationMin, flags, 40.0f, 1000.0f, 1.0f);
		SlXML::AccessF32(parent, "BarrierSeparationMax", &BarrierSeparationMax, flags, 40.0f, 1000.0f, 1.0f);
		SlXML::AccessF32(parent, "BarrierSpawnDistMin", &BarrierSpawnDistMin, flags, 40.0f, 1000.0f, 1.0f);
		SlXML::AccessF32(parent, "BarrierSpawnDistMax", &BarrierSpawnDistMax, flags, 40.0f, 1000.0f, 1.0f);
	}
}

void Race_GameTypeBarriers::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "Barriers";
	}
	if (flags != 0)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, sheet, flags, 1);
		SerialiseModeXmlSheet(group, flags);
	}
}

int Race_GameTypeBarriers::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_nodesOn = 1;
	}
	return 1;
}

// a weapon's phantom hit a barrier: the weapon's owner (a local racer) reports it
void Race_GameTypeBarriers::CheckBarrierHitByWeapon(TriggerPhantomInstanceNode* phantom)
{
	if (phantom == 0 || (phantom->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) == 0)
	{
		return;
	}
	const int index = Race_GameTypeTrackBase::GetRacerLaunchedWeapon(phantom);
	if (index < 0)
	{
		return;
	}
	const Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return;
	}
	if (racer->IsRemotePlayer())
	{
		return;
	}
	RaceHandler::RaceEventInterface(racer->m_index, kEvent_HitByWeapon, phantom->m_linkUids[0], phantom);
}

void Race_GameTypeBarriers::ResetScores()
{
	for (unsigned int i = 0; i < kNumScores; ++i)
	{
		BarrierScore& score = m_scores[i];
		score.m_score = 0;
		score.m_unknown8 = 0;
		score.m_unknown4 = 0;
		score.m_unknown10 = 0;
		score.m_finished = 0;
	}
}

void Race_GameTypeBarriers::Adjustdifficulty()
{
	float elapsed = static_cast<float>(m_elapsedTime / kDifficultyTime);
	if (elapsed < 0.0f)
	{
		elapsed = 0.0f;
	}
	else if (elapsed > 1.0f)
	{
		elapsed = 1.0f;
	}
	const float remaining = 1.0f - elapsed;
	BarrierSeparation = BarrierSeparationMin + (BarrierSeparationMax - BarrierSeparationMin) * remaining;
	BarrierSpawnDist = BarrierSpawnDistMin + (BarrierSpawnDistMax - BarrierSpawnDistMin) * remaining;
}

// AllocBarrier (for InstanceBarrier): the first free barrier of the 200 is taken; 0
// when all are in use.
void* Race_GameTypeBarriers::AllocBarrier()
{
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		if (m_objects[i].m_state == PoolObjectState_Free)
		{
			m_objects[i].m_state = PoolObjectState_InUse;
			return &m_objects[i];
		}
	}
	return 0;
}

// the game ends once the leader is on lap three or nobody is still racing
void Race_GameTypeBarriers::UpdateGameOverCheck()
{
	bool racing = false;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_pRacerStats != 0 && m_scores[i].m_finished != 1)
		{
			racing = true;
		}
	}
	if (static_cast<unsigned int>(GetLeaderCurrentLap()) >= kGameOverLap || !racing)
	{
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
	}
}

void Race_GameTypeBarriers::RaceEventInterface(int racer, int event, int value, void*)
{
	if (RaceHandler::GetCar(racer) == 0)
	{
		return;
	}
	if (event == kEvent_HitByWeapon)
	{
		SendNetMessage_RaceModeEvent(racer, kModeEvent_WeaponHit, value, 0);
	}
	else if (event == kEvent_HitByRacer)
	{
		SendNetMessage_RaceModeEvent(racer, kModeEvent_RacerHit, value, 0);
	}
}

// a trigger hit: tell everyone the mode is completed (inlined on the PC)
void Race_GameTypeBarriers::TriggerCollision(int racer, int value)
{
	SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
}

// Starting over: every barrier record and barrier object lets go of its nodes (the SePtr releases
// are inlined), the gates and nodes are off again, two counters are cleared, then the mode resets
// (through the virtual Reset).
void Race_GameTypeBarriers::Init()
{
	m_gatesSetUp = 0;
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		Barrier_Gate& gate = m_gates[i];
		gate.m_pNode = static_cast<SeInstanceTransformNode*>(0);
		gate.m_pCollisionNode = static_cast<TriggerPhantomInstanceNode*>(0);
		gate.m_hasNode = 0;
		gate.m_inUse = 0;
	}
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		PoolObjectEntry& object = m_objects[i];
		object.m_pEffectNode = static_cast<SeInstanceTransformNode*>(0);
		object.m_node218 = static_cast<TriggerPhantomInstanceNode*>(0);
		object.m_state = PoolObjectState_None;
	}
	m_counters = 0;
	m_unknown7F7A4 = 0;
	m_nodesOn = 0;
	Reset();
}

bool Race_GameTypeBarriers::CreateBarrierObjects()
{
	SeDefinitionNode* const entity = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/track_furniture/scenes/primcube_entity.mb:se_entity_root_primcube.model").Get();
	if (entity == 0 || RaceHandler::m_pTrack == 0)
	{
		return false;
	}
	SeInstanceNode* const root = static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
	if (root == 0)
	{
		return false;
	}
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		PoolObjectEntry& object = m_objects[i];
		{
			SePtr<SeInstanceNode> instance(entity->Instance(0, root, 0));
			const SePtr<SeInstanceTransformNode> held(static_cast<SeInstanceTransformNode*>(instance.Get()));
			object.m_pEffectNode = held;
		}
		SeDefinitionNode* const phantomDefinition = static_cast<SeManagerBase*>(TriggerPhantomManager::ms_pSE_RTTI_SINGLETON)->FindDefinition(SlStringIdHash<22>::Calc("BarrierTriggerPhantom", kFnvOffsetBasis)).Get();
		{
			SePtr<SeInstanceNode> instance(phantomDefinition->Instance(0, static_cast<SeInstanceNode*>(object.m_pEffectNode.Get()), 0));
			const SePtr<TriggerPhantomInstanceNode> held(static_cast<TriggerPhantomInstanceNode*>(instance.Get()));
			object.m_node218 = held;
		}
		object.m_state = PoolObjectState_Free;
	}
	return true;
}

void Race_GameTypeBarriers::ReleaseBarrier(int index)
{
	const SeGraphNode* const barrierNode = m_gates[index].m_pNode.Get();
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		if (m_objects[i].m_pEffectNode.Get() == barrierNode)
		{
			PoolObjectState& state = m_objects[i].m_state;
			if (state == PoolObjectState_InUse)
			{
				state = PoolObjectState_Free;
			}
			break;
		}
	}
	if (m_gates[index].m_pNode.Get() != 0)
	{
		m_gates[index].m_pNode.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	SeInstanceTransformNode* const node = m_gates[index].m_pNode.Get();
	if (node != 0)
	{
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(node->m_local.row[3]);
	}
	if (m_gates[index].m_pCollisionNode.Get() != 0)
	{
		m_gates[index].m_pCollisionNode.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	m_gates[index].m_hasNode = 0;
	m_gates[index].m_pNode = static_cast<SeInstanceTransformNode*>(0);
	m_gates[index].m_pCollisionNode = static_cast<TriggerPhantomInstanceNode*>(0);
}

// the gate holding that instance, or -1
int Race_GameTypeBarriers::FindObjectbyInstanceId(int instanceId)
{
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		if (m_gates[i].m_instanceId == instanceId)
		{
			return static_cast<int>(i);
		}
	}
	return -1;
}

void Race_GameTypeBarriers::BarrierCollision(int racerId, int instanceId)
{
	const int index = FindObjectbyInstanceId(instanceId);
	if (index < 0 || static_cast<unsigned int>(index) >= kNumBarriers)
	{
		return;
	}
	const SePtr<SeInstanceTransformNode> barrier(m_gates[index].m_pNode.Get());
	if (barrier.Get() == 0 || m_gates[index].m_hasNode == 0)
	{
		return;
	}
	SeInstanceNode* const root = static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
	GameEffectParticleSystem* const effect = new (kMemAlloc, kExplosionAlignment) GameEffectParticleSystem();
	effect->OnInstance(root, "SeDefinitionParticleSystem_Crate_A_EXP", 0, 1);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	effect->Start(0.0f);
	effect->m_timeLeft = kExplosionTime;
	effect->m_spawnTimeEnd = kExplosionTime;
	effect->SetLocalMatrix(*effect->GetSystem(), 0xFFFFFFFF, m_gates[index].m_matrix);
	ReleaseBarrier(index);
	Racer* const racer = RaceHandler::GetCar(racerId);
	if ((racer->m_statusController.m_activeStatusMask & ::status_Shield) == 0)
	{
		SlowdownSeverity severity;
		severity.m_value = SlowdownSeverity::kSeverity_Medium;
		WeaponObject::ApplyFullWeaponEffect(racer, ::status_SpinOut, severity);
	}
}

// a weapon hit a barrier: the same explosion and removal, with no racer to hit
void Race_GameTypeBarriers::BarrierCollisionWeapon(int, int instanceId)
{
	const int index = FindObjectbyInstanceId(instanceId);
	if (index < 0 || static_cast<unsigned int>(index) >= kNumBarriers)
	{
		return;
	}
	const SePtr<SeInstanceTransformNode> barrier(m_gates[index].m_pNode.Get());
	if (barrier.Get() == 0 || m_gates[index].m_hasNode == 0)
	{
		return;
	}
	SeInstanceNode* const root = static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
	GameEffectParticleSystem* const effect = new (kMemAlloc, kExplosionAlignment) GameEffectParticleSystem();
	effect->OnInstance(root, "SeDefinitionParticleSystem_Crate_A_EXP", 0, 1);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	effect->Start(0.0f);
	effect->m_timeLeft = kExplosionTime;
	effect->m_spawnTimeEnd = kExplosionTime;
	effect->SetLocalMatrix(*effect->GetSystem(), 0xFFFFFFFF, m_gates[index].m_matrix);
	ReleaseBarrier(index);
}

void Race_GameTypeBarriers::AgeBarrier(unsigned int index)
{
	using namespace SlSimdMath;
	Barrier_Gate& gate = m_gates[index];
	if (gate.m_hasNode == 0)
	{
		return;
	}
	const float age = m_elapsedTime - gate.m_spawnTime;
	float scale;
	if (age < 1.0f)
	{
		scale = static_cast<float>(kGrowRate * age + kGrowStart);
	}
	else if (gate.m_life - age < kShrinkTime)
	{
		scale = age - gate.m_life;
	}
	else
	{
		scale = 1.0f;
	}
	gate.m_pNode.Get()->SignalDirty();
	gate.m_pNode.Get()->m_bLocalChanged = 1;
	MultiplyN(SlMatN(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale, 0.0f), SlVec(cWAxis)),
		gate.m_matrix).Store(gate.m_pNode.Get()->m_local);
	if (gate.m_life < age)
	{
		ReleaseBarrier(static_cast<int>(index));
	}
}

void Race_GameTypeBarriers::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		// guessed name: release-empty (its debug output stripped); the call keeps case 1 as its own label (f343)
		DebugModeCompleted();
		break;
	case kModeEvent_RacerHit:
		BarrierCollision(racer, value);
		break;
	case kModeEvent_GameOver:
		TriggerCollision(racer, value);
		break;
	case kModeEvent_WeaponHit:
		BarrierCollisionWeapon(racer, value);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

Barrier_Gate::Barrier_Gate()
{
	m_pNode = static_cast<SeInstanceTransformNode*>(0);
	m_pCollisionNode = static_cast<TriggerPhantomInstanceNode*>(0);
	m_hasNode = 0;
}

int Barrier_Gate::AddCollisionNode(SeInstanceTransformNode* node, unsigned int barrier, unsigned int, unsigned int message, int numActivations)
{
	if (node == 0)
	{
		return 0;
	}
	{
		const SePtr<TriggerPhantomInstanceNode> held(static_cast<TriggerPhantomInstanceNode*>(node));
		m_pCollisionNode = held;
	}
	TriggerPhantomInstanceNode* const kept = m_pCollisionNode.Get();
	if (kept == 0)
	{
		return 0;
	}
	kept->m_messageHashes[0] = message;
	kept->m_linkUids[0] = barrier;
	kept->m_numActivations = numActivations;
	m_hasNode = 1;
	return reinterpret_cast<int>(kept);
}

void Race_GameTypeBarriers::SetupTrackGates()
{
	if (m_nodesOn == 0 || m_gatesSetUp != 0 || !CreateBarrierObjects())
	{
		return;
	}
	SeNodeBase* const node = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(SlStringIdHash<10>::Calc("Barriers1", kFnvOffsetBasis)).Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	m_gatesSetUp = 1;
}

// The barriers mode: the track base, its gates, triggers and pooled objects, the end marker
// (0x12345678), then Init (called directly). Going away, the objects leave the graph and the mode
// resets before the members go.
Race_GameTypeBarriers::Race_GameTypeBarriers()
{
	Race_GameTypeBarriers::Init();
}

Race_GameTypeBarriers::~Race_GameTypeBarriers()
{
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		if (m_objects[i].m_pEffectNode.Get() != 0)
		{
			m_objects[i].m_pEffectNode->RemoveFromGraph(1);
		}
	}
	Race_GameTypeBarriers::Reset();
}

void Race_GameTypeBarriers::LoadedInit()
{
	CreateBarrierObjects();
	Race_GameTypeBase::LoadedInit();
}

// a new game: scores and clock cleared, the leader's track distance taken, every barrier freed
void Race_GameTypeBarriers::Reset()
{
	m_random.Seed(kSeed);
	ResetScores();
	m_elapsedTime = 0.0f;
	m_leaderTrackDist = 0.0f;
	Racer* const leader = RaceHandler::GetCar(RaceHandler::m_pRacePositions[0].m_racer);
	if (leader != 0)
	{
		NavRacingLineTracker* const tracker = &leader->m_lineTracker;
		if (tracker != 0)
		{
			m_leaderTrackDist = tracker->GetTrackDist();
		}
	}
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		PoolObjectState& state = m_objects[i].m_state;
		if (state == PoolObjectState_InUse)
		{
			state = PoolObjectState_Free;
		}
	}
	for (unsigned int i = 0; i < kNumBarriers; ++i)
	{
		ReleaseBarrier(static_cast<int>(i));
	}
	m_gameOverSent = 0;
}

// A barrier in the first free gate, on the track where the ray meets it, four times as wide and high as the
// cube it is made from. The pool's objects give the gate its node and its collision node; both are shown.

void Race_GameTypeBarriers::InstanceBarrier(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& side, SlSimdMath::SlVector4& up, SlSimdMath::SlVector4& direction)
{
	SeDefinitionNode* const entity = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/track_furniture/scenes/primcube_entity.mb:se_entity_root_primcube.model").Get();
	if (entity == 0)
	{
		return;
	}
	unsigned int index = 0;
	while (m_gates[index].m_pNode.Get() != 0)
	{
		if (++index >= kNumBarriers)
		{
			return;
		}
	}
	SlSimdMath::SlMatrix4 scale;
	scale.row[0] = SlSimdMath::SlVec(4.0f, 0.0f, 0.0f, 0.0f);
	scale.row[1] = SlSimdMath::SlVec(0.0f, 4.0f, 0.0f, 0.0f);
	scale.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
	scale.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
	const SlSimdMath::SlMatrix4A track = GetTrackIntersect(position, side, up, direction);
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::MultiplyStored(scale, track.AsMatrix4()).Store(matrix);
	PoolObjectEntry* const object = static_cast<PoolObjectEntry*>(AllocBarrier());
	if (object != 0)
	{
		m_gates[index].m_pNode = object->m_pEffectNode;
		m_gates[index].SetObjectMatrix(matrix);
		m_gates[index].m_inUse = 1;
		m_gates[index].AddCollisionNode(static_cast<SeInstanceTransformNode*>(object->m_node218.Get()), m_counters,
			SlStringIdHash<24>::Calc("Barriers_Collision_Gate", kFnvOffsetBasis), HASH_TargetSmash, 0);
		SeNodeBase* const node = m_gates[index].m_pNode.Get();
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		SeNodeBase* const collision = m_gates[index].m_pCollisionNode.Get();
		collision->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
	m_gates[index].m_instanceId = m_counters;
	m_gates[index].m_spawnTime = m_elapsedTime;
	m_gates[index].m_life = BarrierLife + m_random.genrand_f32(-2.0f, 2.0f);
	++m_counters;
}

// 0x007A9BA0 folded on PC with Race_GameTypeGrandPrixRace::UpdateCurrentPositions
void Race_GameTypeBarriers::UpdateCurrentPositions(RacePosition* positions)
{
	this->::Race_GameTypeRace::UpdateCurrentPositions(positions);
}

void Race_GameTypeBarriers::SetupBarriers(SlSimdMath::SlVector4& position, NavRacingLineLocation& location)
{
	SlSimdMath::SlVector4 up;
	SlSimdMath::SlVector4 direction;
	SlSimdMath::SlVector4 side;
	location.GetTrackUp(&up);
	location.GetTrackDir(&direction);
	location.GetTrackSide(&side);
	const int pairs = static_cast<int>(location.GetTrackWidth() * 0.5f / kBarrierSpacing);
	const int places = pairs * 2 + 1;
	unsigned char gap = static_cast<unsigned char>(m_random.genrand_u32()) % static_cast<unsigned char>(places);
	if (places > 3)
	{
		gap = static_cast<unsigned char>(m_random.genrand_u32()) % static_cast<unsigned char>(places - 2);
	}
	if (gap != 0)
	{
		InstanceBarrier(position, side, up, direction);
	}
	for (int i = 0; i < pairs; ++i)
	{
		const float distance = static_cast<float>((i + 1) * kBarrierSpacing);
		const SlSimdMath::SlVec offset = SlSimdMath::SlVec::Splat(distance) * SlSimdMath::SlVec(side);
		SlSimdMath::SlVector4 right = SlSimdMath::SlVec(position) + offset;
		SlSimdMath::SlVector4 left = SlSimdMath::SlVec(position) - offset;
		if (gap != static_cast<unsigned int>(2 * i + 1))
		{
			InstanceBarrier(right, side, up, direction);
		}
		if (gap != static_cast<unsigned int>(2 * i + 2))
		{
			InstanceBarrier(left, side, up, direction);
		}
	}
}

void Race_GameTypeBarriers::UpdateBarriers()
{
	if (static_cast<unsigned char>(m_gameOverSent) != 0)
	{
		return;
	}
	if (m_gatesSetUp != 0)
	{
		for (unsigned int i = 0; i < kNumBarriers; ++i)
		{
			AgeBarrier(i);
			CheckBarrierHitByWeapon(m_gates[i].m_pCollisionNode.Get());
		}
	}
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		return;
	}
	Racer* const leader = RaceHandler::GetCar(RaceHandler::m_pRacePositions[0].m_racer);
	if (leader == 0)
	{
		return;
	}
	NavRacingLineTracker* const tracker = &leader->m_lineTracker;
	NavRacingLineLocation location;
	const float distance = tracker->GetTrackDist();
	const float ahead = distance - m_leaderTrackDist;
	const float separation = BarrierSeparation;
	if (ahead < kBehindLimit)
	{
		m_leaderTrackDist = static_cast<float>(distance - separation * kPullBack);
	}
	if (ahead > kAheadLimit)
	{
		m_leaderTrackDist = distance;
	}
	if (!(separation + m_leaderTrackDist < distance))
	{
		return;
	}
	m_leaderTrackDist = distance;
	float lineDistance;
	tracker->GetPointDownRacingLine(BarrierSpawnDist, &location, &lineDistance, 0, 0);
	location.m_across = kSurfaceBlend;
	SlSimdMath::SlVector4 point(location.LocalToWorldSurface()->m_position);
	if (location.m_pLine != 0)
	{
		SetupBarriers(point, location);
	}
}

void Race_GameTypeBarriers::ModeUpdate(float dt)
{
	Race_GameTypeTrackBase::ModeUpdate(dt);
	m_elapsedTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_elapsedTime;
	SetupTrackGates();
	UpdateBarriers();
	Adjustdifficulty();
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}
