#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitBarriers.h"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"

#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "RaceHandler.h"
#include "RacePosition.h"
#include "Libraries/Race/Source/Racer.h"
#include <math.h>
#include "Libraries/Race/Source/Race_GameTypeBarriers.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/NetMessage_LaunchWeapon.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Race_GameTypeTrackBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlowdownSeverity.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Track.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Pursuit.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The tank's barrier attack keeps its random offset and the hits a barrier takes in two file
// statics.
//
// The statics' names are descriptive.

static unsigned int RandBarrierOffset;                                  // 0x00C5468C
static unsigned int BarrierHits;                                          // 0x00C54690
static float BarrierWidth = 4.0f;                                            // 0x00BA95B4

// TriggerBarrierWave sets a row of barriers up at the centre of the track the barrier distance (tunable) down the
// tank's racing line, when there is track there.

float g_Pursuit_BarrierHeight = 4.0f;                                           // 0x00BA9674
float g_Pursuit_BarrierLife = 15.0f;                                             // 0x00BA96F0
float g_Pursuit_BarrierDistance = -2.0f;                                     // 0x00BA9710

extern int sDamage_Barrier;        // 0x00B896CC

unsigned int g_WeaponOnAnimHash_5 = FnvHashString("assets/default/gamemodes/scenes/barrier_entity.mb:se_entity_root_barrier|se_animator_barrier|se_anim_stream_barrier|weapon_on.anim");                                       // 0x00C546D8
unsigned int g_WeaponIdleAnimHash_5 = FnvHashString("assets/default/gamemodes/scenes/barrier_entity.mb:se_entity_root_barrier|se_animator_barrier|se_anim_stream_barrier|weapon_idle.anim");                                     // 0x00C546DC
unsigned int g_WeaponOffAnimHash_4 = FnvHashString("assets/default/gamemodes/scenes/barrier_entity.mb:se_entity_root_barrier|se_animator_barrier|se_anim_stream_barrier|weapon_off.anim");                                      // 0x00C546E0

namespace
{
	const unsigned int kNumGates = 0x40;
}

void Race_GameTypePursuit::SetRandomOffsetBarrier(unsigned int offset)
{
	RandBarrierOffset = offset;
}

void Race_GameTypePursuit::SetBarrierHits(unsigned int hits)
{
	BarrierHits = hits;
}

// TriggerBarrierEX: one barrier launch at the point, sent to the network.
void Race_GameTypePursuit::TriggerBarrierEX(SlSimdMath::SlVector4& point)
{
	WeaponLaunchProperties props;
	props.m_position = point;
	props.m_type = static_cast<WeaponType>(g_Race_GameTypePursuit_BarrierWeaponType);
	props.m_pRacer = 0;
	RaceNetworkManager* const network = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	SumoNet::NetMessageManager* const sender = network->m_pMessageManager;
	if (network->m_pMessageFactory != 0 && sender != 0)
	{
		NetMessage_LaunchWeapon* const message = static_cast<NetMessage_LaunchWeapon*>(network->m_pMessageFactory->CreateMessage(RaceNetMessageFactory::kMessage_LaunchWeapon));
		if (message != 0)
		{
			message->SetParameters(&props);
			sender->SendMessage(message, 0);
		}
	}
}

void Race_GameTypePursuit::CheckBarrierHitByWeapon(Barrier_Gate* gate)
{
	TriggerPhantomInstanceNode* const phantom = gate->m_pCollisionNode.Get();
	if (phantom == 0 || (phantom->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) == 0)
	{
		return;
	}
	if (gate->m_hits > 0)
	{
		--gate->m_hits;
	}
	if (gate->m_hits > 0)
	{
		return;
	}
	const int index = GetRacerLaunchedWeapon(phantom);
	if (index < 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return;
	}
	if (racer->IsLocallyControlled() != 0)
	{
		RaceHandler::RaceEventInterface(racer->m_index, ::kRaceEvent_BarrierShot,
			phantom->m_linkUids[0], phantom);
	}
	racer->HandleScoringMessage(HASH_Score_PursuitBreakthrough, 0, 1);
}

