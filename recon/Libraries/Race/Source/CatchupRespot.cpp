#include "Libraries/Race/Source/CatchupRespot.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "GameEventTypeHashes.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "SuMTRand.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"

#include "GameInfo.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

CatchupRespotDefinitionNode::CatchupRespotDefinitionNode()
{
}

SE_RTTI* CatchupRespotDefinitionNode::GetSE_RTTI() const
{
	return &CatchupRespotDefinitionNode::m_SE_RTTI;
}

SE_RTTI* CatchupRespotDefinitionNode::GetSE_RTTIPtr() const
{
	return &CatchupRespotDefinitionNode::m_SE_RTTI;
}

int DistanceRespotInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

int CatchupRespotDefinitionNode::OnReset()
{
	return 1;
}

int DistanceRespotDefinitionNode::OnReset()
{
	return 1;
}

void CatchupRespotDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

void DistanceRespotDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int CatchupRespotInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

int CatchupRespotDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int CatchupRespotDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CatchupRespotDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

CatchupRespotDefinitionNode::~CatchupRespotDefinitionNode()
{
}

SE_RTTI* CatchupRespotInstanceNode::GetSE_RTTI() const
{
	return &CatchupRespotInstanceNode::m_SE_RTTI;
}

SE_RTTI* CatchupRespotInstanceNode::GetSE_RTTIPtr() const
{
	return &CatchupRespotInstanceNode::m_SE_RTTI;
}

int CatchupRespotInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int CatchupRespotInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CatchupRespotInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

DistanceRespotDefinitionNode::DistanceRespotDefinitionNode()
{
}

SE_RTTI* DistanceRespotDefinitionNode::GetSE_RTTI() const
{
	return &DistanceRespotDefinitionNode::m_SE_RTTI;
}

SE_RTTI* DistanceRespotDefinitionNode::GetSE_RTTIPtr() const
{
	return &DistanceRespotDefinitionNode::m_SE_RTTI;
}

int DistanceRespotDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DistanceRespotDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DistanceRespotDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

DistanceRespotDefinitionNode::~DistanceRespotDefinitionNode()
{
}

DistanceRespotInstanceNode::DistanceRespotInstanceNode()
{
	m_radius = 100;
	m_count = 0;
}

SE_RTTI* DistanceRespotInstanceNode::GetSE_RTTI() const
{
	return &DistanceRespotInstanceNode::m_SE_RTTI;
}

SE_RTTI* DistanceRespotInstanceNode::GetSE_RTTIPtr() const
{
	return &DistanceRespotInstanceNode::m_SE_RTTI;
}

int DistanceRespotInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DistanceRespotInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DistanceRespotInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* CatchupRespotDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeManagerBase* CatchupRespotInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeManagerBase* DistanceRespotDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeManagerBase* DistanceRespotInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

CatchupRespotInstanceNode::~CatchupRespotInstanceNode()
{
}

void CatchupRespotInstanceNode::RespotRacer(Racer* racer, NavRacingLineLocation* location)
{
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVec(location->m_position).Store(&position.X());
	SlSimdMath::SlVector4 crossSection;
	location->GetTrackUp(&crossSection);
	SlSimdMath::SlVector4 direction;
	location->GetTrackDir(&direction);
	if (&racer->m_lineTracker != 0)
	{
		racer->RequestRespot(RespotReason_OffTrack, m_driveMode, m_lap);
		racer->m_respotBlend = 1.0f;
		SlSimdMath::SlVec(position).Store(&racer->m_respotPosition.X());
		SlSimdMath::SlVec(crossSection).Store(&racer->m_respotAxisA.X());
		SlSimdMath::SlVec(direction).Store(&racer->m_respotAxisB.X());
		racer->m_respotGiven = 1;
	}
	else
	{
		racer->DoRespot(position, crossSection, direction, 1.0f, false, 9, -1, 3);
	}
}

DistanceRespotInstanceNode::~DistanceRespotInstanceNode()
{
}

