#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"

#include "Libraries/Race/Source/RacingGame/Message.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"

#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include <stdio.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include <string.h>
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/WeaponObjectCollision.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/NetCollisionManager.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/World.h"
#include "TriggerPhantomManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SeCore/Common/SeMessageManager.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourBase.h"
#include "Libraries/Race/Source/MessageReceiver.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

#include "SeCore/Common/SeApp.h"
#include <windows.h>
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SeParticle/Common/SeParticleCloner.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "Libraries/Race/Source/EntityVisibilityManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

void TriggerPhantomInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

unsigned int TriggerPhantomInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

int TriggerPhantomInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

SeManagerBase* TriggerPhantomInstanceNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SE_RTTI* TriggerPhantomInstanceNode::GetSE_RTTI() const
{
	return &TriggerPhantomInstanceNode::m_SE_RTTI;
}

SE_RTTI* TriggerPhantomInstanceNode::GetSE_RTTIPtr() const
{
	return &TriggerPhantomInstanceNode::m_SE_RTTI;
}

SeManagerBase* CameraShakeParamsDef::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int CameraShakeParamsDef::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

SE_RTTI* CameraShakeParamsDef::GetSE_RTTI() const
{
	return &CameraShakeParamsDef::m_SE_RTTI;
}

SE_RTTI* CameraShakeParamsDef::GetSE_RTTIPtr() const
{
	return &CameraShakeParamsDef::m_SE_RTTI;
}

unsigned int CameraShakeParamsDef::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CameraShakeParamsDef::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* CameraShakeParamsInstance::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int CameraShakeParamsInstance::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

SE_RTTI* CameraShakeParamsInstance::GetSE_RTTI() const
{
	return &CameraShakeParamsInstance::m_SE_RTTI;
}

SE_RTTI* CameraShakeParamsInstance::GetSE_RTTIPtr() const
{
	return &CameraShakeParamsInstance::m_SE_RTTI;
}

unsigned int CameraShakeParamsInstance::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CameraShakeParamsInstance::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* TriggerPhantomDefinitionNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int TriggerPhantomDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

SE_RTTI* TriggerPhantomDefinitionNode::GetSE_RTTI() const
{
	return &TriggerPhantomDefinitionNode::m_SE_RTTI;
}

SE_RTTI* TriggerPhantomDefinitionNode::GetSE_RTTIPtr() const
{
	return &TriggerPhantomDefinitionNode::m_SE_RTTI;
}

unsigned int TriggerPhantomDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TriggerPhantomDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void CameraShakeParamsInstance::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Shake_Attributes", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("fImpactStiffnessIn", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactStiffnessIn, 1, -1, -1, 0);
	attributes->AddChild("fImpactDampingIn", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactDampingIn, 1, -1, -1, 0);
	attributes->AddChild("fImpactStiffnessOut", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactStiffnessOut, 1, -1, -1, 0);
	attributes->AddChild("fImpactDampingOut", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactDampingOut, 1, -1, -1, 0);
	attributes->AddChild("fImpactMaxSpringSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactMaxSpringSpeed, 1, -1, -1, 0);
	attributes->AddChild("fImpactMinSpringSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactMinSpringSpeed, 1, -1, -1, 0);
	attributes->AddChild("Impact_Attributes", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("fYawScale", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_shakePerlin.m_fYawScale, 1, -1, -1, 0);
	attributes->AddChild("fPitchScale", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_shakePerlin.m_fPitchScale, 1, -1, -1, 0);
	attributes->AddChild("fRollScale", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_shakePerlin.m_fRollScale, 1, -1, -1, 0);
	attributes->AddChild("fPerlinPersitence", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_shakePerlin.m_fPerlinPersistence, 1, -1, -1, 0);
	attributes->AddChild("uPerlinOctaves", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_shakePerlin.m_uPerlinOctaves, 1, -1, -1, 0);
	attributes->AddChild("fImpactStiffnessInfSmooth", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_shakePerlin.m_fSmooth, 1, -1, -1, 0);
	attributes->AddChild("fShakeDecayRate", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fShakeDecayRate, 1, -1, -1, 0);
	attributes->AddChild("fShakeFadeOnDuration", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fShakeFadeOnDuration, 1, -1, -1, 0);
	attributes->AddChild("fShakeRate", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fShakeRate, 1, -1, -1, 0);
	attributes->AddChild("fShakeMaxAngle", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fImpactMaxAngle, 1, -1, -1, 0);
	attributes->AddChild("fShakeSpeedDiffForMax", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_fShakeSpeedDiffForMax, 1, -1, -1, 0);
}

// The trigger phantom's own behaviour. Members: a word cleared on reset, the world matrix, eight message
// hashes, the collision object, the racers it has triggered for (one bit each), the racers that may
// trigger it, a cameo, the racers (bits 0-15) and weapon owners (bits 16-31) that hit it, the triggers
// left (-1: none left, 0: unlimited), its flags (0x40 predicted, 0x80 a prediction is pending, 0x200 once
// per racer), its racing line tracker, the prediction time and the tracker the prediction measures to.
// Not verified against the running game. ReallySendMessage and UdpatePrediction are written as the
// console build members. The base OnCreate returns 1.
// The k* names are descriptive.

namespace
{
	const unsigned int kNumMessageHashes = 8;
	const unsigned int kAllRacers = 0x3F;
	const float kMinPredictionSpeed = 30.0f;

	const unsigned int kNumLinkedNodes = 8;

	unsigned int g_PickupLightHash;                                         // 0x00EECAA0 (guard 0x00EECAA4 bit 0)
	bool g_PickupLightHashSet;

	// the boost pad glow is scaled up three times along x only
	__declspec(align(16)) const float kGlowScale[4][4] = {
		{ 3.0f, 0.0f, 0.0f, 0.0f },{ 0.0f, 1.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 1.0f, 0.0f },{ 0.0f, 0.0f, 0.0f, 1.0f } };
}

int TriggerPhantomInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	m_attached = 0;
	m_pCameo = 0;
	return SeInstanceNode::OnCreate();
}

// both racing line trackers start again
SeOnGameResult TriggerPhantomInstanceNode::OnGameStop(unsigned int)
{
	NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker != 0)
	{
		tracker->Reset();
	}
	NavRacingLineTracker* const target = m_pPredictionTarget;
	if (target != 0)
	{
		target->Reset();
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

void TriggerPhantomInstanceNode::OnUpdate()
{
	UdpatePrediction();
}

// a predicted trigger fires for the first racer that will reach it within the prediction time
// (at its speed, at least 30 m/s)
void TriggerPhantomInstanceNode::UdpatePrediction()
{
	if ((m_flags & TriggerPhantomInstanceNode::kFlag_PredictionPending) == 0)
	{
		return;
	}
	const NavRacingLineLocation* const target = m_pPredictionTarget != 0 ? &m_pPredictionTarget->m_location : 0;
	for (int i = 0; i != RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const float distance = target != 0 ? racer->m_lineTracker.GetTrackDistToMetres(target) : 0.0f;
		const float speed = racer->GetVehicleSpeedMps() < kMinPredictionSpeed ? kMinPredictionSpeed : racer->GetVehicleSpeedMps();
		const float time = racer->GetApproxTimeToCoverDistance(distance, speed);
		if (time < m_predictionTime)
		{
			SendMessagesToRacer(racer);
			m_flags &= ~TriggerPhantomInstanceNode::kFlag_PredictionPending;
			return;
		}
	}
}

void TriggerPhantomInstanceNode::SendMessagesToRacer(Racer* racer)
{
	::MessageManager::Send(MSG_TRIGGER_PHANTOM, this, racer, 0, 1);
}

// the trigger message for one racer (once per racer when so flagged; a predicted trigger only
// arms its prediction); the triggers left count down
void TriggerPhantomInstanceNode::ReallySendMessage(Racer* racer)
{
	if (!CanRacerTriggerMe(racer))
	{
		return;
	}
	const unsigned int bit = 1u << static_cast<unsigned int>(racer->m_index);
	if ((m_flags & TriggerPhantomInstanceNode::kFlag_OncePerRacer) != 0 && (m_triggeredRacers & bit) != 0)
	{
		return;
	}
	m_triggeredRacers |= bit;
	if ((m_flags & TriggerPhantomInstanceNode::kFlag_Prediction) != 0 && m_pPredictionTarget != 0)
	{
		m_flags |= TriggerPhantomInstanceNode::kFlag_PredictionPending;
	}
	else
	{
		SendMessagesToRacer(racer);
	}
	if (m_numActivations > 0)
	{
		--m_numActivations;
		if (m_numActivations == 0)
		{
			m_numActivations = -1;
		}
	}
}

int TriggerPhantomInstanceNode::ContainsMessageHash(unsigned int hash) const
{
	for (unsigned int i = 0; i < kNumMessageHashes; ++i)
	{
		if (m_messageHashes[i] == hash)
		{
			return 1;
		}
	}
	return 0;
}

int TriggerPhantomInstanceNode::OnReset()
{
	if (m_numActivations < 0)
	{
		m_numActivations = 1;
	}
	m_flags &= ~TriggerPhantomInstanceNode::kFlag_PredictionPending;
	m_time = 0.0f;
	m_racerHitMask = 0;
	m_previousRacerHitMask = 0;
	m_triggeredRacers = 0;
	m_allowedRacers = kAllRacers;
	return SeGraphNode::OnReset();
}

void TriggerPhantomInstanceNode::OnActivateUpdate()
{
	NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker != 0 && tracker->m_navObjectInfo.m_type != -1 && (tracker->m_navObjectInfo.m_flags & NavObjectInfo::kFlags_Active) != 0)
	{
		tracker->m_navObjectInfo.m_flags &= ~NavObjectInfo::kFlag_Inactive;
	}
}

void TriggerPhantomInstanceNode::OnDeactivateUpdate()
{
	NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker != 0 && tracker->m_navObjectInfo.m_type != -1)
	{
		tracker->m_navObjectInfo.m_flags |= NavObjectInfo::kFlag_Inactive;
	}
}

