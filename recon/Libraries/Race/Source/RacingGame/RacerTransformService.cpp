#include "RacerTransformService.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/StateBase.h"
#include "TransformCommand.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/Animator.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacerEffects.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "WeaponEffect_Base.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/AnimationState.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SlPhysics/Common/Shared/BoatDrift.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "SlPhysics/Common/Car/SlCarInAir.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "GameCamera.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "RaceHandler.h"
#include "RacerPlaneUpListener.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Shared/SlBarrelRoll.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "Libraries/Race/Source/SartTestHooks.h"

class Message;

// Runs a racer's car / boat / plane transformation. The steps of a transformation are queued as commands (0x18 bytes: flags,
// vehicle type, parameter, delay, next, previous) in a doubly linked list. A command with no delay and an empty queue runs at
// once. Command flags: 2 switch the visible model, 4 start the "transform complete" phase, 8 switch the physics.

float g_RacerTransformService_CameraBlendTime = 1.0f;  // 0x00B8F7F4 (1)
float g_RacerTransformService_VisualBlendTime = 0.75f;  // 0x00B8F8B4 (0.75)

// the service object is the racer
void RacerTransformService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

void RacerTransformService::RequestTransform(int vehicle)
{
	if (m_pRacer == 0)
	{
		return;
	}
	switch (vehicle)
	{
	case kTransform_Car:
		m_pRacer->m_pendingEvents |= eRacerEvent_TransformCar;
		if (static_cast<int>(m_pRacer->m_view) >= 0)
		{
			::MessageManager::Send(MSG_TRANSFORM_CAR, m_pRacer, 0, 16, 1);
		}
		break;
	case kTransform_Boat:
		m_pRacer->m_pendingEvents |= eRacerEvent_TransformBoat;
		if (static_cast<int>(m_pRacer->m_view) >= 0)
		{
			::MessageManager::Send(MSG_TRANSFORM_BOAT, m_pRacer, 0, 16, 1);
		}
		break;
	case kTransform_Plane:
		m_pRacer->m_pendingEvents |= eRacerEvent_TransformPlane;
		if (static_cast<int>(m_pRacer->m_view) >= 0)
		{
			::MessageManager::Send(MSG_TRANSFORM_PLANE, m_pRacer, 0, 16, 1);
		}
		break;
	}
}

// The drive mode changes at once. The AI control follows it, except with no state, while the
// racer respots (0x1E) and in states 0x1F and 0x37, which keep their control.
void RacerTransformService::SwitchOverDriveMode(eDriveMode mode)
{
	m_pRacer->SetDriveMode(mode);
	const StateBase* const state = m_pRacer->m_stateMachine.m_pCurrent;
	switch (state != 0 ? state->m_id : StateID_None)
	{
	case StateID_None:
	case StateID_BehaviourGrid:
	case StateID_BehaviourHuman:
	case StateID_BehaviourRollingStart:
		break;
	default:
		switch (mode)
		{
		case eDriveMode_Car:
			m_pRacer->SetAIControl(eDriveMode_Car, false);
			break;
		case eDriveMode_Plane:
			m_pRacer->SetAIControl(eDriveMode_Plane, false);
			break;
		case eDriveMode_Boat:
			m_pRacer->SetAIControl(eDriveMode_Boat, false);
			break;
		}
		break;
	}
	m_pRacer->UpdateInventory();
}

void RacerTransformService::ClearQueuedTransforms()
{
	TransformCommand* entry = m_pQueueHead;
	while (entry != 0)
	{
		TransformCommand* const next = entry->m_next;
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(entry, 0);
		entry = next;
	}
	m_pQueueTail = 0;
	m_pQueueHead = 0;
}

RacerTransformService::RacerTransformService()
{
	m_pendingReset = 0;
	m_model = eVehicleType_Car;
	m_settleTime = 0.0f;
	m_current = eVehicleType_Car;
	m_targetVehicle = eVehicleType_Car;
	m_previous = eVehicleType_Car;
	m_resetModel = eVehicleType_Car;
	m_pRacer = 0;
	m_completeReceived = 0;
	m_completePending = 0;
	m_completeAtOnce = 0;
	m_pQueueHead = 0;
	m_pQueueTail = 0;
	m_state = RacerTransformState_Idle;
}

RacerTransformService::~RacerTransformService()
{
}

// the drive mode of a vehicle type (the car's for any other).
static eDriveMode DriveModeFromVehicleType(eVehicleTypes type)
{
	switch (type)
	{
	case eVehicleType_Plane:
		return eDriveMode_Plane;
	case eVehicleType_Boat:
		return eDriveMode_Boat;
	default:
		return eDriveMode_Car;
	}
}