void DistanceRespotInstanceNode::RespotRacer(Racer* racer)
{
	if (m_count == 0)
	{
		unsigned int count = 0;
		for (const SeGraphNode* child = m_pFirstChild; child != 0; child = child->m_pNextSibling)
		{
			++count;
		}
		m_count = count;
	}
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVec(m_world.row[3]).Store(&position.X());
	SlSimdMath::SlVector4 a;
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(&a.X());
	SlSimdMath::SlVector4 b;
	SlSimdMath::SlVec(g_SlVector4_XAxis).Store(&b.X());
	const unsigned int count = m_count;
	if (count != 0)
	{
		const unsigned int pick = RandGame.genrand_u32() % count;
		unsigned int index = 1;
		for (const SeGraphNode* child = m_pFirstChild; child != 0; child = child->m_pNextSibling, ++index)
		{
			if (index >= pick)
			{
				// the child spots are transform nodes: their position and two axes
				const SeInstanceTransformNode* const spot = static_cast<const SeInstanceTransformNode*>(child);
				SlSimdMath::SlVec(spot->m_world.row[3]).Store(&position.X());
				SlSimdMath::SlVec(spot->m_world.row[1]).Store(&a.X());
				SlSimdMath::SlVec(spot->m_world.row[2]).Store(&b.X());
				break;
			}
		}
	}
	racer->RequestRespot(RespotReason_OutOfBounds, ::eDriveMode_Any, 0xFFFFFFFF);
	racer->m_respotBlend = 1.0f;
	SlSimdMath::SlVec(position).Store(&racer->m_respotPosition.X());
	SlSimdMath::SlVec(a).Store(&racer->m_respotAxisA.X());
	SlSimdMath::SlVec(b).Store(&racer->m_respotAxisB.X());
	racer->m_respotGiven = 1;
}

void DistanceRespotInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("Respot_Radius", SeDataType(5, 0, 0x7FFFFFFF), &m_radius, 1, -1, -1, 0);
	child1->m_type.m_iMax = 10000;
}

// The catch-up instance constructor starts hidden (flag 1).
CatchupRespotInstanceNode::CatchupRespotInstanceNode()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	m_lap = 0;
	m_driveMode = ::eDriveMode_Car;
}

int CatchupRespotInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}