// the collision shape follows the node, then the racing line tracker
void TriggerPhantomInstanceNode::OnUpdateWorldTransform()
{
	SeInstanceTransformNode::OnUpdateWorldTransform();
	SlCollisionPhantom* const collision = m_pPhantom;
	if (collision != 0)
	{
		collision->SetWorldTransform(m_world);
	}
	UpdateRacingLineTracker(0);
}

// fires for every racer (once-per-racer triggers) or for the first car
int TriggerPhantomInstanceNode::ForceActivation(unsigned int)
{
	if (m_numActivations != 0)
	{
		m_numActivations = 1;
	}
	if ((m_flags & TriggerPhantomInstanceNode::kFlag_OncePerRacer) != 0)
	{
		for (int i = 0; i != RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				ReallySendMessage(racer);
			}
		}
		return 1;
	}
	ReallySendMessage(RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 ? RaceHandler::m_ppCar[0] : 0);
	return 1;
}

CameraShakeParamsDef::~CameraShakeParamsDef()
{
}

CameraShakeParamsInstance::~CameraShakeParamsInstance()
{
}

TriggerPhantomDefinitionNode::~TriggerPhantomDefinitionNode()
{
}

int TriggerPhantomInstanceNode::OnScheduledForDeletion()
{
	for (unsigned int i = 0; i < kNumLinkedNodes; ++i)
	{
		m_links[i] = static_cast<SeNodeBase*>(0);
	}
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

void CameraShakeParamsInstance::OnTrigger()
{
	for (int i = 0; i != RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		racer->m_pShakeParams = &m_params;
		racer->m_hitState = Racer::kHitState_Shake;
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
}

// names: Sphere, Box, CylinderX, CylinderY, CylinderZ).
extern const char* g_TriggerPhantom_ShapeNames[5] = { "Sphere", "Box", "CylinderX", "CylinderY", "CylinderZ" };                          // 0x00BC0B4C

// TriggerPhantomDefinitionNode::OnRegisterAttributes: the editor icons, the shape's size (width /
// radius, height, depth), whether messages go to the children and the shape (an enumeration of the
void TriggerPhantomDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/EmEventNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/EmEventNode.bmp";
	attributes->AddChild("WidthRadius", SeDataType(7, 0, 0x7FFFFFFF), &m_widthRadius, 1, -1, -1, 0);
	attributes->AddChild("Height", SeDataType(7, 0, 0x7FFFFFFF), &m_height, 1, -1, -1, 0);
	attributes->AddChild("Depth", SeDataType(7, 0, 0x7FFFFFFF), &m_depth, 1, -1, -1, 0);
	attributes->AddChild("SendChildMessages", SeDataType(5, 0, 0x7FFFFFFF), &m_sendChildMessages, 1, -1, -1, 0);
	SeAttribute* const shape = attributes->AddChild("Shape", SeDataType(1285, 0, 0x7FFFFFFF), &m_shape, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 5; ++i)
	{
		shape->AddEnumValue(g_TriggerPhantom_ShapeNames[i], i);
	}
}

struct TriggerPhantomMessageName
{
	int m_value;
	const char* m_name;
};
TriggerPhantomMessageName g_TriggerPhantom_MessageNames[77] = {
	{ 0, "-Empty-" },
	{ 189157517, "AirBoost" },
	{ -2042409423, "BoostPad" },
	{ 125346184, "BoatBoostGate" },
	{ -841982324, "TransformCar" },
	{ 118760201, "TransformPlane" },
	{ 210079875, "TransformBoat" },
	{ -1876715491, "LandPlane" },
	{ -1213970453, "SpinOut" },
	{ 870623274, "SpinOutHeavy" },
	{ -1540354832, "SecondaryWeaponEffect" },
	{ -1558689353, "Respot" },
	{ 1952503777, "MineExplosionFX" },
	{ 1070353362, "Explosion" },
	{ 1498295247, "Squash" },
	{ -1420524006, "SquashHeavy" },
	{ -696405373, "SlowdownShunt" },
	{ -1383978361, "SlowdownShuntLight" },
	{ -226110868, "FillWater" },
	{ 709647355, "HideNode" },
	{ 469498329, "ShowNode" },
	{ -1384115316, "EnableNode" },
	{ -37455467, "DisableNode" },
	{ -317693437, "ForceTransformCar" },
	{ 1759330814, "PlayAudio" },
	{ -1544848447, "FadeAudio" },
	{ 1540381204, "PlayAnimationLink" },
	{ 2101732718, "CameraShake" },
	{ -733180385, "TriggerParticleLink" },
	{ -398790126, "ScreenSplash" },
	{ 1568854034, "CollectAnObject" },
	{ -320711608, "DropAnObject" },
	{ 1084257758, "Teleport" },
	{ 994238613, "TimedTeleport" },
	{ -1048956908, "TargetSmash" },
	{ 1302463695, "SwitchToCarRoute" },
	{ 691702127, "SwitchToBoatRoute" },
	{ -459876044, "SwitchToPlaneRoute" },
	{ 1200708874, "SwitchToExclusiveCarRoute" },
	{ -558361262, "SwitchToExclusiveBoatRoute" },
	{ 1829363952, "SwitchToExclusivePlaneRoute" },
	{ -1125608476, "AiObstacle" },
	{ -1806459307, "AiGenericTarget" },
	{ 1771726842, "EnableRacingLines" },
	{ 317789545, "DisableRacingLines" },
	{ -1739858317, "EnableRacingLinesPermanently" },
	{ 931038684, "DisableRacingLinesPermanently" },
	{ -760816338, "SwitchToOpenRoute" },
	{ 891162648, "TransformCarPrompt" },
	{ 823031447, "TransformBoatPrompt" },
	{ 1700585297, "TransformPlanePrompt" },
	{ -1760910791, "AudioSwoosh_SmallObject_Pan" },
	{ -1445879522, "AudioSwoosh_MediumObject_Pan" },
	{ 1194761607, "AudioSwoosh_LargeObject_Pan" },
	{ 15450130, "AudioSwoosh_SmallObject_Center" },
	{ 307414316, "AudioSwoosh_MediumObject_Center" },
	{ -1418509929, "AudioSwoosh_LargeObject_Center" },
	{ 524898988, "AudioSwoosh_EnterTunnel" },
	{ -1331351440, "AudioSwoosh_ExitTunnel" },
	{ -40143073, "Cameo_EnableSplineMovement" },
	{ 581302922, "EnableTag" },
	{ -377967812, "DisableTag" },
	{ -2048107817, "TransformRespot" },
	{ 1994748133, "NightsRing" },
	{ 312533218, "NightsRingFinal" },
	{ -1875627780, "ForceLap1" },
	{ 2079250086, "ForceLap2" },
	{ 1674309033, "ForceLap3" },
	{ 329379503, "TriggerNode" },
	{ 1227761862, "Electrify_LightSlowdown" },
	{ 75749318, "Electrify_HeavySlowdown" },
	{ 324923854, "TriggerLightSet1" },
	{ -1526649043, "TriggerLightSet2" },
	{ -1996236308, "TriggerLightSet3" },
	{ 1667948044, "EnableForRacerViewport" },
	{ 55470186, "DisableForRacerViewport" },
	{ -260391570, "ForceTriggerPhantom" }
};   // 0x00BC1070

// TriggerPhantomInstanceNode::OnRegisterAttributes: 8 message slots -- the message ("MessageText", "MessageText1"..,
// an enumeration of the 77 message names and hashes), the node it goes to ("LinkedNode"..) and that node's hash
// ("LinkedNodeHash"..) -- the laps it works on ("Lap_1".."Lap_4"), then the racer filters, the vehicle flags and the
// timing values.
void TriggerPhantomInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	char name[0x10];
	for (int i = 0; i < 8; ++i)
	{
		if (i == 0)
		{
			sprintf(name, "MessageText");
		}
		else
		{
			sprintf(name, "MessageText%d", i);
		}
		SeAttribute* const message = attributes->AddChild(name, SeDataType(0x506, 0, 0x7FFFFFFF), &m_messageHashes[i], 1, -1, -1, 0);
		for (int value = 0; value < 77; ++value)
		{
			message->AddEnumValue(g_TriggerPhantom_MessageNames[value].m_name, g_TriggerPhantom_MessageNames[value].m_value);
		}
		if (i == 0)
		{
			sprintf(name, "LinkedNode");
		}
		else
		{
			sprintf(name, "LinkedNode%d", i);
		}
		attributes->AddChild(name, SeDataType(0x20010016, 0, 0x7FFFFFFF), &m_links[i], 1, -1, -1, 0);
		if (i == 0)
		{
			sprintf(name, "LinkedNodeHash");
		}
		else
		{
			sprintf(name, "LinkedNodeHash%d", i);
		}
		attributes->AddChild(name, SeDataType(0x8040006, 0, 0x7FFFFFFF), &m_linkUids[i], 1, -1, -1, 0);
	}
	for (int lap = 0; lap < 4; ++lap)
	{
		sprintf(name, "Lap_%d", lap + 1);
		attributes->AddChild(name, SeDataType(0x305, 0, 0x7FFFFFFF), &m_lapEnabled[lap], 1, -1, -1, 0);
	}
	SeAttribute* const child5 = attributes->AddChild("Leader", SeDataType(1285, 0, 0x7FFFFFFF), &m_leaderCondition, 1, -1, -1, 0);
	child5->AddEnumValue("N/A", 0);
	child5->AddEnumValue("Leader", 1);
	child5->AddEnumValue("Leading Human", 2);
	child5->AddEnumValue("Leading AI", 3);
	child5->AddEnumValue("Leading Local", 4);
	attributes->AddChild("NumActivations", SeDataType(5, 0, 0x7FFFFFFF), &m_numActivations, 1, -1, -1, 0);
	attributes->AddChild("Trigger_Car", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 0, -1, 0);
	attributes->AddChild("Trigger_Boat", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 1, -1, 0);
	attributes->AddChild("Trigger_Plane", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 2, -1, 0);
	attributes->AddChild("Trigger_Weapon", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 3, -1, 0);
	attributes->AddChild("Trigger_OnLoad", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 5, -1, 0);
	attributes->AddChild("Trigger_Prediction", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 6, -1, 0);
	attributes->AddChild("Trigger_HasJumboMap", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 8, -1, 0);
	attributes->AddChild("Trigger_OncePerRacer", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 9, -1, 0);
	attributes->AddChild("VehicleFlags", SeDataType(0x8020005, 0, 0x7FFFFFFF), &m_flags, 1, -1, -1, 0);
	attributes->AddChild("PredictionTime", SeDataType(7, 0, 0x7FFFFFFF), &m_predictionTime, 1, -1, -1, 0);
}

