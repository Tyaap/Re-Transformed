#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SeCore/Common/SeClockManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "BehaviourAICarArena.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Navigation/Game/Source/NavPath.h"

#include "Libraries/Navigation/Game/Source/NavAStar.h"
#include "BehaviourAICarBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

namespace
{
	const float kCarPassFraction = 0.86f;
}

// The pedals for a speed: flat out below it, full brake above it. In the automatic reverse gear
// the speed counts as negative.

void BehaviourAICarArena::SetPedalsForSpeed(float targetSpeed, float& throttle, float& brake)
{
	float speed = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_speed;
	if (static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pDriveLine->m_automatic != 0 &&
		static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pDriveLine->m_pGearbox->m_gear == 0)
	{
		speed = -speed;
	}
	if (targetSpeed < speed)
	{
		throttle = 0.0f;
		brake = 1.0f;
	}
	else
	{
		throttle = 1.0f;
		brake = 0.0f;
	}
}

// whether point lies ahead of from in the direction of target (the projection beyond the threshold)
bool BehaviourAIBase::TargetInView(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& from,
	const SlSimdMath::SlVector4& target, float threshold)
{
	using namespace SlSimdMath;
	return Dot3(SlVec(target) - SlVec(from), SlVec(point) - SlVec(from)).X() > threshold;
}

namespace
{
	// the navigation path: a function of the original's (name guessed): UpdateSteeringTarget
	// calls GetNearestNode / GetNodePos / GetNodeRadius through the vtable; on s_NavPath itself they bind directly
	// kept: a function of the original (see below)
	NavigablePathInstance& CarArenaPath()
	{
		return NavigablePathInstance::s_NavPath;
	}
}

// 0x00837940: forwards to BehaviourAICarBase::UpdateSteering (0x0083A270)
void BehaviourAICarArena::UpdateSteering()
{
	this->::BehaviourAICarBase::UpdateSteering();
}

void BehaviourAICarArena::OnMsg(Message*)
{
}

void BehaviourAICarArena::OnEnter()
{
	BehaviourAICarBase::OnEnter();
	m_replanTimer = 0.0f;
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->m_targetSet != 0)
	{
		return;
	}
	int best = RaceHandler::GetBestHumanRacer();
	if (best == -1)
	{
		best = RaceHandler::GetBestAIRacer();
		if (best == -1)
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
	self->m_targetRacer = best;
	self->m_targetSet = 1;
	self->m_targetChanged = 1;
}

// The speed to drive at: the top speed with the target straight ahead, walking pace with it to the
// side. Without a target the car stops. A car that stands still for two seconds while it wants to
// move reverses (speed x -100) for four.
void BehaviourAICarArena::AdjustSpeedForTarget(float& throttle, float& brake)
{
	CarPhysics* const car = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
	const float maxSpeed = car->GetSpeedMaxMps();
	float speed;
	if (m_steerState == kSteer_None)
	{
		speed = 0.0f;
	}
	else
	{
		using namespace SlSimdMath;
		const SlVec up = SlVec(car->m_worldTransform.row[1]);
		const SlVec c = Cross3(up, SlVec(m_targetPoint) - car->m_worldTransform.row[3]);
		const SlVec e = SlVec::Zero() - Cross3(up, c);
		const float sideways = fabsf(Dot3(Normalise3(e), SlVec(car->m_worldTransform.row[0])).X());
		speed = 1.0f;
		if (sideways < 1.0f)
		{
			speed = (maxSpeed - 1.0f) * (1.0f - sideways) + 1.0f;
		}
		if (!(speed > 0.1f) || m_reverseTimer != 0.0f || car->GetCarPracticallyStill(0) == 0)
		{
			m_stuckTimer = 0.0f;
		}
		else
		{
			m_stuckTimer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_stuckTimer;
			if (m_stuckTimer > 2.0f)
			{
				m_reverseTimer = 4.0f;
				m_stuckTimer = 0.0f;
			}
		}
		if (m_reverseTimer > 0.0f)
		{
			m_reverseTimer = m_reverseTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			if (m_reverseTimer < 0.0f)
			{
				m_reverseTimer = 0.0f;
			}
			else
			{
				speed = speed * -100.0f;
			}
		}
	}
	SetPedalsForSpeed(speed, throttle, brake);
}