// CatchupRespotInstanceNode::OnUpdate: during the race (situation 4, not in hot lap, time attack
// or mode HASH_Versus) the node finds a racing line of its drive mode (plane lines 8, boat 0x20,
// car 0x10; retried with looser masks), measures its track distance from the start line of its
// lap and drive mode, and respots every racer still behind it (an earlier lap, or the same lap
// and less far along). The respotted racers are lined up down the racing line, 5 apart and
// alternately 3 to the left and right. Every update clears node flag 1.
void CatchupRespotInstanceNode::OnUpdate()
{
	const GameInfo* const game = RaceHandler::m_pCurrentGame;
	if ((game == 0 || (game->m_mode != HASH_HotLapWT && game->m_mode != HASH_HotLap && game->m_mode != HASH_Versus))
		&& RaceHandler::m_pWorld != 0 && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		NavRacingLineTracker tracker;
		unsigned int lines;
		switch (m_driveMode)
		{
		case ::eDriveMode_Plane:
			lines = Siff::NavData::NavRacingLine::eLineFlag_Plane;
			break;
		case ::eDriveMode_Boat:
			lines = Siff::NavData::NavRacingLine::eLineFlag_Boat;
			break;
		default:
			lines = Siff::NavData::NavRacingLine::eLineFlag_Car;
			break;
		}
		unsigned int otherLines = ~lines & (Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Car | Siff::NavData::NavRacingLine::eLineFlag_Boat);
		SlSimdMath::SlVector4 position;
		SlSimdMath::SlVec(m_world.row[3]).Store(&position.X());
		FindRacingLineParams params;
		SlSimdMath::SlVec(position).Store(&params.m_position.X());
		params.m_lineMask = lines;
		params.m_lineMaskPicked = lines;
		params.m_lineExcludeMask = otherLines;
		params.m_lineExcludeMaskPicked = otherLines;
		if (tracker.PickRandomSafeRacingLine(params) != 1)
		{
			otherLines = 0xFFFFFFFF;
			params.m_lineMask = lines;
			params.m_lineMaskPicked = lines;
			params.m_lineExcludeMask = otherLines;
			params.m_lineExcludeMaskPicked = otherLines;
			if (tracker.PickRandomSafeRacingLine(params) != 1)
			{
				params.m_lineMask = otherLines;
				params.m_lineMaskPicked = otherLines;
				tracker.PickRandomSafeRacingLine(params);
			}
		}
		tracker.UpdatePosition(position, 0);
		float distance = tracker.m_location.GetTrackDist();
		const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
		const float startLine = RaceHandler::m_pTrack->GetStartlineTrackDist(m_driveMode, m_lap);
		distance -= startLine;
		if (trackLength > 0.0f)
		{
			while (distance < 0.0f)
			{
				distance += trackLength;
			}
		}
		int respotted = 0;
		distance = trackLength * m_lap + distance;
		for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
		{
			Racer* const racer = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
			if (racer == 0)
			{
				continue;
			}
			RacerStats* const stats = racer->m_pRacerStats;
			if (stats->m_checkpoint >= 0)
			{
				const int lap = stats->m_beforeStartLine != 0 ? stats->m_currentLap - 1 : stats->m_currentLap;
				if (lap >= m_lap)
				{
					int currentLap = stats->m_currentLap;
					if (stats->m_beforeStartLine != 0)
					{
						--currentLap;
					}
					if (currentLap != m_lap)
					{
						continue;
					}
					const float along = stats->GetCurrentTrackDistance(1);
					if (!(along < distance))
					{
						continue;
					}
				}
			}
			float side = 3.0f;
			if ((respotted & 1) != 0)
			{
				side = -3.0f;
			}
			NavRacingLineLocation location;
			const float along = respotted * 5.0f;
			tracker.GetPointDownRacingLine(along, &location, &side, &tracker, 0);
			RespotRacer(racer, &location);
			++respotted;
		}
	}
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
}

// The catch-up instance also clears node flag 1 when its links are resolved, before the
// transform node's own resolve.
int CatchupRespotInstanceNode::OnPostLoadResolve()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	return SeInstanceTransformNode::OnPostLoadResolve();
}

int CatchupRespotInstanceNode::OnReset()
{
	m_time = 0.0f;
	const int result = SeGraphNode::OnReset();
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	return result;
}

// DistanceRespotInstanceNode::OnUpdate: during the race (situation 4) every racer further from
// the node than its radius is respotted.

void DistanceRespotInstanceNode::OnUpdate()
{
	if (RaceHandler::m_pWorld == 0 || RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
		const float distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(racer->GetPhysPosition()) - m_world.row[3]).X();
		const unsigned int distance = static_cast<unsigned int>(distanceSq);
		const unsigned int radius = m_radius;
		if (distance > radius * radius)
		{
			RespotRacer(racer);
		}
	}
}

SePtr<SeInstanceNode > CatchupRespotDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<CatchupRespotInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<CatchupRespotInstanceNode>(this, ownName, m_uid);
	}
	CatchupRespotDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

SePtr<SeInstanceNode > DistanceRespotDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<DistanceRespotInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<DistanceRespotInstanceNode>(this, ownName, m_uid);
	}
	DistanceRespotDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

void CatchupRespotInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("Lap", SeDataType(1285, 0, 0x7FFFFFFF), &m_lap, 1, -1, -1, 0);
	child1->AddEnumValue("Lap 1", 0);
	child1->AddEnumValue("Lap 2", 1);
	child1->AddEnumValue("Lap 3", 2);
	child1->AddEnumValue("Lap 4", 3);
	SeAttribute* const child2 = attributes->AddChild("DriveMode", SeDataType(1285, 0, 0x7FFFFFFF), &m_driveMode, 1, -1, -1, 0);
	child2->AddEnumValue("Car", 0);
	child2->AddEnumValue("Boat", 2);
	child2->AddEnumValue("Plane", 1);
}