// Small helpers of the trigger phantoms: a racer is a player's when not a network (7) or remote AI (9)
// car and remote when a remote (8) or remote AI car; a phantom's first racer in its touch mask (bit =
// racer index) and in its hit mask (bit 16 + index); the trigger shapes (the physics allocator, 16 byte
// aligned, a sphere-like cylinder of radius 1 on axis 2, a box-like one of half sizes 0.5 on axis 3);
// the first node under a node whose name contains a text (itself, then its siblings, then its
// children); the first entity child of a node; the phantom's loading (its collision listener subobject
// reset, a new collision phantom (0x160 bytes), then OnCreate) and its destruction (the linked node
// pointers (8) and the particle node released).
// The boost pad glow effect's name hash is that of "SeDefinitionParticleSystem_BoostGlow01".
int Racer::IsPlayerRacer() const
{
	const int control = m_control;
	return control != EControlType_AI && control != EControlType_RemoteAI;
}

int Racer_IsRemoteRacer(const Racer* racer)
{
	const int control = racer->m_control;
	return control == EControlType_Remote || control == EControlType_RemoteAI;
}

int TriggerPhantomInstanceNode_GetFirstRacerIndexInMask(const TriggerPhantomInstanceNode* phantom)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if ((phantom->m_racerHitMask & (1u << i)) != 0)
		{
			return i;
		}
	}
	return -1;
}