// Does nothing in the ApprovalsViewer event. For a new vehicle the old body's state
// carries over: its world matrix, its control values (throttle, brake, steer, drift), its barrel
// roll and the drift direction. The new body faces along the old velocity flattened against the
// old up (the car's track up, the plane's track frame up, the boat's water normal or, becoming a
// plane, its own up), or along the old forward when that is under 1 m/s, with the old position;
// it takes the old body's velocities without the spin and the controls are set again. The camera
// blends to the vehicle's camera (the all-star plane's for a plane with status 0x40) unless this
// is a replay, all AI, a camera type from 4 on, not racing or the racer has finished. The visual
// matrix blends from the old orientation (rows made orthonormal) over 0.75 s. Then only the new
// vehicle's model is enabled and the drive mode follows.
void RacerTransformService::SwitchOverPhysics(eVehicleTypes type)
{
	using namespace SlSimdMath;
	const EventInfo* const event = g_GameConfig.m_pEvent;
	if (event != 0 && event->m_nameHash == HASH_ApprovalsViewer)
	{
		return;
	}
	if (m_resetModel != static_cast<unsigned int>(type))
	{
		SlMatrix4 previous;
		SlMatrix4 target;
		SetSharedIdentity(previous, target);
		SlBody* source = 0;
		SlBarrelRoll* barrelRoll = 0;
		SlVec up = SlVec(g_SlVector4_YAxis);
		const float driftDirection = m_pRacer->GetDriftDirection();
		float throttle = 0.0f;
		float brake = 0.0f;
		float steer = 0.0f;
		float drift = 0.0f;
		bool blendCamera;
		// a test run's race (SartTestHooks.h; not in the original game) is all AI but is watched through the first car's
		// chase camera, so its camera follows the vehicle as a player's does; otherwise an all-AI race leaves the camera
		// to the manual camera and the chase camera would stay on the body left behind
		const bool allAI = g_GameConfig.IsAllAI() != 0 && !SartTestHooks::AutoRace();
		if (g_GameConfig.m_replayMode == EReplayMode_Playing || allAI ||
			static_cast<int>(m_pRacer->m_pGameCamera->m_type) >= GameCamera::kCamera_TrackSide ||
			RaceHandler::m_eRaceSituation != eRaceSituation_Racing)
		{
			blendCamera = false;
		}
		else
		{
			blendCamera = true;
			if (RaceHandler::GetIsFinished(m_pRacer->m_index))
			{
				blendCamera = false;
			}
		}

		switch (m_resetModel)
		{
		case eVehicleType_Car:
		{
			CopyMatrix(previous, static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_worldTransform);
			CarPhysics* const car = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody);
			const CarControls* const controls = car->m_pControls;
			throttle = controls->m_throttleTarget;
			up = SlVec(car->m_trackUp);
			barrelRoll = &car->m_barrelRoll;
			brake = controls->m_brakeTarget;
			steer = controls->m_steer;
			drift = controls->m_drift;
			source = car;
			break;
		}
		case eVehicleType_Plane:
		{
			CopyMatrix(previous, static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_worldTransform);
			SlAeroplane* const plane = static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody);
			throttle = plane->m_controls.m_throttle;
			up = SlVec(plane->m_trackFrame.row[1]);
			barrelRoll = &plane->m_barrelRoll;
			brake = plane->m_controls.m_brake;
			steer = plane->m_controls.m_roll;
			drift = plane->m_controls.m_drift;
			source = plane;
			break;
		}
		case eVehicleType_Boat:
		{
			CopyMatrix(previous, static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_worldTransform);
			BoatPhysics* const boat = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody);
			const BoatControls* const controls = boat->m_pControls;
			throttle = controls->m_throttle;
			barrelRoll = &boat->m_barrelRoll;
			brake = controls->m_brake;
			steer = controls->m_steer;
			drift = controls->m_drift;
			if (type == eVehicleType_Plane)
			{
				up = SlVec(boat->m_shapeTransform.row[1]);
			}
			else
			{
				up = SlVec(boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_normal : g_SlVector4_YAxis);
			}
			source = boat;
			break;
		}
		}

		// the new body's orientation: along the old velocity across the old up
		SlVec forward = SlVec(source->m_velocity.m_linear);
		forward = forward - Dot3Splat(forward, up) * up;
		const float speedSq = Dot3(forward, forward).X();
		if (speedSq < 1.0f)
		{
			forward = SlVec(source->m_worldTransform.row[2]);
		}
		const SlVec side = Cross3(up, forward);
		const SlVec right = Normalise3(side);
		const SlVec ahead = Cross3(right, Normalise3(Cross3(forward, side)));
		target.row[3] = previous.row[3];
		right.Store(target.row[0]);
		ahead.Store(target.row[2]);
		Cross3(ahead, right).Store(target.row[1]);

		if (barrelRoll != 0 && m_resetModel == eVehicleType_Plane)
		{
			barrelRoll->ResetNumStunts();
		}
		switch (type)
		{
		case eVehicleType_Car:
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->SetWorldTransform(target);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->SetActive(true);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->InitFromPhysicsBody(source);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->SetAngularVelocity(g_SlVector4_Zero);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->ClearForces();
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.CopyFrom(barrelRoll);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_queuedSteer = driftDirection;
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetSteerAxis(steer);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetSteer(steer);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetThrottleAxis(throttle);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetThrottleTarget(throttle);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetBrakeAxis(brake);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetBrakeTarget(brake);
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetDrift(drift);
			if (m_resetModel == eVehicleType_Plane)
			{
				static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pInAir->InitialiseAsInAir();
			}
			if (blendCamera)
			{
				m_pRacer->m_pGameCamera->BlendTo(GameCamera::kCamera_Chase, g_RacerTransformService_CameraBlendTime);
			}
			break;
		case eVehicleType_Plane:
			m_pRacer->UpdatePlaneSetup();
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->SetWorldTransform(target);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->SetActive(true);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->InitFromPhysicsBody(source);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->SetAngularVelocity(g_SlVector4_Zero);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->ClearForces();
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.CopyFrom(barrelRoll);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_drift.m_driftRequest = driftDirection;
			m_pRacer->m_pPlaneUpListener->Reset(*static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody));
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetSteerAxis(steer);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetBrakeAxis(brake);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetThrottleAxis(throttle);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetRoll(steer);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetBrake(brake);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetThrottle(throttle);
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetDrift(drift);
			if (blendCamera)
			{
				if ((m_pRacer->m_statusController.m_activeStatusMask & status_AllStar) != 0)
				{
					m_pRacer->m_pGameCamera->BlendTo(GameCamera::kCamera_AllStar, g_RacerTransformService_CameraBlendTime);
				}
				else
				{
					m_pRacer->m_pGameCamera->BlendTo(GameCamera::kCamera_Plane, g_RacerTransformService_CameraBlendTime);
				}
			}
			break;
		case eVehicleType_Boat:
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->SetWorldTransform(target);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->SetActive(true);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->InitFromPhysicsBody(source);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->SetAngularVelocity(g_SlVector4_Zero);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->ClearForces();
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.CopyFrom(barrelRoll);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetSteerAxis(steer);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetSteer(steer);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetThrottleAxis(throttle);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetThrottle(throttle);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetBrakeAxis(brake);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetBrake(brake);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetDrift(drift);
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_queuedDirection = driftDirection;
			if (blendCamera)
			{
				m_pRacer->m_pGameCamera->BlendTo(GameCamera::kCamera_Boat, g_RacerTransformService_CameraBlendTime);
			}
			break;
		}

		// the visual matrix from the old orientation
		const SlVec x = Normalise3(SlVec(previous.row[0]));
		const SlVec z = Cross3(x, Normalise3(SlVec(previous.row[1])));
		x.Store(previous.row[0]);
		z.Store(previous.row[2]);
		Cross3(z, x).Store(previous.row[1]);
		m_pRacer->BlendVisualMatrix(previous, g_RacerTransformService_VisualBlendTime);
	}

	for (int i = 0; i < 4; ++i)
	{
		if (i != static_cast<int>(type))
		{
			m_pRacer->GetVehicleModel(static_cast<eVehicleTypes>(i))->Disable(1, 0);
		}
	}
	m_pRacer->GetVehicleModel(type)->Enable(1, 0);
	// uncapped (not in the original game): the model swapped in starts where it is, not blended from where it
	// was last drawn
	SeWindowManager_SnapTree(m_pRacer->m_pNode.Get());
	m_resetModel = type;
	SwitchOverDriveMode(DriveModeFromVehicleType(type));
}