// Every gate gives up its nodes and none has been spawned.
void Race_GameTypePursuit::InitBarriers()
{
	for (int i = 0; i < 64; ++i)
	{
		Barrier_Gate& gate = m_gates[i];
		gate.m_pNode = 0;
		gate.m_pCollisionNode = 0;
		gate.m_hasNode = 0;
		gate.m_inUse = 0;
		gate.m_state = PoolObjectState_None;
	}
	m_barrierSpawnCount = 0;
}

// Every gate's effect node leaves its graph and is let go.
void Race_GameTypePursuit::ReleaseGateEffectNodes()
{
	for (int i = 0; i < 64; ++i)
	{
		SePtr<SeInstanceTransformNode>& node = m_gates[i].m_pEffectNode;
		if (node.Get() != 0)
		{
			node->RemoveFromGraph(1);
			node = 0;
		}
	}
}

// GetGapLocations: the gap of a barrier row from a track location -- the lane under the race leader (its racing line
// offset less 0.5, clamped to +-0.5, across the track width, in barrier widths plus one), jittered by up to the barrier
// random offset (at most half the lanes; xorshift state), folded to a lane index (0, 1, -1, 2, -2 -> 0, 2, 1, 4, 3)
// and clamped to the lanes; the other entries are cleared to -1.

void Race_GameTypePursuit::GetGapLocations(NavRacingLineLocation& location, unsigned int* gaps, unsigned int count)
{
	for (unsigned int i = 0; i < count; ++i)
	{
		gaps[i] = 0xFFFFFFFF;
	}
	const float step = BarrierWidth + 1.0f;
	float across = RaceHandler::GetCar(RaceHandler::m_pRacePositions[0].m_racer)->m_lineTracker.m_location.m_across - 0.5f;
	if (across < -0.5f)
	{
		across = -0.5f;
	}
	else if (across > 0.5f)
	{
		across = 0.5f;
	}
	const float offset = location.GetTrackWidth() * across;
	int lane = static_cast<int>(offset / step);
	if (0 < static_cast<int>(RandBarrierOffset))
	{
		unsigned int spread = RandBarrierOffset;
		if (static_cast<int>(count) / 2 < static_cast<int>(RandBarrierOffset))
		{
			spread = count >> 1;
		}
		const unsigned char roll = static_cast<unsigned char>(m_random.genrand_u32());
		lane = lane + static_cast<unsigned char>(roll % static_cast<unsigned char>(spread * 2 + 1)) - spread;
	}
	const int magnitude = lane < 0 ? -lane : lane;
	unsigned int index = 0;
	if (magnitude != 0)
	{
		index = static_cast<unsigned int>(magnitude * 2) - (lane < 0 ? 1u : 0u);
	}
	if (index < count)
	{
		*gaps = index;
		return;
	}
	*gaps = count - 1;
}

// whether the value is one of the list's first count entries
static bool ListContains(unsigned int* list, unsigned int value, unsigned int count)
{
	for (unsigned int i = 0; i < count; ++i)
	{
		if (list[i] == value)
		{
			return true;
		}
	}
	return false;
}

// SetupBarriers: a row of barriers across the track at a point -- the gap lanes picked (GetGapLocations over
// 2 * side + 1 lanes), the centre barrier placed unless it is a gap, then pairs 5 m apart either side along the
// location's track up vector (lanes 2k - 1 and 2k) each sent, unless a gap, as a barrier launch (the weapon type,
// no owner) to the network (the message factory and sender of the network manager).
void Race_GameTypePursuit::SetupBarriers(SlSimdMath::SlVector4& point, NavRacingLineLocation& location)
{
	SlSimdMath::SlVector4 crossSection;
	SlSimdMath::SlVector4 dir;
	SlSimdMath::SlVector4 up;
	location.GetTrackUp(&crossSection);
	location.GetTrackDir(&dir);
	location.GetTrackSide(&up);
	const int sides = static_cast<int>(location.GetTrackWidth());
	const unsigned int lanes = static_cast<unsigned int>(sides * 2 + 1);
	unsigned int gaps[33];
	GetGapLocations(location, gaps, lanes);
	if (!ListContains(gaps, 0, lanes))
	{
		TriggerBarrierEX(point);
	}
	const SlSimdMath::SlVector4& centre = point;
	const SlSimdMath::SlVector4& u = up;
	unsigned int lane = 2;
	for (int step = 1; step <= sides; ++step, lane += 2)
	{
		const float distance = static_cast<float>(step) * 5.0f;
		SlSimdMath::SlVector4 left;
		SlSimdMath::SlVector4 right;
		for (int i = 0; i < 4; ++i)
		{
			left[i] = centre[i] + distance * u[i];
			right[i] = centre[i] - distance * u[i];
		}
		if (!ListContains(gaps, lane - 1, lanes))
		{
			TriggerBarrierEX(left);
		}
		if (!ListContains(gaps, lane, lanes))
		{
			TriggerBarrierEX(right);
		}
	}
}

