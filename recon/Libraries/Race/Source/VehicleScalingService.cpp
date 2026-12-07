// The service scales a racer's render matrix. Normally by its own three factors (1 unless CustomScaleModify changed
// them); when the world's mode word is 1, racers that are not attached to a viewport are also scaled up with the squared
// distance to the camera of the first viewport racer, from 1 at MinDist to MaxScale at MaxDist, using the
// VehicleScalingSetup parameters of their vehicle type (0 car, 1 plane, 2 boat, the order of the three ScaleParams).
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/RacingGame/GameCameraChase.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "SlPhysics/Common/SlXML.h"
#include "VehicleScalingService.h"
#include "World.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ScaleParams.h"
#include "VehicleScalingSetup_functions.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;
class SlXMLAttribute;

using SlSimdMath::SlMatrix4;
using SlSimdMath::SlVector4;

VehicleScalingSetup::ScaleParams g_VehicleScalingParams[3] = {
	{ 0, 2.0f, 40.0f, 100.0f },
	{ 0, 2.0f, 40.0f, 100.0f },
	{ 0, 2.0f, 40.0f, 100.0f }
};          // 0x00B8EDAC
unsigned int g_VehicleScalingDebugText = 0u;              // 0x00B8EDDC

namespace
{
	const int kDistanceScaleViews = 1;                      // distance scaling only with one view
	const unsigned int kNumVehicleTypes = 3;

	const float kXmlMaxScale = 10.0f;
	const float kXmlMaxDist = 1000.0f;
	const float kXmlStep = 0.01f;
}

void VehicleScalingService::InitialiseService()
{
	m_pViewportRacer = 0;
	if (m_bEnabled == 0)
	{
		m_bEnabled = 1;
	}
}

void VehicleScalingService::CustomScaleModify(float x, float y, float z)
{
	m_scaleX = x;
	m_scaleY = y;
	m_scaleZ = z;
}

VehicleScalingService::VehicleScalingService()
{
	m_scaleX = 1.0f;
	m_scaleY = 1.0f;
	m_pRacer = 0;
	m_bEnabled = 0;
	m_scaleZ = 1.0f;
	m_pViewportRacer = 0;
}

VehicleScalingService::~VehicleScalingService()
{
}

