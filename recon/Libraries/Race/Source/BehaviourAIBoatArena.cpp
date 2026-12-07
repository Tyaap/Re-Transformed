#include "Libraries/Race/Source/BehaviourAIBoatArena.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Navigation/Game/Source/NavPath.h"

#include "Libraries/Navigation/Game/Source/NavAStar.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

namespace
{
	const float kStuckTime = 2.0f;
	const float kReverseTime = 4.0f;

	const float kPassFraction = 0.86f;

	// s_NavPath: the navigation path: a function of the original's (name guessed), as in BehaviourAICarArena.
	// kept: a function of the original (see below)
	NavigablePathInstance& ArenaPath()
	{
		return NavigablePathInstance::s_NavPath;
	}
}

void BehaviourAIBoatArena::UpdateSteering()
{
	BehaviourAIBoatBase::UpdateSteering();
}

void BehaviourAIBoatArena::OnMsg(Message*)
{
}

// 0x00837860 folded on PC with BehaviourAIBoatTrack::OnUpdate
void BehaviourAIBoatArena::OnUpdate()
{
	this->::BehaviourAIBoatBase::OnUpdate();
}

void BehaviourAIBoatArena::OnEnter()
{
	BehaviourAIBoatBase::OnEnter();
	m_replanTimer = 0.0f;
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->m_targetSet != 0)
	{
		return;
	}
	unsigned int target = RaceHandler::GetBestHumanRacer();
	if (target == 0xFFFFFFFF)
	{
		target = RaceHandler::GetBestAIRacer();
		if (target == 0xFFFFFFFF)
		{
			Racer* const self = m_pRacer;
			self->m_targetKind = ArenaTarget_None;
			self->m_targetSet = 1;
			self->m_targetChanged = 1;
			return;
		}
	}
	Racer* const self = m_pRacer;
	self->m_targetKind = ArenaTarget_Racer;
	self->m_targetRacer = target;
	self->m_targetSet = 1;
	self->m_targetChanged = 1;
}

void BehaviourAIBoatArena::AdjustSpeedForTarget(float& throttle, float& brake)
{
	float braking;
	if (m_steerState == kSteer_None)
	{
		const BoatPhysics* const body = static_cast<const BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody);
		if (0.0f < body->m_speed)
		{
			throttle = 0.0f;
			braking = 1.0f;
		}
		else
		{
			throttle = 1.0f;
			braking = 0.0f;
		}
		brake = braking;
		return;
	}
	SlBody* const body = m_pRacer->m_models[::eVehicleType_Boat].m_pBody;
	using namespace SlSimdMath;
	const SlVec up = SlVec(body->m_worldTransform.row[1]);
	const SlVec c = Cross3(up, SlVec(m_targetPoint) - body->m_worldTransform.row[3]);
	const SlVec e = SlVec::Zero() - Cross3(up, c);
	const float sideways = fabsf(Dot3(Normalise3(e), SlVec(body->m_worldTransform.row[0])).X());
	float factor = 1.0f;
	if (1.0f > sideways)
	{
		factor = (1.0f - sideways) * 39.0f + 1.0f;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (!(factor > 0.1f) || m_reverseTimer != 0.0f || body->BodyPracticallyStill() == 0)
	{
		m_stuckTimer = 0.0f;
	}
	else
	{
		m_stuckTimer = dt + m_stuckTimer;
		if (m_stuckTimer > kStuckTime)
		{
			m_reverseTimer = kReverseTime;
			m_stuckTimer = 0.0f;
		}
	}
	if (0.0f < m_reverseTimer)
	{
		m_reverseTimer = m_reverseTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_reverseTimer < 0.0f)
		{
			m_reverseTimer = 0.0f;
		}
	}
	throttle = 1.0f;
	brake = 0.0f;
}

void BehaviourAIBoatArena::UpdateControls()
{
	float brake = 0.0f;
	UpdateSteeringTarget();  // the target update (slot 19)
	UpdateSteering();
	AdjustSpeedForTarget(m_throttle, brake);
	m_pRacer->HandleInputBrake(brake);
	m_pRacer->HandleInputReverse(brake);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	m_pRacer->HandleInputSteer(m_steer, 0);
	m_pRacer->HandleInputGear(0);
	m_pRacer->HandleInputAccel(m_throttle);
}

// Whether the boat is further along the path's first leg than the given distance.
bool BehaviourAIBoatArena::SkipPassedNode(float fraction)
{
	if (NavigablePathInstance::s_NavPath.m_pPath == 0 || m_pathIndex + 1 >= m_path.GetSize())
	{
		return false;
	}
	const unsigned int next = m_path[m_pathIndex + 1];
	using namespace SlSimdMath;
	const SlVec position(m_pRacer->m_models[::eVehicleType_Boat].m_pBody->m_worldTransform.row[3]);
	const SlVec from(ArenaPath().GetNodePos(m_path[m_pathIndex]));
	const SlVec to(ArenaPath().GetNodePos(next));
	return Dot3(position - from, to - from).X() > fraction;
}