void RacerTransformService::OnMsg(Message*)
{
}

void RacerTransformService::UpdateService(float)
{
}

void RacerTransformService::InitialiseService()
{
}

void RacerTransformService::SynchronisedUpdateService()
{
}

void RacerTransformService::DispatchTransformCommand(int flags, unsigned int vehicleType, unsigned int)
{
	if ((flags & kCommand_SwitchModel) != 0)
	{
		m_previous = m_current;
		for (unsigned int type = 0; type < 4; ++type)
		{
			if (type != vehicleType)
			{
				VehicleModel* const model = m_pRacer->GetVehicleModel(static_cast<eVehicleTypes>(type));
				model->ResetRotations();
				model->UpdatePropPositions(0.0f);
				model->UpdateThrusterPositions(0.0f);
				model->UpdateRudderPositions(0.0f);
				model->Disable(0, 1);
			}
		}
		m_pRacer->GetVehicleModel(static_cast<eVehicleTypes>(vehicleType))->Enable(0, 1);
		m_current = vehicleType;
		Driver* const driver = m_pRacer->m_pDriver;
		if (driver != 0)
		{
			driver->SwitchVehicle(static_cast<eVehicleTypes>(vehicleType));
		}
	}
	if ((flags & kCommand_SwitchPhysics) != 0)
	{
		SwitchOverPhysics(static_cast<eVehicleTypes>(vehicleType));
	}
	if ((flags & kCommand_Complete) != 0)
	{
		m_completeReceived = 1;
		m_completePending = 1;
	}
}

