#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "TrafficManager.h"
#include "SeCore/Common/SeCreateNode.h"
#include "GenHashTable_GameHashes.h"
#include "SeCore/Common/SeNodeBase.h"
#include "World.h"
#include "SeUtils/Common/SeSpline.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "Libraries/Race/Source/RacingGame/Traffic.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeWindow.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "TrackManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "GameDatabase.h"
#include "SlMaths/Common/SlVector4.h"
#include "SuMTRand.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "VehicleAudioTweaks.h"

class SeMenu;

// the definition node's constructor: SeDefinitionNode's
TrafficManagerDefinitionNode::TrafficManagerDefinitionNode()
{
}

SE_RTTI* TrafficManagerDefinitionNode::GetSE_RTTI() const
{
	return &TrafficManagerDefinitionNode::m_SE_RTTI;
}

SE_RTTI* TrafficManagerDefinitionNode::GetSE_RTTIPtr() const
{
	return &TrafficManagerDefinitionNode::m_SE_RTTI;
}

int TrafficManagerDefinitionNode::OnReset()
{
	return 1;
}

void TrafficManagerDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int TrafficManagerInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

int TrafficManagerDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int TrafficManagerDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TrafficManagerDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

TrafficManagerDefinitionNode::~TrafficManagerDefinitionNode()
{
}

SeManagerBase* TrafficManagerDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void TrafficManagerInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Spline", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_spline, 1, -1, -1, 0);
	attributes->AddChild("SplineHash", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_splineHash, 1, -1, -1, 0);
	attributes->AddChild("Speed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_speed, 1, -1, -1, 0);
	attributes->AddChild("RoadWidth", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_roadWidth, 1, -1, -1, 0);
	attributes->AddChild("MaxTraffic", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_maxTraffic, 1, -1, -1, 0);
}

// the world knows its traffic manager and the node stops waiting (SeNodeBaseFlag_NoUpdateCallback).
int TrafficManagerInstanceNode::OnCreate()
{
	if (RaceHandler::m_pWorld != 0)
	{
		RaceHandler::m_pWorld->m_pTrafficManager = this;
	}
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// Everything the node made goes: each traffic car's (empty) clean up, the cars, the phantom list and the
// spline; then the instance node's own.
void TrafficManagerInstanceNode::OnDelete()
{
	for (unsigned int i = 0; i < m_maxTraffic; ++i)
	{
		m_pTrafficCars[i].Destroy();
	}
	delete[] m_pTrafficCars;
	m_pTrafficCars = 0;
	delete[] m_pPhantoms;
	m_pPhantoms = 0;
	m_spline = 0;
	SeInstanceNode::OnDelete();
}

void TrafficManagerInstanceNode::Init()
{
	if (m_setUp != 0 || RaceHandler::m_pWorld == 0 || RaceHandler::m_pWorld->m_pTrackManager->m_pTrack == 0)
	{
		return;
	}
	m_setUp = 1;
	const TrackInfo* const info = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo;
	int kindCount = 3;
	int outRun = 0;
	if (info != 0 && info->m_nameHash == HASH_outrun)
	{
		kindCount = 7;
		outRun = 1;
	}
	// the half sizes (x, y, z) of the vehicles: the Classic B bus, van and jeep, then the seven
	// OutRun vehicles
	SlSimdMath::SlVector4 sizes[10];
	SlSimdMath::SlVec(1.25f, 3.5f, 5.25f, 0.0f).Store(sizes[0]);
	SlSimdMath::SlVec(0.75f, 2.5f, 2.5f, 0.0f).Store(sizes[1]);
	const SlSimdMath::SlVec small(0.75f, 2.0f, 1.75f, 0.0f);
	small.Store(sizes[2]);
	small.Store(sizes[3]);
	small.Store(sizes[4]);
	small.Store(sizes[5]);
	small.Store(sizes[6]);
	small.Store(sizes[7]);
	small.Store(sizes[8]);
	small.Store(sizes[9]);
	const SlSimdMath::SlVector4* size = sizes;
	if (outRun == 1)
	{
		size = sizes + 3;
	}
	m_pPhantoms = new TriggerPhantomDefinitionNode * [kindCount];
	for (int i = 0; i < kindCount; ++i)
	{
		m_pPhantoms[i] = SeCreateNode<TriggerPhantomDefinitionNode>();
		m_pPhantoms[i]->m_widthRadius = size[i].X();
		m_pPhantoms[i]->m_height = size[i].Y();
		m_pPhantoms[i]->m_depth = size[i].Z();
		m_pPhantoms[i]->m_shape = eTriggerPhantomShape_Box;
	}

	m_pTrafficCars = new (16) Traffic[m_maxTraffic];
	for (unsigned int i = 0; i < m_maxTraffic; ++i)
	{
		const unsigned int kind = i % kindCount;
		m_pTrafficCars[i].Init(m_pPhantoms[kind]->m_uid, 1);
		float offset;
		if (info != 0 && info->m_nameHash == HASH_outrun)
		{
			m_roadWidth = 6.0f;
			offset = RandNet.genrand_f32(-6.0f, 6.0f);
		}
		else
		{
			const float lanes[4] = { -7.75f, -2.75f, 2.75f, 7.75f };
			offset = lanes[RandNet.genrand_u32() & 3];
		}
		const float along = static_cast<float>(i) / static_cast<float>(m_maxTraffic);
		m_pTrafficCars[i].SpawnSpline(kind, offset, m_speed, along, m_spline.Get(), outRun);
	}
}

// No spline, no cars yet: ten at most, at speed 5 on a road 5 wide.
TrafficManagerInstanceNode::TrafficManagerInstanceNode()
{
	m_setUp = 0;
	m_spline = 0;
	m_pPhantoms = 0;
	m_pTrafficCars = 0;
	m_maxTraffic = 10;
	m_speed = 5.0f;
	m_roadWidth = 5.0f;
}

SE_RTTI* TrafficManagerInstanceNode::GetSE_RTTI() const
{
	return &TrafficManagerInstanceNode::m_SE_RTTI;
}

SE_RTTI* TrafficManagerInstanceNode::GetSE_RTTIPtr() const
{
	return &TrafficManagerInstanceNode::m_SE_RTTI;
}

int TrafficManagerInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int TrafficManagerInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TrafficManagerInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* TrafficManagerInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

TrafficManagerInstanceNode::~TrafficManagerInstanceNode()
{
	m_spline = 0;
	m_pPhantoms = 0;
	m_pTrafficCars = 0;
}

void TrafficManagerInstanceNode::OnUpdate()
{
	if (RaceHandler::m_eRaceType == eRaceType_Challenge || RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		return;
	}
	Init();
	if (m_pTrafficCars == 0 || RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0 || *RaceHandler::m_ppCar == 0)
	{
		return;
	}
	// not in the original: the engines' sounds, started and faded here, need a slower tick (60 Hz: Wwise's frames,
	// about 21 ms)
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_maxTraffic; ++i)
	{
		if (m_pTrafficCars[i].m_active == 0)
		{
			continue;
		}
		const SlSimdMath::SlVec at(m_pTrafficCars[i].m_frame.row[3]);
		const Racer* const first = RaceHandler::GetCar(0);
		if (first == 0)  // not in the original: the test
		{
			break;
		}
		const SlSimdMath::SlVec racer(first->GetPhysPosition());
		m_pTrafficCars[i].PlayEngineAudio(SlSimdMath::LengthSq3(at - racer).X() <SlSimdMath::SlVec::Splat(40000.0f).X());
	}
}

