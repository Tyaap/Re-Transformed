#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Race_GameTypeTrackBase.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "RacePosition.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoEngine/Sdk/SePostFx/Common/SlLensFlareState.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeAudio_Wwise_Event_InstanceNode;

int Race_GameTypeTrackBase::GetLeaderCurrentLap()
{
	const int leader = RaceHandler::m_pRacePositions->m_racer;
	if (RaceHandler::m_ppCar != 0 && leader >= 0 && leader < RaceHandler::m_iNumCarsInRace)
	{
		const Racer* const car = RaceHandler::m_ppCar[leader];
		if (car != 0)
		{
			return car->m_pRacerStats->m_currentLap;
		}
	}
	return 0;
}

// GetTrackBeyondRacer: the racing line location the given distance ahead of a racer (from its
// line tracker), lifted half a metre (the location's across), and its world position on
// the track surface; false when there is no such racer. (stdcall in this build, ret 0x10.)

bool Race_GameTypeTrackBase::GetTrackBeyondRacer(unsigned int racerIndex, float distance, NavRacingLineLocation& location, SlSimdMath::SlVector4& position)
{
	if (RaceHandler::m_ppCar == 0 || static_cast<int>(racerIndex) < 0 || static_cast<int>(racerIndex) >= RaceHandler::m_iNumCarsInRace)
	{
		return false;
	}
	Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0)
	{
		return false;
	}
	NavRacingLineTracker* const tracker = &racer->m_lineTracker;
	if (tracker == 0)
	{
		return false;
	}
	float along;
	tracker->GetPointDownRacingLine(distance, &location, &along, 0, 0);
	location.m_across = 0.5f;
	position = location.LocalToWorldSurface()->m_position;
	return true;
}
// The racer that set off a trigger is the first racer in its hit mask (-1 without a trigger).

int Race_GameTypeTrackBase::GetRacerLaunchedWeapon(TriggerPhantomInstanceNode* trigger)
{
	if (trigger == 0)
	{
		return -1;
	}
	return trigger->GetFirstRacerIndexInHitMask();
}

// IsPlayerBoosting: whether the racer of an index is boosting (IsBoosting 1).
bool Race_GameTypeTrackBase::IsPlayerBoosting(unsigned int index)
{
	if (RaceHandler::m_ppCar != 0 && static_cast<int>(index) >= 0 && static_cast<int>(index) < RaceHandler::m_iNumCarsInRace)
	{
		Racer* const racer = RaceHandler::m_ppCar[index];
		if (racer != 0)
		{
			return racer->IsBoosting() == 1;
		}
	}
	return false;
}

SlSimdMath::SlMatrix4A Race_GameTypeTrackBase::GetTrackIntersect(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& row0, SlSimdMath::SlVector4& row1, SlSimdMath::SlVector4& row2)
{
	using namespace SlSimdMath;
	SlMatrix4A result;
	SlVector4 at(position);
	at.W() = 1.0f;
	const SlVector4 axis0(row0);
	const SlVector4 axis1(row1);
	const SlVector4 axis2(row2);
	SlMat::Identity().Store(result);
	result.r0 = axis0;
	result.r1 = axis1;
	result.r2 = axis2;
	result.r3 = at;
	SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	SlCollisionRay ray;
	physics->m_world.Add(&ray);
	const SlVector4 start(SlVec::Splat(4.0f) * SlVec(axis1) + SlVec(at));
	const SlVector4 direction((SlVec::Zero() - SlVec(axis1)) * SlVec::Splat(20.0f));
	if (ray.RayCast(start, direction, CollisionTypes_World, 0, 1, 0.0f, 1) != 0)
	{
		const SlVec normal = ClearW(SlVec(ray.m_pResults->m_normal));
		const SlVec across = Cross3(normal, SlVec(axis2));
		const SlVec along = Cross3(across, normal);
		Normalise3(across).Store(result.r0);
		normal.Store(result.r1);
		Normalise3(along).Store(result.r2);
		at = SlVec(ray.m_pResults->m_point);
	}
	WaterSurfaceProperties water(1);
	SlVec placed = SlVec(at);
	if (Racer::GetWaterProperties3(at, water) != 0)
	{
		placed = SetY(placed, SlVec(water.m_surface));
	}
	at = SetW(placed, SlVec(::g_SlVector4_One));
	result.r3 = at;
	physics->m_world.Remove(&ray);
	return result;
}