// Every queued command counts down; those due leave the queue and run.
void RacerTransformService::UpdateTransformCommandQueue()
{
	TransformCommand* entry = m_pQueueHead;
	while (entry != 0)
	{
		const float delay = entry->m_delay - SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
		TransformCommand* const next = entry->m_next;
		entry->m_delay = delay;
		if (delay <= 0.0f)
		{
			if (entry->m_previous != 0)
			{
				entry->m_previous->m_next = next;
			}
			else
			{
				m_pQueueHead = next;
				if (next != 0)
				{
					next->m_previous = 0;
				}
			}
			if (next != 0)
			{
				next->m_previous = entry->m_previous;
			}
			else
			{
				m_pQueueTail = entry->m_previous;
				if (m_pQueueTail != 0)
				{
					m_pQueueTail->m_next = 0;
				}
			}
			DispatchTransformCommand(entry->m_flags, entry->m_vehicleType, entry->m_param);
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(entry, 0);
		}
		entry = next;
	}
}

void RacerTransformService::AddTransformCommand(float delay, int flags, unsigned int vehicleType, unsigned int param)
{
	if ((flags & kCommand_Complete) != 0 && delay <= 0.0f)
	{
		m_completeAtOnce = 1;
		m_completePending = 0;
	}
	if (delay == 0.0f && m_pQueueHead == 0)
	{
		DispatchTransformCommand(flags, vehicleType, param);
		return;
	}

	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	TransformCommand* const command = static_cast<TransformCommand*>(g_pGlobalAllocator->Alloc(sizeof(TransformCommand), 4, 0, 0));
	command->m_delay = delay;
	command->m_flags = flags;
	command->m_vehicleType = vehicleType;
	command->m_param = param;
	command->m_next = 0;
	command->m_previous = 0;
	if (m_pQueueHead == 0)
	{
		m_pQueueHead = command;
		m_pQueueTail = command;
		return;
	}
	command->m_next = 0;
	command->m_previous = m_pQueueTail;
	m_pQueueTail->m_next = command;
	m_pQueueTail = command;
}

void RacerTransformService::UpdateVehicleTransformation()
{
	UpdateTransformCommandQueue();
	switch (m_state)
	{
	case RacerTransformState_Idle:
		if (m_settleTime > 0.0f)
		{
			m_settleTime = m_settleTime - SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
		}
		return;
	case RacerTransformState_Animating:
	{
		Animator* const animator = m_pRacer->m_models[eVehicleType_Transform].m_pAnimator;
		if (m_completeAtOnce != 0 || animator == 0)
		{
			m_completeAtOnce = 0;
			m_state = RacerTransformState_Switching;
		}
		else
		{
			const GenHashTable_AnimationHashes hash = HASH_AnimStateTransform;
			const AnimationState* const animation = animator->GetAnimationState(hash);
			if (animation == 0 || animation->m_numStreams == 0 || animator->GetTopQueuedStateHash() == HASH_AnimStateTransform)
			{
				m_state = RacerTransformState_Switching;
			}
		}
		if (m_state != RacerTransformState_Switching)
		{
			return;
		}
		break;
	}
	case RacerTransformState_Switching:
		break;
	default:
		return;
	}
	if (m_completePending == 0)
	{
		Racer* const racer = m_pRacer;
		if (racer->m_pRacerInfo->m_useMagicalTransform == 1)
		{
			if (m_completeReceived == 0)
			{
				return;
			}
		}
		else
		{
			const Animator* const animator = racer->m_models[eVehicleType_Transform].m_pAnimator;
			if (animator != 0 && animator->m_stateIndex >= 0)
			{
				const AnimationState* const top = animator->m_stack[animator->m_stateIndex];
				if (top->m_hash == HASH_AnimStateTransform)
				{
					return;
				}
			}
		}
	}
	RacerEffects* const effects = static_cast<RacerEffects*>(m_pRacer->m_services.GetService(ServiceHash_RACEREFFECTS));
	if (effects != 0)
	{
		effects->EffectsTransform(m_pRacer->m_driveMode, eDriveMode_Any);
	}
	AddTransformCommand(0.0f, 2, m_targetVehicle, 0);
	AddTransformCommand(0.0f, 8, m_targetVehicle, 0);
	m_state = RacerTransformState_Idle;
}