int TriggerPhantomInstanceNode::GetFirstRacerIndexInHitMask()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if ((m_racerHitMask & (1u << (i + TriggerPhantomInstanceNode::kHitMask_WeaponShift))) != 0)
		{
			return i;
		}
	}
	return -1;
}

class Track;

// the race's track (RaceHandler::m_pTrack); no caller in the executable, placed beside the
// trigger phantom code it sits between. Name guessed.
Track* TriggerPhantom_GetRaceTrack()
{
	return RaceHandler::m_pTrack;
}

unsigned int TriggerPhantom_GetBoostGlowHash()
{
	const char* const name = "SeDefinitionParticleSystem_BoostGlow01";
	unsigned int hash = kFnvOffsetBasis;
	for (unsigned int i = 0; i < 0x26; ++i)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(name[i]);
	}
	return hash;
}

// the trigger shapes, made by the physics allocator (a sphere and a cylinder with their defaults)
template SlCollShapeSphere* SlPhysicsAllocator::Construct<SlCollShapeSphere >();
template SlCollShapeCylinder* SlPhysicsAllocator::Construct<SlCollShapeCylinder >();

SeGraphNode* SeGraphNode::FindNodeContaining(const char* text)
{
	const char* name = GetName();
	if (strstr(name, text) != 0)
	{
		return this;
	}
	if (m_pNextSibling != 0)
	{
		SeGraphNode* const found = m_pNextSibling->FindNodeContaining(text);
		if (found != 0)
		{
			return found;
		}
	}
	return m_pFirstChild != 0 ? m_pFirstChild->FindNodeContaining(text) : 0;
}

SePtr<SeGraphNode > SeGraphNode_FindFirstEntityChild(const SeGraphNode* node)
{
	SePtr<SeGraphNode > child(node->m_pFirstChild);
	while (child.Get() != 0)
	{
		if (child.Get()->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
		{
			return SePtr<SeGraphNode >(child.Get());
		}
		child = child.Get()->m_pNextSibling;
	}
	return SePtr<SeGraphNode >();
}

int TriggerPhantomInstanceNode::OnCreatedObjectFromFile()
{
	new (&m_listener) TriggerPhantomCollisionListener();
	SlCollisionPhantom* const phantom = new SlCollisionPhantom();
	m_pPhantom = phantom;
	OnCreate();
	return 1;
}

TriggerPhantomInstanceNode::~TriggerPhantomInstanceNode()
{
}

// Whether a racer can trigger a phantom: always, unless the racer has a viewport window and the
// phantom an entity child, in which case the window's view mask must share a bit with
// the entity's render mask (its render data, low 6 bits; all six without one).
// Sending a phantom's messages to a racer (static, phantom and racer on the stack): the lap
// (the racer stats' lap, one less once finished, clamped to 0..2, or the manager's forced lap) must be
// enabled, the leader condition (1 the race leader (first or third position entry; in the HASH_BattleRace
// event a car flagged 0x2000000 ahead of the leader by distance counts too), 2 the leading human,
// 3 the leading AI, 4 the leading local) met and the drive mode (its kFlag_ bit, all three on foot, plus
// kFlag_HasJumboMap on the jumbo map) allowed. Then the transform trigger messages go to the racer, a racer not
// yet in either mask gets the messages (leader mode 4 directly; the boost and transform messages;
// otherwise a locally controlled racer reports a phantom collision over the network) and, unless remote,
// is marked in the touch mask.
bool TriggerPhantomInstanceNode::CanRacerTriggerMe(Racer* racer)
{
	SePtr<SeWindowNode > window;
	if (RaceHandler::m_pWorld == 0)
	{
		return true;
	}
	CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
	if (cameras == 0)
	{
		return true;
	}
	window = cameras->GetViewportForRacer(racer);
	const SePtr<SeGraphNode > entity(SeGraphNode_FindFirstEntityChild(this).Get());
	if (window.Get() == 0 || entity.Get() == 0)
	{
		return true;
	}
	const SlSceneRef<SlSceneObject > data = entity.Get()->GetSlSceneObject();
	const SlSceneEntity* const sceneEntity = static_cast<SlSceneEntity*>(data.Get());
	const unsigned int mask = sceneEntity != 0 ? sceneEntity->m_drawFlags & 0x3F : 0x3F;
	if ((window.Get()->m_renderMask & mask) != 0)
	{
		return true;
	}
	return false;
}

void TriggerPhantomInstanceNode::SendMessageToRacer(Racer* racer)
{
	RacerStats* const stats = racer->m_pRacerStats;
	int lap = stats->m_currentLap;
	if (stats->m_beforeStartLine != 0)
	{
		--lap;
	}
	if (lap < 0)
	{
		lap = 0;
	}
	else if (2 < lap)
	{
		lap = 2;
	}
	if (TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_forcedLap >= 0)
	{
		lap = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_forcedLap;
	}
	const int leader = RaceHandler::m_pRacePositions[0].m_racer;
	const int index = racer->m_index;
	int isLeader = leader == index || RaceHandler::m_pRacePositions[1].m_racer == index;
	if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace && (racer->m_statusController.m_activeStatusMask & 0x2000000) != 0 && isLeader == 0)
	{
		// the leader's stats are read before either distance
		RacerStats* const leaderStats = (RaceHandler::m_ppCar != 0 && 0 <= leader && leader < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[leader] : 0)->m_pRacerStats;
		if (stats->GetCurrentTrackDistance(1) > leaderStats->GetCurrentTrackDistance(1))
		{
			isLeader = 1;
		}
	}
	int condition = 1;
	switch (m_leaderCondition)
	{
	case Leader_Leader:
		condition = isLeader;
		break;
	case Leader_LeadingHuman:
		condition = RaceHandler::IsLeadingHuman(racer);
		break;
	case Leader_LeadingAI:
		condition = RaceHandler::IsLeadingAI(racer);
		break;
	case Leader_LeadingLocal:
		condition = RaceHandler::IsLeadingLocal(racer);
		break;
	}
	unsigned int mode = TriggerPhantomInstanceNode::kFlag_Car | TriggerPhantomInstanceNode::kFlag_Boat | TriggerPhantomInstanceNode::kFlag_Plane;
	const int drive = racer->GetDriveMode(1);
	switch (drive)
	{
	case ::eDriveMode_Car:
		mode = TriggerPhantomInstanceNode::kFlag_Car;
		break;
	case ::eDriveMode_Plane:
		mode = TriggerPhantomInstanceNode::kFlag_Plane;
		break;
	case ::eDriveMode_Boat:
		mode = TriggerPhantomInstanceNode::kFlag_Boat;
		break;
	}
	if (racer->m_onJumboMap != 0)
	{
		mode |= TriggerPhantomInstanceNode::kFlag_HasJumboMap;
	}
	if (m_lapEnabled[lap] == 0 || condition == 0 || (m_flags & mode) == 0)
	{
		return;
	}
	const unsigned int bit = 1u << index;
	for (unsigned int i = 0; i < 8; ++i)
	{
		const unsigned int hash = m_messageHashes[i];
		if (hash == HASH_TransformCar || hash == HASH_TransformBoat || hash == HASH_TransformPlane)
		{
			racer->OnTestInsideTransformTrigger(this, i);
		}
	}
	if ((m_previousRacerHitMask & bit) == 0 && (m_racerHitMask & bit) == 0)
	{
		if (m_leaderCondition == Leader_LeadingLocal)
		{
			ReallySendMessage(racer);
		}
		else if (ContainsMessageHash(HASH_TransformCar) != 0 || ContainsMessageHash(HASH_TransformPlane) != 0 || ContainsMessageHash(HASH_TransformBoat) != 0)
		{
			SendTransformMessages(racer);
		}
		else if (racer->IsLocallyControlled() != 0)
		{
			RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.SendNetMessage_PhantomRacerCollision(
				NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, &m_listener, racer, 0);
		}
	}
	if (racer->IsLocallyControlled())
	{
		m_racerHitMask |= bit;
	}
}

