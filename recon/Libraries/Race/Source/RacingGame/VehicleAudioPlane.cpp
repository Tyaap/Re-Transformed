#include "Libraries/Race/Source/Racer.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "VehicleAudioPlane.h"

#include "Libraries/Race/Source/AudioGameSyncs.h"

#include "Libraries/Race/Source/RacerAudio.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kEvent_DriftStart = 0x10,
		kEvent_DriftEnd = 0x11
	};

	float kPercent = 100.0f;                            // 0x00BA615C (writable data in the original)
	float kFullSpeed = 75.0f;                           // 0x00BA6160 (writable data in the original)
	float kTurnScale = 2.0f;                            // 0x00BA6164 (writable data in the original)
	float kDegrees = 360.0f;                            // 0x00BA6168 (writable data in the original)
	float kCollisionThresholdType0 = 5.2f;              // 0x00BA6170 (writable data in the original)
	float kCollisionThresholdType1 = 11.9f;             // 0x00BA6174 (writable data in the original)
}

// The plane audio's tuning (the names are the audio debug menu's, AudioDebugMenu.cpp).
VehicleAudioPlane_Tweaks::VehicleAudioPlane_Tweaks()
{
	m_valueMulti = 100.0f;
	m_maxPlaneLinearVel = 75.0f;
	m_maxAngularVel = 2.0f;
	m_maxAngularVelRange = 360.0f;
	m_maxPitchRollMul = 18000.0f;
	m_softCollision = 5.2f;
	m_mediumCollision = 11.9f;
}

VehicleAudioPlane::VehicleAudioPlane(Racer* racer, ::eVehicleTypes vehicleType)
	: VehicleAudioBase(racer, vehicleType)
{
}

void VehicleAudioPlane::ResetVars()
{
	m_bDrifting = 0;
}

float VehicleAudioPlane::GetCollisionThreshold(CollisionThresholds type)
{
	float threshold = 0.0f;
	switch (type)
	{
	case CollisionThresholds_Soft:
		threshold = kCollisionThresholdType0;
		break;
	case CollisionThresholds_Hard:
		threshold = kCollisionThresholdType1;
		break;
	}
	return threshold;
}

VehicleAudioPlane::~VehicleAudioPlane()
{
}

void VehicleAudioPlane::UpdateEngine(float dt)
{
	Racer* const racer = m_pRacer;
	if (racer->m_driveMode != ::eDriveMode_Plane)
	{
		return;
	}
	const SlAeroplane* const plane = static_cast<const SlAeroplane*>(racer->m_models[::eVehicleType_Plane].m_pBody);
	float speedFraction = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(plane->m_velocity.m_linear))).X() / kFullSpeed;
	speedFraction = speedFraction < 0.0f ? 0.0f : (speedFraction > 1.0f ? 1.0f : speedFraction);
	float speed = kPercent * speedFraction;
	float throttle = (plane->m_controls.m_throttleAssist > plane->m_controls.m_throttleAxis ? plane->m_controls.m_throttleAssist
		: plane->m_controls.m_throttleAxis) * kPercent;
	const float ratio = speed / kPercent;
	const float pitch = plane->m_trackPitch;
	const float roll = plane->m_trackRoll;
	float lift = pitch + ratio * pitch;
	lift = lift * kPercent;
	lift = lift * ratio;
	const float yawRate = plane->m_velocity.m_angular.Y();
	float turn = (yawRate > 0.0f ? yawRate : -yawRate) / kTurnScale * kDegrees;
	turn = turn < 0.0f ? 0.0f : (turn > kDegrees ? kDegrees : turn);
	float pitchDegrees = (pitch > 0.0f ? pitch : -pitch) * kDegrees;
	pitchDegrees = pitchDegrees < 0.0f ? 0.0f : (pitchDegrees > kDegrees ? kDegrees : pitchDegrees);
	float rollDegrees = (roll > 0.0f ? roll : -roll) * kDegrees;
	rollDegrees = rollDegrees < 0.0f ? 0.0f : (rollDegrees > kDegrees ? kDegrees : rollDegrees);

	const RacerAudio* const audio = static_cast<const RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO));
	if (audio != 0 && audio->m_podiumMode != 0)
	{
		speed = 0.0f;
		throttle = 0.0f;
	}
	UpdateEngineParams(dt, speed, speed, throttle);

	const VehicleAudioDefNodes engine = VehicleAudioDefNodes_Engine;
	for (unsigned int i = 0; i < static_cast<unsigned int>(GetNumInstances(engine)); ++i)
	{
		m_paramValues[VehicleAudioParams_AirDive] = lift;
		m_paramValues[VehicleAudioParams_X_RotationSpeed] = pitchDegrees;
		m_paramValues[VehicleAudioParams_Y_RotationSpeed] = turn;
		m_paramValues[VehicleAudioParams_Z_RotationSpeed] = rollDegrees;
		m_paramValues[VehicleAudioParams_DriftAmount] = throttle;
		SeAudio_Wwise_ParamControl_InstanceNode* const node = GetInstance(engine, i);
		if (node != 0)
		{
			SetParam(node, VehicleAudioParams_AirDive);
			SetParam(node, VehicleAudioParams_X_RotationSpeed);
			SetParam(node, VehicleAudioParams_Y_RotationSpeed);
			SetParam(node, VehicleAudioParams_Z_RotationSpeed);
			SetParam(node, VehicleAudioParams_DriftAmount);
			node->SetParameter(AudioGameSyncs::GetRTCP(AudioRTCP_Trigger_Position_Gamepad), throttle);
		}
	}
}

void VehicleAudioPlane::UpdateSuspension(float)
{
}

void VehicleAudioPlane::UpdateSurfaceContact(float deltaTime)
{
	Racer* const racer = m_pRacer;
	::SeAudio_Wwise_ParamControl_DefinitionNode* const definition = static_cast<::SeAudio_Wwise_ParamControl_DefinitionNode*>(m_definitions[1].Get());
	if (racer->m_driveMode != ::eDriveMode_Plane || definition == 0)
	{
		return;
	}

	SeAudio_Wwise_ParamControl_InstanceNode* const instance =
		definition->GetInstanceFromData(0);
	if (instance == 0)
	{
		return;
	}

	const int drifting = m_pRacer->IsDrifting();
	if (drifting == m_bDrifting)
	{
		return;
	}

	if (drifting != 0)
	{
		instance->PlayEvent(kEvent_DriftStart, 0);
	}
	else
	{
		instance->PlayEvent(kEvent_DriftEnd, 0);
	}
	m_bDrifting = drifting;
}