// ApplyScale: the diagonal scale matrix is put through the SSE SlMatrix4 product into the matrix; scaling the first three
// rows is the same arithmetic without the multiplications by zero.
// Identifiers that are not from the matched symbols are descriptive guesses: ApplyScale and SlMinFloat
// (w31.manual.csv), the member names (w31.overrides.csv), the g_VehicleScaling* globals, the k* constants and the locals.
void VehicleScalingService::ApplyScale(SlMatrix4& matrix)
{
	Racer* racer = m_pRacer;
	if (racer == 0 || m_bEnabled == 0 || RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		return;
	}
	if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse != kDistanceScaleViews)
	{
		SlSimdMath::MultiplyN(SlSimdMath::SlMatN(SlSimdMath::SlVec(_mm_setr_ps(m_scaleX, 0.0f, 0.0f, 0.0f)), SlSimdMath::SlVec(_mm_setr_ps(0.0f, m_scaleY, 0.0f, 0.0f)),
			SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, m_scaleZ, 0.0f)), SlSimdMath::SlVec(SlSimdMath::cWAxis)), matrix)
			.Store(matrix);     // a scale matrix times the matrix
		return;
	}

	const unsigned int vehicleType = static_cast<unsigned int>(racer->m_driveMode);
	if (vehicleType > kNumVehicleTypes - 1)
	{
		SlDebugPrintfNoLevel("Unable to apply vehicle scaling - invalid vehicle type\n");
		return;
	}
	if (m_pViewportRacer == 0)
	{
		const int numRacers = RaceHandler::m_iNumActiveRacers;
		for (int i = 0; i < numRacers; ++i)
		{
			Racer* const car = RaceHandler::GetCar(i);
			if (car != 0 && static_cast<int>(car->m_view) == 0)
			{
				m_pViewportRacer = car;
				break;
			}
		}
		racer = m_pRacer;
	}
	if (m_pViewportRacer == 0)
	{
		SlDebugPrintfNoLevel("Unable to apply vehicle scaling - no racer attached to a viewport\n");
		return;
	}

	const VehicleScalingSetup::ScaleParams& params = g_VehicleScalingParams[vehicleType];
	if (params.m_bEnabled == 0 || racer->m_view != Racer::kNoView)
	{
		return;
	}
	const GameCamera* const cameras = m_pViewportRacer->m_pGameCamera;
	const float minDistSq = params.m_minDist * params.m_minDist;
	const ::SlCameraBase* const camera = cameras->m_pCameras[cameras->m_type];
	float maxDistSq = params.m_maxDist * params.m_maxDist;
	const SlVector4& position = racer->GetPhysPosition();
	const SlVector4& cameraPosition = camera->m_info.m_position;
	const SlSimdMath::SlVec d = SlSimdMath::SlVec(cameraPosition) - position;
	float distSq = SlSimdMath::Dot3(d, d).X();
	const float clamped = SlMinFloat(&distSq, &maxDistSq);
	if (!(clamped < minDistSq))
	{
		const float scale = (clamped - minDistSq) / (maxDistSq - minDistSq) * (params.m_maxScale - 1.0f) + 1.0f;
		SlSimdMath::MultiplyN(SlSimdMath::SlMatN(SlSimdMath::SlVec(_mm_setr_ps(scale * m_scaleX, 0.0f, 0.0f, 0.0f)), SlSimdMath::SlVec(_mm_setr_ps(0.0f, m_scaleY * scale, 0.0f, 0.0f)),
			SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, scale * m_scaleZ, 0.0f)), SlSimdMath::SlVec(SlSimdMath::cWAxis)), matrix)
			.Store(matrix);     // a scale matrix times the matrix
	}
}

void VehicleScalingSetup::ScaleParams::Serialise(SlXMLAttribute* attribute, unsigned int flags, const char* name)
{
	SlXML::AccessGap(attribute, name, flags);
	SlStringT<char> label;
	label.Sprintf("%s_Enabled", name);
	SlXML::AccessBool(attribute, label.GetLength() != 0 ? label.m_pData : g_pEmptyString, &m_bEnabled, flags);
	label.Sprintf("%s_MaxScale", name);
	SlXML::AccessF32(attribute, label.GetLength() != 0 ? label.m_pData : g_pEmptyString, &m_maxScale, flags, 0.0f, kXmlMaxScale, kXmlStep);
	label.Sprintf("%s_MinDist", name);
	SlXML::AccessF32(attribute, label.GetLength() != 0 ? label.m_pData : g_pEmptyString, &m_minDist, flags, 0.0f, kXmlMaxDist, kXmlStep);
	label.Sprintf("%s_MaxDist", name);
	SlXML::AccessF32(attribute, label.GetLength() != 0 ? label.m_pData : g_pEmptyString, &m_maxDist, flags, 0.0f, kXmlMaxDist, kXmlStep);
}

void VehicleScalingSetup::Serialise(SlXMLAttribute* attribute, unsigned int flags)
{
	SlXML::AccessGap(attribute, "Debug", flags);
	SlXML::AccessBool(attribute, "DebugText", &g_VehicleScalingDebugText, flags);
	g_VehicleScalingParams[0].Serialise(attribute, flags, "Car");
	g_VehicleScalingParams[2].Serialise(attribute, flags, "Boat");
	g_VehicleScalingParams[1].Serialise(attribute, flags, "Plane");
}

void VehicleScalingService::OnMsg(Message*)
{
}

void VehicleScalingService::UpdateService(float)
{
}

void VehicleScalingService::Render()
{
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void VehicleScalingService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}