void TriggerPhantomInstanceNode::SendTransformMessages(Racer* racer)
{
	if (GetDefinitionPtr() == 0)
	{
		return;
	}
	if (static_cast<const TriggerPhantomDefinitionNode*>(m_pDefinition.Get())->m_sendChildMessages != 0)
	{
		for (SeGraphNode* child = m_pFirstChild; child != 0; child = child->m_pNextSibling)
		{
			SeMessageBase message;
			message.m_pSender = child;
			message.m_pTarget = this;
			message.m_kind = SeMessageKind_CollisionTrigger;
			child->OnMessage(&message);
		}
	}
	m_racerHitMask |= 1u << (static_cast<unsigned int>(racer->m_index));
	CameoObjectInstanceNode* const cameo = m_pCameo;
	if (cameo != 0)
	{
		MessageReceiver* const receiver = cameo->GetBehaviour();
		Message* const sent = ::MessageManager::Send(MSG_REMOTE_HIT_CAMEO, 0, receiver, 0, 1);
		sent->m_pPayloadRacer = racer;
	}
	ReallySendMessage(racer);
}

unsigned short g_TriggerPhantom_NetCollisionKey;                             // 0x00EBFFE8 (never written: 0)

void TriggerPhantomInstanceNode::UpdateShape(unsigned int kind)
{
	const TriggerPhantomDefinitionNode* const definition = GetDefinitionPtr<const TriggerPhantomDefinitionNode*>();
	m_kind = kind;
	SlCollisionWorld* const world = &SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	SlCollisionPhantom* const phantom = m_pPhantom;
	if (phantom != 0)
	{
		world->Remove(phantom);
	}
	while (m_pPhantom->m_pWorld != 0)
	{
		SwitchToThread();
	}
	SlCollShape* shape;
	switch (m_kind)
	{
	case ::eTriggerPhantomShape_Sphere:
	{
		SlCollShapeSphere* const sphere = SlPhysicsAllocator::Construct<SlCollShapeSphere >();
		sphere->m_radius = definition->m_widthRadius;
		shape = sphere;
		break;
	}
	case ::eTriggerPhantomShape_Box:
	{
		SlSimdMath::SlVector4 size;
		SlSimdMath::SlVec(definition->m_widthRadius, definition->m_height, definition->m_depth, 0.0f).Store(size);
		shape = SlCollShapeBox::CreateBox(size);
		break;
	}
	case ::eTriggerPhantomShape_CylinderX:
	case ::eTriggerPhantomShape_CylinderY:
	case ::eTriggerPhantomShape_CylinderZ:
	{
		const int axis = static_cast<int>(m_kind) - ::eTriggerPhantomShape_CylinderX;
		SlCollShapeCylinder* const cylinder = SlPhysicsAllocator::Construct<SlCollShapeCylinder >();
		const float height = definition->m_height;
		cylinder->m_axis = axis;
		cylinder->m_radius = definition->m_widthRadius;
		cylinder->m_halfHeight = static_cast<float>(height * 0.5);
		shape = cylinder;
		break;
	}
	default:
		shape = m_pShape;
		break;
	}
	m_pShape = shape;
	m_pShape->SetAllShapesCollisionType(0x1000);
	m_pShape->m_collisionFlags = CollisionTypes_Racer | CollisionTypes_Weapon;
	if (m_pPhantom != 0)
	{
		m_pPhantom->SetShape(m_pShape);
	}
	m_pPhantom->SetWorldTransform(m_world);
	world->Add(m_pPhantom);
}

void TriggerPhantomInstanceNode::SetupShape()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const TriggerPhantomDefinitionNode* const definition = static_cast<const TriggerPhantomDefinitionNode*>(m_pDefinition.Get());
		if (definition != 0)
		{
			UpdateShape(definition->m_shape);
		}
	}
	SlCollisionPhantom* const object = m_pPhantom;
	if (object == 0 || object->m_pListener != 0)
	{
		return;
	}
	object->m_debugColour = SlColourStatic<SlColourRGBA>::ORANGE.m_packed | 0x7F;
	m_pPhantom->SetName("Trigger Phantom Collision");
	m_listener.m_pObject = this;
	TriggerPhantomCollisionListener* const listener = &m_listener;
	m_pPhantom->SetCollisionListener(listener);
	m_pPhantom->SetCollisionType(CollisionTypes_Trigger);
	m_pPhantom->SetCollisionFlags(CollisionTypes_Racer | CollisionTypes_Weapon);
	SlCollShape* const shape = m_pPhantom->m_pShape;
	if (shape != 0)
	{
		shape->SetAllShapesCollisionType(0x1000);
		shape->m_collisionFlags = CollisionTypes_Racer | CollisionTypes_Weapon;
	}
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.AddCollidablePhantom(
			NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, listener, 0, 0,
			g_TriggerPhantom_NetCollisionKey, m_uid);
	}
}