void TrafficManagerInstanceNode::OnPostIntegrate(float dt)
{
	if (m_setUp == 0 || dt == 0.0f)
	{
		return;
	}
	SlSimdMath::SlVector4 viewers[5];
	int viewerCount = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0;
		if (racer == 0)  // not in the original: the test
		{
			continue;
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			viewerCount < 5)
		{
			viewers[viewerCount] = racer->GetPhysPosition();
			++viewerCount;
		}
	}
	if (RaceHandler::m_eRaceSituation != eRaceSituation_Racing && RaceHandler::m_pWorld->m_pCameraManager->GetViewportWindow(5).Get() != 0)
	{
		viewerCount = 1;
		viewers[0] = RaceHandler::m_pWorld->m_pCameraManager->GetViewportWindow(5)->m_pCamera->m_world.row[3];
	}
	for (unsigned int i = 0; i < m_maxTraffic; ++i)
	{
		Traffic& traffic = m_pTrafficCars[i];
		unsigned int nearViewer = 0;
		if (traffic.m_active != 0)
		{
			using namespace SlSimdMath;
			const SlVec at = traffic.m_frame.row[3];
			const SlVec nearSq = _mm_set_ss(90000.0f);
			for (int k = 0; k < viewerCount; ++k)
			{
				if (LengthSq3(SlVec(viewers[k]) - at).X() < nearSq.X())
				{
					nearViewer = 1;
					break;
				}
			}
		}
		traffic.UpdateSpline(dt, nearViewer);
	}
	if (RaceHandler::m_eRaceSituation > eRaceSituation_Racing)
	{
		for (unsigned int i = 0; i < m_maxTraffic; ++i)
		{
			m_pTrafficCars[i].SetActive(0);
		}
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// Resolving after load: without a spline yet but with its id, the spline is found
// by that id among every node (the application's lookup) and kept; then the instance
// node resolves.
int TrafficManagerInstanceNode::OnPostLoadResolve()
{
	int resolved = 0;
	if (m_spline.Get() == 0 && m_splineHash != 0)
	{
		m_spline = SePtr<SeInstanceSplineNode>(static_cast<SeInstanceSplineNode*>(SeApp::ms_pSingleton->FindNodeByUid(m_splineHash, 1, 1).Get()));
		if (m_spline.Get() != 0)
		{
			resolved = 1;
		}
	}
	return (SeInstanceNode::OnPostLoadResolve() != 0 && resolved != 0) ? 1 : 0;
}

// Resetting the traffic: the timer restarts and the graph node resets; with traffic cars
// each one is made active again and its visibility restored, and the manager is switched on
// (SeNodeBaseFlag_Enabled).
int TrafficManagerInstanceNode::OnReset()
{
	m_time = 0.0f;
	const int result = SeGraphNode::OnReset();
	if (m_pTrafficCars == 0)
	{
		return result;
	}
	for (unsigned int i = 0; i < m_maxTraffic; ++i)
	{
		m_pTrafficCars[i].SetActive(1);
		m_pTrafficCars[i].ResetVisibility();
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	return result;
}

SePtr<SeInstanceNode> TrafficManagerDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<TrafficManagerInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<TrafficManagerInstanceNode>(this, ownName, m_uid);
	}
	TrafficManagerDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}