// UpdateControls: the target and the steering are worked out, the speed is adjusted for the target
// (accelerator, brake) and the racer driven with them and the steering, no hand brake or clutch,
// automatic gears.

void BehaviourAICarArena::UpdateControls()
{
	float brake = 0.0f;
	UpdateSteeringTarget();
	UpdateSteering();
	AdjustSpeedForTarget(m_throttle, brake);
	Racer* const racer = m_pRacer;
	racer->HandleInputBrake(brake);
	m_pRacer->HandleInputReverse(brake);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	m_pRacer->HandleInputSteer(m_steering, 0);
	m_pRacer->HandleInputGear(0);
	m_pRacer->HandleInputAccel(m_throttle);
}

// Whether the car is further along the path's first leg than the given distance.

bool BehaviourAICarArena::SkipPassedNode(float fraction)
{
	if (NavigablePathInstance::s_NavPath.m_pPath == 0 || m_pathIndex + 1 >= m_path.GetSize())
	{
		return false;
	}
	const unsigned int next = m_path[m_pathIndex + 1];
	using namespace SlSimdMath;
	const SlVec position(m_pRacer->m_models[::eVehicleType_Car].m_pBody->m_worldTransform.row[3]);
	const SlVec from(NavigablePathInstance::s_NavPath.GetNodePos(m_path[m_pathIndex]));
	const SlVec to(NavigablePathInstance::s_NavPath.GetNodePos(next));
	return Dot3(position - from, to - from).X() > fraction;
}

// As for the boat: the behaviour is reset; the path's storage goes with the member.
void BehaviourAICarArena::Reset()
{
	BehaviourAICarBase::Reset();
	m_path.DestroyAll();
	m_replanTimer = 0.0f;
	m_stuckTimer = 0.0f;
	m_pathIndex = 0;
	m_reverseTimer = 0.0f;
	m_steerState = kSteer_None;
}

BehaviourAICarArena::~BehaviourAICarArena()
{
	Reset();
}

// No path, no target, the timers at zero.
BehaviourAICarArena::BehaviourAICarArena()
{
	BehaviourBase::Reset();
	m_path.m_count = 0;
	m_replanTimer = 0.0f;
	m_stuckTimer = 0.0f;
	m_pathIndex = 0;
	m_reverseTimer = 0.0f;
	m_steerState = kSteer_None;
}

void BehaviourAICarArena::UpdateSteeringTarget()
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
			const unsigned int from = CarArenaPath().GetNearestNode(position, 3);
			const unsigned int to = CarArenaPath().GetNearestNode(target, 0xFFFFFFFF);
			m_path.DestroyAll();
			if (from != 0 && to != 0)
			{
				AStar::GeneratePath(from, to, CarArenaPath(), m_path, 0xFFFFFFFF, &AStar::GetCostDefault);
				m_pathIndex = 0;
				m_steerState = kSteer_Path;
				if (m_path.GetSize() == 0)
				{
					m_steerState = kSteer_Direct;
				}
				else if (SkipPassedNode(kCarPassFraction))
				{
					m_pathIndex += 1;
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
		SlVector4 nodePosition = CarArenaPath().GetNodePos(node);
		float radius = CarArenaPath().GetNodeRadius(node);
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
				nodePosition = SlVec(CarArenaPath().GetNodePos(node));
				m_targetPoint = nodePosition;
				radius = CarArenaPath().GetNodeRadius(node);
				offset = SlVec(nodePosition) - SlVec(position);
				m_nodeDistance = Sqrt(LengthSq3(offset)).X() - radius;
			}
			else
			{
				m_path.DestroyAll();
				m_steering = 0.0f;
				m_pathIndex = 0;
				m_steerState = kSteer_Direct;
				m_targetPoint = target;
			}
		}
		if (m_pathIndex < m_path.GetSize() - 1
			|| !TargetInView(position, nodePosition, target, kCarPassFraction))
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