void TriggerPhantomInstanceNode::OnDelete()
{
	SlCollisionPhantom* const object = m_pPhantom;
	if (object != 0 && object->m_pWorld != 0)
	{
		object->m_pWorld->Remove(object);
	}
	while (m_pPhantom->m_pWorld != 0)
	{
		SwitchToThread();
	}
	m_pShape = 0;
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.RemoveCollidablePhantom(
			NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, &m_listener, 0);
	}
	if (m_pTracker != 0)
	{
		delete m_pTracker;
		m_pTracker = 0;
	}
	if (m_pPredictionTarget != 0)
	{
		delete m_pPredictionTarget;
		m_pPredictionTarget = 0;
	}
	TriggerPhantomCollisionListener* const listener = &m_listener;
	listener->~TriggerPhantomCollisionListener();
	if (m_pPhantom != 0)
	{
		delete m_pPhantom;
	}
	m_pPhantom = 0;
	m_pCameo = 0;
	SeInstanceNode::OnDelete();
	m_pPrediction = static_cast<SeNodeBase*>(0);
}

int TriggerPhantomInstanceNode::OnPostLoadResolve()
{
	if (SeInstanceTransformNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	m_predictionFound = 0;
	unsigned int linked = 1;
	if (static_cast<int>(TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_enabled) == 0)
	{
		for (int i = 0; i < 8; ++i)
		{
			SePtr<SeNodeBase >& link = m_links[i];
			const unsigned int uid = m_linkUids[i];
			if (link.Get() == 0 && uid != 0)
			{
				link = SeApp::ms_pSingleton->FindNodeByUid(uid, 1, 1);
				linked &= link.Get() != 0 ? 1u : 0u;
			}
		}
	}
	if (m_flags == 0)
	{
		m_flags = TriggerPhantomInstanceNode::kFlag_Car | TriggerPhantomInstanceNode::kFlag_Boat | TriggerPhantomInstanceNode::kFlag_Plane;
	}
	SetupShape();
	SetupNavObject();
	if (linked != 0 && SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		TriggerPhantomAttachedFlags& attached = m_attachedBits;
		if (!attached.m_bBoostPad)
		{
			linked &= AttachBoostPadParticleSystems();
			attached.m_bBoostPad = linked;
		}
		if (!attached.m_bPursuitHeart)
		{
			linked &= AttachPursuitHeartParticleSystems();
			attached.m_bPursuitHeart = linked;
		}
	}
	return linked;
}

struct TriggerPhantomNavInfo
{
	unsigned int m_messageHash;
	int m_trackerKind;
	unsigned int m_trackerFlags;
	float m_lateralOffset;
	int m_manageVisibility;
	int m_visibilityTeam;
	unsigned int m_visibilityFlags;
};
TriggerPhantomNavInfo g_TriggerPhantom_NavInfo[17] = {
	{ 0, -1, 0x102, 0.0f, 0, 3, 0 },
	{ HASH_NightsRing, 7, 0x2124, -100.0f, 0, 1, 1 },
	{ HASH_AirBoost, 7, 0x2124, -100.0f, 1, 1, 1 },
	{ HASH_BoostPad, 5, 0x1144, -60.0f, 0, 0, 1 },
	{ HASH_BoatBoostGate, 6, 0x1124, -60.0f, 1, 2, 1 },
	{ HASH_SpinOut, 1, 0x841, 250.0f, 0, 3, 0 },
	{ HASH_SpinOutHeavy, 1, 0x841, 250.0f, 0, 3, 0 },
	{ HASH_Squash, 1, 0x841, 250.0f, 0, 3, 0 },
	{ HASH_SquashHeavy, 1, 0x841, 250.0f, 0, 3, 0 },
	{ HASH_SlowdownShunt, 1, 0x841, 250.0f, 0, 3, 0 },
	{ HASH_SlowdownShuntLight, 1, 0x841, 250.0f, 0, 3, 0 },
	{ HASH_AiObstacle, 11, 0x141, 300.0f, 0, 3, 0 },
	{ HASH_TransformCar, 12, 0x102, 0.0f, 1, 0, 5 },
	{ HASH_TransformBoat, 12, 0x102, 0.0f, 1, 2, 5 },
	{ HASH_TransformPlane, 12, 0x102, 0.0f, 1, 1, 5 },
	{ HASH_Respot, 13, 0x102, 0.0f, 0, 3, 0 },
	{ HASH_AiGenericTarget, 15, 0x1144, -60.0f, 0, 3, 0 }
};            // 0x00BC0E90

SePtr<SeGraphNode > SeGraphNode::GetFirstChild()
{
	return SePtr<SeGraphNode >(m_pFirstChild);
}

SeGraphNode* SeGraphNode::FindNodeWithTag(const char* tag)
{
	const char* name = m_pTag;
	if (name == 0)
	{
		name = "NoTag";
	}
	if (_stricmp(name, tag) == 0)
	{
		return this;
	}
	SeGraphNode* found = 0;
	if (m_pNextSibling != 0)
	{
		found = m_pNextSibling->FindNodeWithTag(tag);
		if (found != 0)
		{
			return found;
		}
	}
	if (m_pFirstChild != 0)
	{
		found = m_pFirstChild->FindNodeWithTag(tag);
	}
	return found;
}

SePtr<SeGraphNode > SeGraphNode::FindChildWithTag(const char* tag)
{
	if (tag != 0 && GetFirstChild().Get() != 0)
	{
		return SePtr<SeGraphNode >(GetFirstChild().Get()->FindNodeWithTag(tag));
	}
	return SePtr<SeGraphNode >();
}

SePtr<SeGraphNode > SeGraphNode::FindNodeByName(const char* text)
{
	if (text != 0 && GetFirstChild().Get() != 0)
	{
		return SePtr<SeGraphNode >(static_cast<SeGraphNode*>(GetFirstChild().Get())->FindNodeContaining(text));
	}
	return SePtr<SeGraphNode >();
}

void TriggerPhantomInstanceNode::UpdateRacingLineTracker(unsigned int force)
{
	if (m_predictionFound == 0 && RaceHandler::m_pTrack != 0)
	{
		// the finder's node held as the entity it was asked for (a converting copy)
		const SePtr<SeInstanceEntityNode > entity = static_cast<SeGraphNode*>(this)->FindFirstDecendantInternalThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI);
		if (entity.Get() != 0)
		{
			// the table entry for the phantom's messages (0, the empty entry, when none matches)
			unsigned int index = 0;
			for (unsigned int i = 0; i != 17; ++i)
			{
				unsigned int slot = 0;
				while (slot != 8 && g_TriggerPhantom_NavInfo[i].m_messageHash != m_messageHashes[slot])
				{
					++slot;
				}
				if (slot < 8)
				{
					index = i;
					if (i != 0)
					{
						break;
					}
				}
			}
			const TriggerPhantomNavInfo& info = g_TriggerPhantom_NavInfo[index];
			if (info.m_manageVisibility != 0)
			{
				EntityVisibilityManager::ms_Singleton.AddEntity(static_cast<SeNodeBase*>(entity.Get()), info.m_visibilityTeam, info.m_visibilityFlags, 0);
			}
		}
		m_pPrediction = SePtr<SeNodeBase >(FindChildWithTag("Prediction"));
		// the member is read again at the test and for the position (after the tracker's allocation)
		if (m_pPrediction.Get() != 0)
		{
			if (m_pPredictionTarget == 0)
			{
				NavRacingLineTracker* const tracker = new (0x10) NavRacingLineTracker();
				m_pPredictionTarget = tracker;
			}
			if (m_pPredictionTarget != 0)
			{
				m_pPredictionTarget->UpdatePosition(static_cast<SeInstanceTransformNode*>(m_pPrediction.Get())->m_world.row[3], 0);
			}
		}
		m_predictionFound = 1;
	}
	NavRacingLineTracker* tracker = m_pTracker;
	if (tracker == 0 || ((tracker->m_navObjectInfo.m_flags & 0x100) != 0 && force == 0 && tracker->m_location.m_pLine != 0))
	{
		return;
	}
	tracker->UpdatePosition(m_world.row[3], 0);
	tracker = m_pTracker;
	if (tracker->m_location.m_across < 0.0f || tracker->m_location.m_across > 1.0f)
	{
		tracker->m_lookAhead = 4;
		m_pTracker->m_targetWaypoint = 0xFFFFFFFF;
	}
	tracker = m_pTracker;
	if (tracker->m_location.m_pLine == 0 || tracker->m_location.m_pLink == 0 || (tracker->m_navObjectInfo.m_flags & 0x2000) != 0)
	{
		return;
	}
	const Siff::NavData::NavWaypointLink* const segment = tracker->m_location.m_pLink;
	if ((segment->m_pFrom->m_lineFlags & 8) == 0)
	{
		const Siff::NavData::NavRacingLine* const line = tracker->m_location.m_pLine;
		if (line != 0)
		{
			SlSimdMath::SlVector4 point;
			line->GetPosition(tracker->m_location.m_segment, tracker->m_location.m_across, tracker->m_location.m_along, &point);
			tracker->UpdatePosition(point, 1);
		}
	}
}