// The behaviour is reset as it goes; the path's storage goes with the member.
BehaviourAIBoatArena::~BehaviourAIBoatArena()
{
	Reset();
}

// No path, no target, the timers at zero.
BehaviourAIBoatArena::BehaviourAIBoatArena()
{
	BehaviourBase::Reset();
	m_path.m_count = 0;
	m_replanTimer = 0.0f;
	m_stuckTimer = 0.0f;
	m_pathIndex = 0;
	m_reverseTimer = 0.0f;
	m_steerState = kSteer_None;
}

void BehaviourAIBoatArena::UpdateSteeringTarget()
{
	using namespace SlSimdMath;
	SlVector4 position = m_pRacer->GetPhysPosition();
	Racer* racer = m_pRacer;
	bool replan = false;
	if (racer->m_targetChanged != 0)
	{
		racer->m_targetChanged = 0;
		racer = m_pRacer;
		switch (racer->m_targetKind)
		{
		case ArenaTarget_Point:
		case ArenaTarget_Racer:
			m_replanTimer = 0.0f;
			m_steerState = kSteer_NewTarget;
			// falls through
		case ArenaTarget_None:
			m_steerState = kSteer_None;
			break;
		}
	}
	switch (racer->m_targetKind)
	{
	case ArenaTarget_Point:
	case ArenaTarget_Racer:
	{
		const float left = m_replanTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_replanTimer = left;
		replan = left != 0.0f;
		m_replanTimer = 1.0f;
		break;
	}
	}
	SlVector4 target;
	if (racer->m_targetKind == ArenaTarget_Racer)
	{
		const int index = static_cast<int>(racer->m_targetRacer);
		Racer* const other = (RaceHandler::m_ppCar == 0 || index < 0 || RaceHandler::m_iNumCarsInRace <= index) ? 0 : RaceHandler::m_ppCar[index];
		target = SlVec(other->GetPhysPosition());
	}
	else if (racer->m_targetKind == ArenaTarget_Point)
	{
		target = SlVec(racer->m_targetPoint);
	}
	if (replan)
	{
		if (NavigablePathInstance::s_NavPath.m_pPath == 0)
		{
			m_targetPoint = target;
			m_steerState = kSteer_Direct;
		}
		else
		{
			const unsigned int from = ArenaPath().GetNearestNode(position, 3);
			const unsigned int to = ArenaPath().GetNearestNode(target, 0xFFFFFFFF);
			m_path.DestroyAll();
			if (from != 0 && to != 0)
			{
				AStar::GeneratePath(from, to, ArenaPath(), m_path, 0xFFFFFFFF, &AStar::GetCostDefault);
				m_pathIndex = 0;
				m_steerState = kSteer_Path;
				if (m_path.GetSize() == 0)
				{
					m_steerState = kSteer_Direct;
				}
				else if (SkipPassedNode(kPassFraction))
				{
					m_pathIndex += 1;
				}
				for (unsigned int i = 0; i < m_path.GetSize(); ++i)
				{
					const NavPathNodeInstanceNode* const node = ArenaPath().GetNode(m_path[i]);
					SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\BehaviourAIBoatArena.cpp", 0x109);
					const char* name = node->GetName();
					SlDebugPrintf(SlDebugLevel_Info, "Path Planned : Point %d = %s\n", i, name);
				}
			}
			else
			{
				m_steerState = kSteer_Direct;
			}
		}
	}
	switch (m_steerState)
	{
	case kSteer_Path:
	{
		if (m_path.GetSize() == 0)
		{
			return;
		}
		unsigned int node = m_path[m_pathIndex];
		SlVector4 nodePosition = ArenaPath().GetNodePos(node);
		float radius = ArenaPath().GetNodeRadius(node);
		m_targetPoint = nodePosition;
		SlVec offset = SlVec(nodePosition) - SlVec(position);
		float distance = Sqrt(LengthSq3(offset)).X() - radius;
		m_nodeDistance = distance;
		if (distance < 0.0f)
		{
			m_pathIndex += 1;
			if (m_pathIndex < m_path.GetSize())
			{
				node = m_path[m_pathIndex];
				nodePosition = SlVec(ArenaPath().GetNodePos(node));
				m_targetPoint = nodePosition;
				radius = ArenaPath().GetNodeRadius(node);
				offset = SlVec(nodePosition) - SlVec(position);
				m_nodeDistance = Sqrt(LengthSq3(offset)).X() - radius;
			}
			else
			{
				m_path.DestroyAll();
				m_steer = 0.0f;
				m_pathIndex = 0;
				m_steerState = kSteer_Direct;
				m_targetPoint = target;
			}
		}
		if (m_pathIndex < m_path.GetSize() - 1
			|| !TargetInView(position, nodePosition, target, kPassFraction))
		{
			return;
		}
		m_steerState = kSteer_Direct;
	}
		// falls through: the path done, the target itself next
	case kSteer_Direct:
		m_targetPoint = target;
		break;
	}
}