Race_GameTypeTrackBase::Race_GameTypeTrackBase()
{
	m_addFinishers = 1;
	m_winCompletesRace = 1;
}

// The trigger phantom under the object's node, from the phantom definition with this hash, and every
// phantom directly under that: the owner's id, the message it sends and its index; Trigger_Weapon on each.

void GameTypeRace_Trigger::SetupPhantom(int id, unsigned int definition, unsigned int message, int numActivations, unsigned int link)
{
	SeDefinitionNode* const found = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindDefinition(definition).Get();
	if (found == 0)
	{
		return;
	}
	m_phantom = SePtr<TriggerPhantomInstanceNode >(static_cast<TriggerPhantomInstanceNode*>(found->Instance(0, m_node.Get(), 1).Get()));
	TriggerPhantomInstanceNode* const phantom = m_phantom.Get();
	if (phantom == 0)
	{
		return;
	}
	m_visible = 1;
	phantom->m_messageHashes[0] = message;
	phantom->m_linkUids[0] = id;
	phantom->m_linkUids[1] = link;
	phantom->m_flags |= TriggerPhantomInstanceNode::kFlag_Weapon;
	phantom->m_numActivations = numActivations;
	for (SePtr<SeGraphNode > at = phantom->m_pFirstChild; at.Get() != 0; at = at->m_pNextSibling)
	{
		if (at->DerivesFrom(TriggerPhantomInstanceNode::m_SE_RTTI) != 0)
		{
			TriggerPhantomInstanceNode* const child = static_cast<TriggerPhantomInstanceNode*>(at.Get());
			child->m_messageHashes[0] = message;
			child->m_linkUids[0] = id;
			child->m_linkUids[1] = link;
			child->m_numActivations = numActivations;
			child->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
			child->m_flags |= 8;
		}
	}
}

// A pool entry starts with no nodes and in use.
PoolObjectEntry::PoolObjectEntry()
{
	m_pEffectNode = 0;
	m_node218 = 0;
	m_pAudio = 0;
	m_state = PoolObjectState_None;
	m_unknown224 = 0;
}

// A pool entry drops its nodes as it goes; the trigger built on it drops all of them first.
PoolObjectEntry::~PoolObjectEntry()
{
	m_pEffectNode = static_cast<SeInstanceTransformNode*>(0);
	m_node218 = static_cast<TriggerPhantomInstanceNode*>(0);
}

// A trigger starts with no object or phantom node, no time left, hidden and not pooled, and no audio.

GameTypeRace_Trigger::GameTypeRace_Trigger()
{
	m_node = 0;
	m_phantom = 0;
	m_timeLeft = 0.0f;
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(m_strength);
	m_visible = 0;
	m_unknown373 = 0;
	m_poolDelay = 0;
	m_unknown372 = 0;
	m_unknown371 = 0;
	m_playState = 0;
	m_unknown37C = 0;
	m_target = 0;
	m_pAudio = 0;
}

void Race_GameTypeTrackBase::ModeUpdate(float)
{
}

// 0x00763360 folded into Race_GameTypeFree::UpdateCurrentPositions on PC (identical code)
void Race_GameTypeTrackBase::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions != 0)
	{
		const int count = RaceHandler::m_iNumActiveRacers;
		for (int i = 0; i < count; ++i)
		{
			positions[i].m_key = RaceHandler::GetCar(i)->m_pRacerStats->GetCurrentTrackDistance(1);
			positions[i].m_racer = i;
		}
		Race_GameTypeBase::UpdateCurrentPositions(positions);
	}
}

GameTypeRace_Trigger::~GameTypeRace_Trigger()
{
	m_node = static_cast<SeInstanceTransformNode*>(0);
	m_phantom = static_cast<TriggerPhantomInstanceNode*>(0);
	m_pEffectNode = static_cast<SeInstanceTransformNode*>(0);
	m_node218 = static_cast<TriggerPhantomInstanceNode*>(0);
	m_pAudio = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
}