void TriggerPhantomInstanceNode::SetupNavObject()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const TriggerPhantomDefinitionNode* const definition = static_cast<const TriggerPhantomDefinitionNode*>(m_pDefinition.Get());
	if (definition == 0 || m_pTracker != 0)
	{
		return;
	}
	// the table entry for the phantom's messages (0, the empty entry, when none matches)
	unsigned int index = 0;
	for (unsigned int i = 0; i != 17; ++i)
	{
		unsigned int slot = 0;
		while (slot != 8 && g_TriggerPhantom_NavInfo[i].m_messageHash != m_messageHashes[slot])
		{
			++slot;
		}
		if (slot < 8)
		{
			index = i;
			if (i != 0)
			{
				break;
			}
		}
	}
	const TriggerPhantomNavInfo& info = g_TriggerPhantom_NavInfo[index];
	NavRacingLineTracker* const created = new (0x10) NavRacingLineTracker();
	m_pTracker = created;
	NavObjectInfo& object = m_pTracker->m_navObjectInfo;
	object.m_type = info.m_trackerKind;
	object.m_flags = info.m_trackerFlags;
	object.m_radius = definition->m_widthRadius + 0.5f;
	object.m_cluster14 = 0;
	object.m_distanceBehind = 0.0f;
	object.m_distanceAhead = 250.0f;
	object.m_priority = info.m_lateralOffset;
	object.m_cluster18 = 0;
	object.m_cluster1C = 0;
	object.m_lookRange = 40.0f;
	m_pTracker->m_heightLimit = 200.0f;
	m_pTracker->m_lookAhead = 4;
	UpdateRacingLineTracker(1);
	if (m_pTracker != 0 && info.m_manageVisibility != 0)
	{
		const SePtr<SeNodeBase > entity(static_cast<SeNodeBase*>(static_cast<SeGraphNode*>(this)->FindAncestorThatDerivesFrom(SeInstanceEntityNode::m_SE_RTTI)));
		if (entity.Get() != 0)
		{
			EntityVisibilityManager::ms_Singleton.AddEntity(entity.Get(), 3, 1, 0);
		}
	}
}

unsigned int TriggerPhantomInstanceNode::AttachBoostPadParticleSystems()
{
	using namespace SlSimdMath;
	unsigned int attached = 1;
	for (unsigned int slot = 0; slot < 8; ++slot)
	{
		if (m_messageHashes[slot] != HASH_BoostPad)
		{
			continue;
		}
		attached = 0;
		if (m_pFirstChild == 0)
		{
			continue;
		}
		static const unsigned int s_boostGlowHash = TriggerPhantom_GetBoostGlowHash();   // 0x00EECA94 (guard 0x00EECA98 bit 0)
		SePtr<SeInstanceTransformNode > glow;
		if (TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_pParticleCloner->Instance(s_boostGlowHash, glow, static_cast<SeInstanceNode*>(this)))
		{
			if (static_cast<SeGraphNode*>(this)->FindNodeByName("boostpadlandx3").Get() != 0)
			{
				const SlVec s0 = SlVec(kGlowScale[0]);
				const SlVec s1 = SlVec(kGlowScale[1]);
				const SlVec s2 = SlVec(kGlowScale[2]);
				const SlVec s3 = SlVec(kGlowScale[3]);
				SeInstanceTransformNode* const node = glow.Get();
				node->SignalDirty();
				node->m_bLocalChanged = 1;
				SlMatrix4& local = node->m_local;
				const SlVec l0 = Transform(s0, local);
				const SlVec l1 = Transform(s1, local);
				const SlVec l2 = Transform(s2, local);
				const SlVec l3 = Transform(s3, local);
				l0.Store(local.row[0]);
				l1.Store(local.row[1]);
				l2.Store(local.row[2]);
				l3.Store(local.row[3]);
			}
			attached = 1;
		}
	}
	return attached;
}

unsigned int TriggerPhantomInstanceNode::AttachPursuitHeartParticleSystems()
{
	unsigned int attached = 1;
	for (unsigned int slot = 0; slot < 8; ++slot)
	{
		if (m_messageHashes[slot] != HASH_CollectAnObject)
		{
			continue;
		}
		attached = 0;
		if (m_pFirstChild == 0)
		{
			continue;
		}
		if (static_cast<SeGraphNode*>(this)->FindNodeByName("se_entity_root_heart").Get() == 0)
		{
			attached = 1;
			continue;
		}
		if (!g_PickupLightHashSet)
		{
			g_PickupLightHashSet = true;
			const char* const name = "SeDefinitionParticleSystem_PickupLight_01";
			g_PickupLightHash = kFnvOffsetBasis;
			for (unsigned int i = 0; i < 0x29; ++i)
			{
				g_PickupLightHash = g_PickupLightHash * 0x1000193 ^ static_cast<int>(name[i]);
			}
		}
		const SePtr<SeDefinitionNode > definition(SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_PickupLightHash).Get());
		if (definition.Get() != 0)
		{
			const SePtr<SeInstanceNode > light(definition.Get()->Instance(0, 0, 1).Get());
			if (light.Get() != 0)
			{
				AddChildTail(SePtr<SeGraphNode >(light.Get()));
			}
			attached = 1;
		}
	}
	return attached;
}