void Race_GameTypePursuit::TriggerBarrierWave(float)
{
	NavRacingLineLocation location;
	float along;
	m_vehicle.GetPointDownRacingLine(g_Pursuit_BarrierDistance, &location, &along, 0, 0);
	location.m_across = 0.5f;
	SlSimdMath::SlVector4 point;
	point = SlSimdMath::SlVec(location.LocalToWorldSurface()->m_position);
	if (location.m_pLine != 0)
	{
		SetupBarriers(point, location);
	}
}

void Barrier_Gate::SetObjectMatrix(SlSimdMath::SlMatrix4& matrix)
{
	m_matrix.row[0] = matrix.row[0];
	m_matrix.row[1] = matrix.row[1];
	m_matrix.row[2] = matrix.row[2];
	m_matrix.row[3] = matrix.row[3];
	SeInstanceTransformNode* const node = m_pNode.Get();
	if (node == 0)
	{
		return;
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	node->m_local.row[0] = matrix.row[0];
	node->m_local.row[1] = matrix.row[1];
	node->m_local.row[2] = matrix.row[2];
	node->m_local.row[3] = matrix.row[3];
}

// ReleaseBarrier: a barrier slot (0x2A0 bytes each) released -- marked free, its gate node hidden (flag 1), marked dirty,
// its transform flag 4 set and its position put back to the origin, its second node hidden, its live byte cleared and both
// node pointers dropped.
void Race_GameTypePursuit::ReleaseBarrier(int index)
{
	Barrier_Gate& gate = m_gates[index];
	SeInstanceTransformNode* const node = gate.m_pNode.Get();
	gate.m_state = PoolObjectState_Free;
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		SeInstanceTransformNode* const shown = gate.m_pNode.Get();
		const SlSimdMath::SlVec origin(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
		shown->SignalDirty();
		shown->m_bLocalChanged = 1;
		origin.Store(shown->m_local.row[3]);
	}
	TriggerPhantomInstanceNode* const second = gate.m_pCollisionNode.Get();
	if (second != 0)
	{
		second->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	gate.m_hasNode = 0;
	gate.m_pNode = static_cast<SeInstanceTransformNode*>(0);
	gate.m_pCollisionNode = static_cast<TriggerPhantomInstanceNode*>(0);
}

// The gates of the pool: each an instance of the barrier entity under the track with its three
// animations, a sound, the barrier colour and the trigger phantom (whose size the barrier tweaks
// follow), and hidden until it is used.
void Race_GameTypePursuit::CreateBarrierObjects()
{
	SeDefinitionNode* entity;
	{
		const SePtr<SeDefinitionNode> found =
			SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/barrier_entity.mb:se_entity_root_barrier.model");
		entity = found.Get();
	}
	if (entity == 0 || RaceHandler::m_pTrack == 0)
	{
		return;
	}
	SeGraphNode* const root = static_cast<SeGraphNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
	if (root == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < 64; ++i)
	{
		Barrier_Gate& gate = m_gates[i];
		static const unsigned int hash = SlStringIdHash<79>::Calc("assets/default/gamemodes/scenes/barrier_entity.mb:se_entity_root_barrier.model", kFnvOffsetBasis);
		gate.m_animation.Instance(hash, root);
		gate.m_pEffectNode = gate.m_animation.m_pRoot.Get();
		gate.m_animation.AddAnimation(g_WeaponOnAnimHash_5, 0);
		gate.m_animation.AddAnimation(g_WeaponIdleAnimHash_5, 0);
		gate.m_animation.AddAnimation(g_WeaponOffAnimHash_4, 0);
		gate.m_animation.m_options = GameEffectAnimation::kOption_KeepAlive;
		if (gate.m_pEffectNode.Get() != 0 && gate.m_pAudio.Get() == 0)
		{
			SeAudio_Wwise_Event_DefinitionNode* const definition = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
			definition->m_environmental = 1;
			definition->m_simultaneousPlay = 1;
			gate.m_pAudio = SePtr<SeAudio_Wwise_Event_InstanceNode >(static_cast<SeAudio_Wwise_Event_InstanceNode*>(
				definition->Instance(0, static_cast<SeInstanceNode*>(gate.m_pEffectNode.Get()), 1).Get()));
			gate.m_pAudio->OnUpdate();
		}
		SePtr<SeGraphNode> entityNode(gate.m_animation.m_pRoot);
		if (entityNode.Get() != 0)
		{
			SeInstanceEntityNode::SetColourMul(entityNode, *reinterpret_cast<const SlColourfRGBA*>(&g_Pursuit_BarrierColour), 1, 1);
		}
		TriggerPhantomDefinitionNode* phantom;
		{
			const SePtr<SeDefinitionNode> found =
				static_cast<SeManagerBase*>(TriggerPhantomManager::ms_pSE_RTTI_SINGLETON)->FindDefinition(SlStringIdHash<22>::Calc("BarrierTriggerPhantom", kFnvOffsetBasis));
			phantom = static_cast<TriggerPhantomDefinitionNode*>(found.Get());
		}
		BarrierWidth = phantom->m_widthRadius * 2.0f;
		g_Pursuit_BarrierHeight = phantom->m_height * 2.0f;
		{
			SePtr<SeInstanceNode> instance(phantom->Instance(0, static_cast<SeInstanceNode*>(gate.m_pEffectNode.Get()), 0));
			const SePtr<TriggerPhantomInstanceNode> held(static_cast<TriggerPhantomInstanceNode*>(instance.Get()));
			gate.m_node218 = held;
		}
		SeNodeBase* const shown = gate.m_pEffectNode.Get();
		if (shown != 0)
		{
			shown->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		gate.m_state = PoolObjectState_Free;
	}
}

// A racer drove into a barrier while the tank lives: the barrier goes, and unless the racer is
// still immune it is hit (a shield takes the hit instead).
void Race_GameTypePursuit::BarrierCollision(int racerIndex, int index)
{
	if (m_vehicle.m_deathState == 0 && static_cast<unsigned int>(index) < 0x40 && index >= 0)
	{
		Barrier_Gate& gate = m_gates[index];
		const SePtr<SeInstanceTransformNode> node(gate.m_pNode);
		if (node.Get() != 0 && gate.m_hasNode != 0)
		{
			SlSimdMath::SlMatrix4 transform;
			SlSimdMath::CopyMatrix(transform, gate.m_pNode->m_local);
			InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_IMPACT_01"), transform, &g_Pursuit_BarrierColour.X());
			if (gate.m_pAudio != 0)
			{
				gate.m_pAudio->PostEvent("Play_BlocksDestroyed", 1);
			}
			ReleaseBarrier(index);
			Racer* const racer = RaceHandler::GetCar(racerIndex);
			PursuitRacerRecord& record = m_racerRecords[racerIndex];
			if (!(record.m_timer > 0.0f))
			{
				if ((racer->m_statusController.m_activeStatusMask & 8) == 0)
				{
					record.m_timer = 2.0f;
					m_racerHealth[racerIndex] -= sDamage_Barrier;
					if (m_racerHealth[racerIndex] < 0)
					{
						m_racerHealth[racerIndex] = 0;
					}
					SlowdownSeverity severity;
					if (m_racerHealth[racerIndex] == 0)
					{
						severity.m_value = SlowdownSeverity::kSeverity_Heavy;
					}
					else
					{
						severity.m_value = SlowdownSeverity::kSeverity_Medium;
					}
					WeaponObject::ApplyFullWeaponEffect(racer, ::status_SpinOut, severity);
					SlowdownSeverity slowdown;
					slowdown.m_value = GetWeaponSlowdownLevel(RoundInfo::pursuitAttack_Barrier);
					ApplyRacerSlowdown(static_cast<unsigned int>(racerIndex), slowdown);
					racer->m_pursuitHit = 1;
				}
				else
				{
					RaceHandler::m_pWorld->m_pWeaponManager->ShieldHitNonWeapon(racer, gate.m_matrix.row[3]);
				}
			}
		}
	}
}

void Race_GameTypePursuit::BarrierCollisionWeapon(int, int index)
{
	if (static_cast<unsigned int>(index) < 0x40 && index >= 0)
	{
		Barrier_Gate& gate = m_gates[index];
		const SePtr<SeInstanceTransformNode> node(gate.m_pNode);
		if (node.Get() != 0 && gate.m_hasNode != 0)
		{
			SlSimdMath::SlMatrix4 transform;
			SlSimdMath::CopyMatrix(transform, gate.m_pNode->m_local);
			InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_IMPACT_01"), transform, &g_Pursuit_BarrierColour.X());
			if (gate.m_pAudio != 0)
			{
				gate.m_pAudio->PostEvent("Play_BlocksDestroyed", 1);
			}
			ReleaseBarrier(index);
		}
	}
}

// AgeBarrier (racing, situation 4): an active barrier (0x2A0 bytes each: its sound, its scaled node, its shown node, its
// matrix, active, the race time it went up and its life) is shown and keeps its matrix, its first three rows scaled down to
// nothing over its last second; once its life is over (at once when the mode asks) it lands ("Play_Block_Land") and is
// released.
void Race_GameTypePursuit::AgeBarrier(unsigned int index)
{
	using namespace SlSimdMath;
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		return;
	}
	Barrier_Gate& gate = m_gates[index];
	if (gate.m_hasNode == 0)
	{
		return;
	}
	SeNodeBase* const shown = gate.m_pCollisionNode.Get();
	shown->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	float elapsed = RaceHandler::m_RaceTime.m_fTime - gate.m_spawnTime;
	float scale = 1.0f;
	if (!(elapsed < 1.0f) && gate.m_life - elapsed < 1.0f)
	{
		scale = fabsf(elapsed - gate.m_life);
	}
	gate.m_pNode.Get()->SignalDirty();
	gate.m_pNode.Get()->m_bLocalChanged = 1;
	MultiplyN(SlMatN(SlSimdMath::SlVec(scale, 0.0f, 0.0f, 0.0f), SlSimdMath::SlVec(0.0f, scale, 0.0f, 0.0f), SlSimdMath::SlVec(0.0f, 0.0f, scale, 0.0f), SlVec(cWAxis)),
		gate.m_matrix).Store(gate.m_pNode.Get()->m_local);
	if (m_vehicle.m_deathState != 0)
	{
		elapsed = gate.m_life + 1.0f;
	}
	if (gate.m_life < elapsed)
	{
		SeAudio_Wwise_Event_InstanceNode* const sound = gate.m_pAudio.Get();
		if (sound != 0)
		{
			sound->PostEvent("Play_Block_Land", 1);
		}
		ReleaseBarrier(static_cast<int>(index));
	}
}

// each barrier gate ages, is checked against the racers' weapons and animates
void Race_GameTypePursuit::UpdateBarriers(float dt)
{
	if (static_cast<unsigned char>(m_gameOverSent) != 0 || m_tankStarted == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < kNumGates; ++i)
	{
		Barrier_Gate* const gate = &m_gates[i];
		AgeBarrier(i);
		CheckBarrierHitByWeapon(gate);
		if (gate != 0 && gate->m_hasNode != 0)
		{
			gate->m_animation.Update(dt);
		}
	}
}

// InstanceBarrier: the first free gate (free state 1, taken: 2) goes up where the track meets the
// position, its rows the side, up and axis given: its effect node becomes its shown node (placed
// at the gate's matrix), its collision node becomes a trigger phantom ("barriertriggerphantom")
// raised to half the barrier height, both shown (the phantom active, flagged 8); its animation
// restarts, the spawn particles and sound play, and it takes the next instance id, the hits
// left, the race time and a life of the barrier life give or take two seconds.
void Race_GameTypePursuit::InstanceBarrier(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& side,
	SlSimdMath::SlVector4& up, SlSimdMath::SlVector4& axis)
{
	using namespace SlSimdMath;
	for (unsigned int i = 0; i < 64; ++i)
	{
		if (m_gates[i].m_state != PoolObjectState_Free)
		{
			continue;
		}
		m_gates[i].m_state = PoolObjectState_InUse;
		const int index = static_cast<int>(i);
		if (index >= 0)
		{
			SlMatrix4 identity;
			SlMat::Identity().Store(identity);
			SlMatrix4 transform;
			Multiply(identity, SlMat(SlVec(side), SlVec(up), SlVec(axis), SlVec(GetTrackIntersect(position, side, up, axis).r3))).Store(transform);
			m_gates[index].m_pNode = m_gates[index].m_pEffectNode;
			m_gates[index].SetObjectMatrix(transform);
			SeInstanceTransformNode* const node = m_gates[index].m_pNode.Get();
			if (node != 0)
			{
				node->SignalDirty();
				node->m_bLocalChanged = 1;
				node->m_local.row[0] = transform.row[0];
				node->m_local.row[1] = transform.row[1];
				node->m_local.row[2] = transform.row[2];
				node->m_local.row[3] = transform.row[3];
			}
			m_gates[index].m_inUse = 1;
			m_gates[index].AddCollisionNode(static_cast<SeInstanceTransformNode*>(m_gates[index].m_node218.Get()), static_cast<unsigned int>(index),
				SlStringIdHash<22>::Calc("barriertriggerphantom", kFnvOffsetBasis), ::kRaceEvent_BarrierHit, 0);
			m_gates[index].m_pCollisionNode = m_gates[index].m_node218;
			const float height = g_Pursuit_BarrierHeight * 0.5f;
			const SlVec raised(0.0f, height, 0.0f, 1.0f);
			TriggerPhantomInstanceNode* const phantom = m_gates[index].m_pCollisionNode.Get();
			phantom->SignalDirty();
			phantom->m_bLocalChanged = 1;
			raised.Store(phantom->m_local.row[3]);
			SeNodeBase* const shown = m_gates[index].m_pNode.Get();
			shown->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			SeNodeBase* const collision = m_gates[index].m_pCollisionNode.Get();
			collision->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			SeNodeBase* const active = m_gates[index].m_pCollisionNode.Get();
			active->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			m_gates[index].m_pCollisionNode.Get()->m_flags |= 8;
			m_gates[index].m_animation.StopAnimation();
			m_gates[index].m_animation.PlayAnimation(0, false);
			m_gates[index].m_animation.PlayAnimation(1, true);
			InstanceParticles(const_cast<char*>("SeDefinitionParticleSystem_PURSUIT_WEAPON_SPAWN_01"), m_gates[index].m_matrix, &g_Pursuit_BarrierColour.X());
			SeAudio_Wwise_Event_InstanceNode* const sound = m_gates[index].m_pAudio.Get();
			if (sound != 0)
			{
				sound->PostEvent("Play_wBarriers", 1);
			}
			m_gates[index].m_instanceId = m_barrierSpawnCount;
			m_gates[index].m_hits = BarrierHits;
			m_gates[index].m_spawnTime = RaceHandler::m_RaceTime.m_fTime;
			const float jitter = m_random.genrand_f32(-2.0f, 2.0f);
			m_gates[index].m_life = jitter + g_Pursuit_BarrierLife;
			++m_barrierSpawnCount;
			AgeBarrier(static_cast<unsigned int>(index));
		}
		return;
	}
}

// Every gate goes back to the pool and lets go of its nodes.
void Race_GameTypePursuit::ResetBarriers()
{
	for (int i = 0; i < 64; ++i)
	{
		ReleaseBarrier(i);
	}
}

void Race_GameTypePursuit::TriggerBarrier(WeaponLaunchProperties* props)
{
	using namespace SlSimdMath;
	SlVector4 position = props->m_position;
	const unsigned int nearest = static_cast<unsigned int>(m_vehicle.m_location.m_pLine->GetNearestSeg(position));
	const Siff::NavData::NavRacingLineSeg* const segment = m_vehicle.m_location.m_pLine->GetSegment(nearest);
	SlVector4 axis = segment->m_pLink->m_direction;
	const Siff::NavData::NavWaypointLink* const link = segment->m_pLink;
	const SlVector4& across = link->m_pFrom->m_side;
	SlVector4 side = Cross3(SlVec(across), SlVec(link->m_direction));
	SlVector4 up = Normalise3(Cross3(SlVec(axis), SlVec(side)));
	InstanceBarrier(position, side, up, axis);
}