// the current, previous and target models become the transform's model and
// command 0xE (no delay) is queued for it.
void RacerTransformService::ResetCurrentModel()
{
	const unsigned int model = static_cast<unsigned int>(m_model);
	const unsigned int previous = m_previous;
	m_state = RacerTransformState_Idle;
	m_resetModel = model;
	m_targetVehicle = model;
	AddTransformCommand(0.0f, 14, model, previous);
	m_previous = static_cast<unsigned int>(m_model);
	m_targetVehicle = static_cast<unsigned int>(m_model);
}

void RacerTransformService::StartVehicleTransform(eDriveMode mode, unsigned int withEffect, unsigned int instant)
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		if (instant == 0)
		{
			return;
		}
		UpdateVehicleTransformation();
		return;
	}
	WeaponEffectHelpers::CancelRacerWeaponEffects(*racer);
	m_pendingReset = 0;
	m_settleTime = 1.0f;
	m_state = RacerTransformState_Animating;
	m_completePending = 0;
	float delay = 0.0f;
	m_completeAtOnce = 0;
	m_completeReceived = 0;
	RacerEffects* const effects = static_cast<RacerEffects*>(m_pRacer->m_services.GetService(ServiceHash_RACEREFFECTS));
	if (effects != 0)
	{
		if (withEffect != 0)
		{
			effects->StartTransformEffect(m_pRacer->m_driveMode, mode);
		}
		delay = m_pRacer->m_pRacerInfo->m_switchVehicleDelay;
		effects->EffectsTransform(eDriveMode_Any, m_pRacer->m_driveMode);
	}
	if (instant != 0)
	{
		delay = 0.0f;
	}
	unsigned int from = eVehicleType_Car;
	switch (m_pRacer->m_driveMode)
	{
	case eDriveMode_Car:
		from = eVehicleType_Car;
		break;
	case eDriveMode_Plane:
		from = eVehicleType_Plane;
		break;
	case eDriveMode_Boat:
		from = eVehicleType_Boat;
		break;
	}
	switch (mode)
	{
	case eDriveMode_Car:
		m_targetVehicle = eVehicleType_Car;
		break;
	case eDriveMode_Plane:
		m_targetVehicle = eVehicleType_Plane;
		break;
	case eDriveMode_Boat:
		m_targetVehicle = eVehicleType_Boat;
		break;
	}
	if (m_pRacer->m_pRacerInfo->m_useMagicalTransform == 1 || instant != 0)
	{
		AddTransformCommand(delay, kCommand_SwitchModel | kCommand_Complete, m_targetVehicle, 0);
	}
	else
	{
		AddTransformCommand(delay, kCommand_SwitchModel, 3, 0);
	}
	AddTransformCommand(0.0f, kCommand_SwitchPhysics, m_targetVehicle, 0);
	if (instant == 0)
	{
		if (from != m_targetVehicle)
		{
			m_pRacer->RequestBoost(BoostType_Transform, 0xFFFFFFFF, -1.0f, 1, 1.0f);
		}
		return;
	}
	UpdateVehicleTransformation();
}

void RacerTransformService::AnimViewerSwitchVehicle(eVehicleTypes type)
{
	switch (type)
	{
	case eVehicleType_Car:
	default:
		StartVehicleTransform(eDriveMode_Car, 1, 0);
		break;
	case eVehicleType_Plane:
		StartVehicleTransform(eDriveMode_Plane, 1, 0);
		break;
	case eVehicleType_Boat:
		StartVehicleTransform(eDriveMode_Boat, 1, 0);
		break;
	}
}