void TriggerPhantomCollisionListener::OnAddResult(const SlCollisionResultInfo& result)
{
	if ((m_pObject->m_flags & TriggerPhantomInstanceNode::kFlag_CheckingPairs) == 0)
	{
		return;
	}
	const SlBody* const bodyA = static_cast<const SlCollisionObject*>(result.m_pObjectA)->GetAsPhysicsBody();
	const SlBody* const bodyB = static_cast<const SlCollisionObject*>(result.m_pObjectB)->GetAsPhysicsBody();
	const SlBody* body = 0;
	if (bodyA != 0 && (bodyA->m_pShape->m_collisionType & CollisionTypes_Racer) != 0)
	{
		body = bodyA;
	}
	else if (bodyB != 0 && (bodyB->m_pShape->m_collisionType & CollisionTypes_Racer) != 0)
	{
		body = bodyB;
	}
	if (body != 0)
	{
		for (int i = 0; i < 10; ++i)
		{
			if (RaceHandler::m_ppCar != 0 && 0 <= i && i < RaceHandler::m_iNumCarsInRace)
			{
				Racer* const racer = RaceHandler::m_ppCar[i];
				if (racer != 0 && racer->GetPhysicsBody() == body)
				{
					m_pObject->SendMessageToRacer(racer);
				}
			}
		}
		return;
	}
	TriggerPhantomInstanceNode* const phantom = m_pObject;
	if ((phantom->m_racerHitMask & TriggerPhantomInstanceNode::kHitMask_Weapons) != 0)
	{
		return;
	}
	SlCollisionObject* object;
	if ((result.m_pShapeA->m_collisionType & CollisionTypes_Weapon) != 0)
	{
		object = result.m_pObjectA;
	}
	else if ((result.m_pShapeB->m_collisionType & CollisionTypes_Weapon) != 0)
	{
		object = result.m_pObjectB;
	}
	else
	{
		return;
	}
	if (object == 0)
	{
		return;
	}
	// a weapon's collision object reports to its weapon's collision listener
	WeaponObjectCollision* const listener = static_cast<WeaponObjectCollision*>(object->m_pListener);
	if (listener == 0)
	{
		return;
	}
	WeaponObject* const weapon = listener->m_pWeapon;
	Racer* const owner = weapon->m_pOwnerRacer;
	if (owner != 0 && owner->IsLocallyControlled() != 0 && (phantom->m_flags & TriggerPhantomInstanceNode::kFlag_Weapon) != 0)
	{
		NetCollisionManager* const net = &RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager;
		net->SendNetMessage_PhantomCollision(NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, this,
			net->GetWeaponNetCollidableType(weapon), listener);
	}
}

void TriggerPhantomInstanceNode::HandleWeaponCollision(WeaponObject* weapon)
{
	if (weapon == 0)
	{
		return;
	}
	const Racer* const owner = weapon->m_pOwnerRacer;
	const int index = owner != 0 ? owner->m_index : 0;
	m_racerHitMask = 1u << (index + TriggerPhantomInstanceNode::kHitMask_WeaponShift);
	weapon->HandleCollisionWithTriggerPhantom(this);
	CameoObjectInstanceNode* const cameo = m_pCameo;
	if (cameo != 0)
	{
		MessageReceiver* const receiver = cameo->GetBehaviour();
		Message* const sent = ::MessageManager::Send(MSG_REMOTE_HIT_CAMEO, 0, receiver, 0, 1);
		sent->m_pPayloadRacer = 0;
	}
}

// Construction: an instance node starts with a new collision phantom (0x160 bytes), an empty collision listener, no
// shape, no messages and no linked node uids, every lap enabled (four words), no leader condition, no count limit, every
// vehicle kind (7), no trackers or prediction node and a render mask of all six bits (0x3F). A definition node starts with
// a unit size. A camera shake instance (0xD0 bytes) holds an impact definition and clears the words that follow it.
// Instancing a definition creates the instance node (named, or with the definition's own name and timestamp), sets it
// from the definition (through its virtual call, and for a phantom the transform data) and, for a phantom, sets up its
// shape.
TriggerPhantomInstanceNode::TriggerPhantomInstanceNode()
{
	SlCollisionPhantom* const phantom = new (0x10) SlCollisionPhantom();
	m_pPhantom = phantom;
	new (&m_listener) TriggerPhantomCollisionListener();
	m_racerHitMask = 0;
	m_previousRacerHitMask = 0;
	m_kind = ::eTriggerPhantomShape_Sphere;
	m_pShape = 0;
	for (int i = 0; i < 8; ++i)
	{
		m_messageHashes[i] = 0;
		m_linkUids[i] = 0;
	}
	for (int i = 0; i < 4; ++i)
	{
		m_lapEnabled[i] = 1;
	}
	m_leaderCondition = Leader_NA;
	m_numActivations = 0;
	m_flags = TriggerPhantomInstanceNode::kFlag_Car | TriggerPhantomInstanceNode::kFlag_Boat | TriggerPhantomInstanceNode::kFlag_Plane;
	m_pTracker = 0;
	m_predictionFound = 0;
	m_predictionTime = 0.0f;
	m_pPrediction = static_cast<SeNodeBase*>(0);
	m_pPredictionTarget = 0;
	m_triggeredRacers = 0;
	m_allowedRacers = kAllRacers;
	m_pCameo = 0;
}

// TriggerPhantomDefinitionNode() is defined in the SE_RTTI part of this file (TriggerPhantomNode_SE_RTTI.cpp; inlined by SeCreateObject / SePlacementNew)

SePtr<SeInstanceNode > TriggerPhantomDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	instance = name != 0
		? SeCreateNode<TriggerPhantomInstanceNode>(this, name)
		: SeCreateNode<TriggerPhantomInstanceNode>(this, GetName(), m_uid);
	TriggerPhantomInstanceNode* const created = static_cast<TriggerPhantomInstanceNode*>(instance.Get());
	InstanceDataAndHeirarchy(created, parent, flags);
	InstanceData(created);
	created->SetupShape();
	return SePtr<SeInstanceNode >(created);
}

SePtr<SeInstanceNode > CameraShakeParamsDef::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	CameraShakeParamsInstance* const created = name != 0
		? SeCreateNode<CameraShakeParamsInstance>(this, name)
		: SeCreateNode<CameraShakeParamsInstance>(this, GetName(), m_uid);
	instance = created;
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

int CameraShakeParamsInstance::OnCreatedObjectFromFile()
{
	return 1;
}

int TriggerPhantomDefinitionNode::OnReset()
{
	return 1;
}

void CameraShakeParamsDef::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}
