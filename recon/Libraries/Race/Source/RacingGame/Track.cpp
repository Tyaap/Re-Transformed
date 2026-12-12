#include "Libraries/Race/Source/WTEventInfo.h"
#include "Libraries/Race/Source/Track_LightSetInfo.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Track.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "RaceHandler.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Navigation/Game/Source/NavStart.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/EntityVisibilityManager.h"
#include "SeCore/Common/SeApp.h"
#include "TrackCameraRail.h"
#include "SlSceneManager/Common/SlSceneModel.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlMaterialMemberRef.h"
#include "SlCore/Common/SlStringT.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SePostFx/Common/SeLensFlareNode.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeCore/Common/SeTArray.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeSceneGraph/Common/SeLocatorManager.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "Libraries/Race/Source/TrackManager.h"
#include "Libraries/Race/Source/TrackRenderNode.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "NavTrackMarker.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <new>
#include <stdlib.h>
#include "SeCore/Common/SeTickRate.h"
#include "SeRender/Common/SeWindow.h"
#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <float.h>

class SlFileHandle;

// one racer position in the material's constant buffer (at the byte offset the shader gave)
struct TrackRacerPositionConstant
{
	float m_xyzw[4];
};

// The track's start configurations are looked up by GetVehicleStartPos (two keys, then two more that may also match; 0
// when nothing does). A configuration holds the number of checkpoints, the number of grid positions, the track distance
// of the start line and the start line location. The start line distance is looked up with the keys repeated (a, b, a,
// b + 1) and falls back to the default configuration (all keys 0). The track's light sets are reset and animated
// through it. A rolling start is start position type 1.

namespace
{
	const int kStartType_Rolling = 1;

	// the speed of a rolling start: 50 mph in metres per second
	const float kRollingStartSpeedMps = 22.353788f;

	const unsigned int kMaxGridMarkers = 10;
	const unsigned int kMaxGridRows = 16;

	const unsigned int kNumStartLineTypes = 4;
	const unsigned int kNumGridPositions = 10;
	const float kScenicCameraValue = 60.0f;

	// qsort's float order: lower first, equal ones 0, anything else 1
	int CompareFloats(const void* a, const void* b)
	{
		const float x = *static_cast<const float*>(a);
		const float y = *static_cast<const float*>(b);
		if (x < y)
		{
			return -1;
		}
		return x == y ? 0 : 1;
	}

	// qsort's float order for the rails: lower first, higher 1, anything else 0
	int CompareRailDistances(const void* a, const void* b)
	{
		const float x = *static_cast<const float*>(a);
		const float y = *static_cast<const float*>(b);
		if (x < y)
		{
			return -1;
		}
		return y < x;
	}
}

float g_Track_RacerPositionW = 80.0f;  // 0x00B7A5A4
unsigned char g_Track_RacerPositionsEnabled = 1;  // 0x00B7A5A8

TrackPortal::TrackPortal()
	: m_startDistance(0.0f)
	, m_endDistance(0.0f)
	, m_pNode(0)
	, m_pMarker(0)
	, m_shown(0xFFFFFFFF)
{
}

// A start line's record (VehicleStartInfo, 0x270 bytes).
VehicleStartInfo::VehicleStartInfo()
{
}

// the first configuration with keys (a, b), else the first with (c, d), else none
VehicleStartInfo* Track::GetVehicleStartPos(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
	const unsigned int count = m_numStarts;
	VehicleStartInfo* const starts = m_pStarts;
	for (unsigned int i = 0; i < count; ++i)
	{
		VehicleStartInfo* const start = &starts[i];
		if (start->m_type == a && start->m_group == b)
		{
			return start;
		}
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		VehicleStartInfo* const start = &starts[i];
		if (start->m_type == c && start->m_group == d)
		{
			return start;
		}
	}
	return 0;
}

int Track::GetNumCheckpoints(unsigned int mode, unsigned int variant)
{
	VehicleStartInfo* const start = GetVehicleStartPos(mode, variant, 0, 0);
	if (start != 0)
	{
		return start->m_numCheckpoints;
	}
	return 0;
}

int Track::GetNumGridPositions(unsigned int mode, unsigned int variant)
{
	VehicleStartInfo* const start = GetVehicleStartPos(mode, variant, 0, 0);
	if (start != 0)
	{
		return start->m_numGridPositions;
	}
	return 0;
}

float Track::GetStartlineTrackDist(unsigned int mode, unsigned int variant)
{
	VehicleStartInfo* start = GetVehicleStartPos(mode, variant, mode, variant + 1);
	if (start == 0)
	{
		start = GetVehicleStartPos(0, 0, 0, 0);
		if (start == 0)
		{
			return 0.0f;
		}
	}
	return start->m_checkpoints[0];
}

NavRacingLineTracker* Track::GetStartlineLocation(unsigned int mode, unsigned int variant)
{
	VehicleStartInfo* const start = GetVehicleStartPos(mode, variant, 0, 0);
	if (start != 0)
	{
		return &start->m_tracker;
	}
	return 0;
}

const SlSimdMath::SlVector4* Track::GetNetworkExtents() const
{
	return &m_extentsCentre;
}

void Track::ResetLightBlendVisible()
{
	LightSetInfo* const lights = m_pLights;
	if (lights != 0)
	{
		lights->ResetLightBlendVisible();
	}
}

void Track::UpdateLightSetAnims(Racer* racer)
{
	LightSetInfo* const lights = m_pLights;
	if (lights != 0)
	{
		lights->Update(racer);
	}
}

float Track::GetRollingStartSpeedMps()
{
	return kRollingStartSpeedMps;
}

int Track::GetVehicleTypeForStartPos(int position)
{
	int type = 0;
	if (position >= 0 && position < static_cast<int>(m_startLocators.GetSize()) && m_startLocators[position] != 0)
	{
		const char* tag = m_startLocators[position]->m_pTag;
		if (tag == 0)
		{
			tag = "NoTag";
		}
		if (strstr(tag, "Boat") != 0)
		{
			type = eVehicleType_Boat;
		}
		else if (strstr(tag, "Plane") != 0)
		{
			type = eVehicleType_Plane;
		}
	}
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_RingRace)
	{
		type = eVehicleType_Plane;
	}
	else if (type == 0)
	{
		if (_stricmp(g_GameConfig.m_pTrack->m_pStartVehicle, "Boat") == 0)
		{
			type = eVehicleType_Boat;
		}
		if (_stricmp(g_GameConfig.m_pTrack->m_pStartVehicle, "Plane") == 0)
		{
			type = eVehicleType_Plane;
		}
	}
	const int event = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event;
	if (event >= 0)
	{
		const char* const vehicle = GameDatabase::m_pWTEventsInfo[event].m_startVehicle;
		if (_stricmp(vehicle, "Car") == 0)
		{
			type = eVehicleType_Car;
		}
		if (_stricmp(vehicle, "Boat") == 0)
		{
			type = eVehicleType_Boat;
		}
		if (_stricmp(vehicle, "Plane") == 0)
		{
			type = eVehicleType_Plane;
		}
		return type;
	}
	if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLap)
	{
		return type;
	}
	int timeAttack = 0;
	if (_stricmp(g_GameConfig.m_pTrack->m_pTimeAttackStartVehicle, "Boat") == 0)
	{
		timeAttack = eVehicleType_Boat;
	}
	if (_stricmp(g_GameConfig.m_pTrack->m_pTimeAttackStartVehicle, "Plane") == 0)
	{
		timeAttack = eVehicleType_Plane;
	}
	return timeAttack;
}

void Track::InitCameraRails()
{
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	const int count = static_cast<int>(navigation->CountTrackMarkersOfType(Siff::NavData::NavTrackMarker::eType_CameraRailStart));
	m_numCameraRails = count;
	m_pCameraRails = 0;
	if (count <= 0)
	{
		return;
	}
	m_pCameraRails = new TrackCameraRail[count];
	int numStarts = 0;
	int numEnds = 0;
	int numRails = 0;
	float* const starts = static_cast<float*>(_alloca(m_numCameraRails * sizeof(float)));
	float* const ends = static_cast<float*>(_alloca(m_numCameraRails * sizeof(float)));
	const int markerCount = static_cast<int>(navigation->m_markerCount);
	for (int i = 0; i < markerCount; ++i)
	{
		const Siff::NavData::NavTrackMarker& marker = navigation->m_pMarkers[i];
		if (marker.m_type == Siff::NavData::NavTrackMarker::eType_CameraRailStart)
		{
			starts[numStarts++] = marker.m_distance;
		}
		else if (marker.m_type == Siff::NavData::NavTrackMarker::eType_CameraRailEnd)
		{
			ends[numEnds++] = marker.m_distance;
		}
	}
	if (numStarts == numEnds)
	{
		qsort(starts, numStarts, sizeof(float), CompareRailDistances);
		qsort(ends, numEnds, sizeof(float), CompareRailDistances);
		for (int i = 0; i < numStarts; ++i)
		{
			if (starts[i] > ends[i])
			{
				break;
			}
			m_pCameraRails[i].m_startDistance = starts[i];
			m_pCameraRails[i].m_endDistance = ends[i];
			++numRails;
		}
	}
	if (numRails != m_numCameraRails)
	{
		TrackCameraRail* const rails = m_pCameraRails;
		m_numCameraRails = 0;
		delete[] rails;
		m_pCameraRails = 0;
	}
}

// Portals and checkpoints. A portal (0x14 bytes each, counted) spans two track distances and shows its node to a player (bit
// `player` of that field) only between them. A start configuration lists its checkpoints' track distances (counted) unless it
// has none.
void Track::UpdateTrackPortals(unsigned int renderMask, float distance, int player)
{
	if (renderMask == 0)
	{
		return;
	}
	for (int i = 0; i < m_count; ++i)
	{
		if (m_pPortals[i].m_pNode == 0)
		{
			continue;
		}
		const float toStart = Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(distance, m_pPortals[i].m_startDistance);
		const float toEnd = Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(distance, m_pPortals[i].m_endDistance);
		if (toStart <= 0.0f && toEnd >= 0.0f)
		{
			if ((m_pPortals[i].m_shown & (1 << player)) == 0)
			{
				m_pPortals[i].m_shown |= 1 << player;
				m_pPortals[i].m_pNode->ModifyRenderMask(renderMask, 0, 1);
			}
		}
		else if ((m_pPortals[i].m_shown & (1 << player)) != 0)
		{
			m_pPortals[i].m_shown &= ~(1 << player);
			m_pPortals[i].m_pNode->ModifyRenderMask(0, renderMask, 1);
		}
	}
}

void* Track::SetCurrentCameraGroup(const char* name)
{
	m_pCameraGroup = 0;
	if (name == 0)
	{
		return 0;
	}
	const unsigned int count = m_cameraGroups.size();
	for (unsigned int i = 0; i < count; ++i)
	{
		if (strcmp(m_cameraGroups[i]->m_name, name) == 0)
		{
			m_pCameraGroup = m_cameraGroups[i];
			return m_pCameraGroup;
		}
	}
	return m_pCameraGroup;
}

void Track::AddVehicleStartLine(unsigned int type, Siff::NavData::NavTrackMarker* trackMarker)
{
	const Siff::NavData::NavTrackMarker* const marker = trackMarker;
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	float distances[4] = { marker->m_distance, navigation->m_trackLength * 0.25f, navigation->m_trackLength * 0.5f, navigation->m_trackLength * 0.75f };
	VehicleStartInfo* const start = &m_pStarts[m_numStarts];
	start->m_type = type;
	start->m_group = marker->m_nodeUid;
	start->m_numCheckpoints = 4;
	const Siff::NavData::Navigation* const nav = navigation;
	start->m_noCheckpoints = nav->FindTrackMarker(Siff::NavData::NavTrackMarker::eType_NoCheckpoints) != 0;
	qsort(distances, 4, sizeof(float), CompareFloats);
	unsigned int first = 0;
	while (first < 4 && marker->m_distance != distances[first])
	{
		++first;
	}
	for (unsigned int row = 0; row < 3; ++row)
	{
		start->m_frame[row] = (&marker->m_position)[row];
	}
	NavRacingLineTracker* const tracker = &start->m_tracker;
	const Siff::NavData::NavTrackMarker* const lineMarker = nav->FindTrackMarker(Siff::NavData::NavTrackMarker::eType_NamedGrid);
	if (lineMarker != 0)
	{
		Siff::NavData::NavRacingLine* const line =
			lineMarker->m_pWaypoint->m_pLinks->m_pLines->m_pLine;
		tracker->SetFixedRacingLine(line, 0xFFFFFFFF, 0);
	}
	tracker->UpdatePosition(marker->m_position, 0);
	start->m_pMarker = const_cast<Siff::NavData::NavTrackMarker*>(marker);
	start->m_hasGrid = 0;
	for (unsigned int i = 0; i < navigation->m_numGridGroups; ++i)
	{
		if (navigation->m_pGridGroups[i].m_pMarker == marker)
		{
			const Siff::NavData::NavStart* const group = &navigation->m_pGridGroups[i];
			for (unsigned int k = 0; k < 4; ++k)
			{
				start->m_gridA[k] = group->m_gridA[k];
			}
			for (unsigned int k = 0; k < 5; ++k)
			{
				start->m_gridB[k] = group->m_gridB[k];
			}
			start->m_grid2C = group->m_grid2C;
			start->m_grid28 = group->m_grid28;
			start->m_hasGrid = 1;
			start->m_grid34 = group->m_kind < 2 ? 0 : group->m_grid34;
			break;
		}
	}
	start->m_checkpoints[0] = distances[first];
	first = (first + 1) & 3;
	start->m_checkpoints[1] = distances[first];
	first = (first + 1) & 3;
	start->m_checkpoints[2] = distances[first];
	start->m_checkpoints[3] = distances[(first + 1) & 3];
	start->m_valid = 1;
	++m_numStarts;
}

// one start configuration per start marker; each marker adds its start line to the vehicle types
// it is flagged for (0x10 car, 0x8 plane, 0x20 boat)
void Track::InitStartLines(unsigned int)
{
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	const unsigned int count = navigation->CountTrackMarkersOfType(Siff::NavData::NavTrackMarker::eType_Start);
	m_pStarts = new (16) VehicleStartInfo[count];
	for (Siff::NavData::NavTrackMarker* marker = navigation->FindTrackMarker(Siff::NavData::NavTrackMarker::eType_Start); marker != 0;
		marker = navigation->FindNextTrackMarker(marker, 0))
	{
		Siff::NavData::NavTrackMarker* const trackMarker = marker;
		if ((marker->m_flags & 0x10) != 0)
		{
			AddVehicleStartLine(eVehicleType_Car, trackMarker);
		}
		if ((marker->m_flags & 0x8) != 0)
		{
			AddVehicleStartLine(eVehicleType_Plane, trackMarker);
		}
		if ((marker->m_flags & 0x20) != 0)
		{
			AddVehicleStartLine(eVehicleType_Boat, trackMarker);
		}
	}
}

void Track::InitStartFinish()
{
	if (m_startLocators.GetSize() != 0)
	{
		SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
		SlCollisionRay ray;
		physics->m_world.Add(static_cast<SlCollisionObjectBase*>(&ray));
		using namespace SlSimdMath;
		SeInstanceTransformNode** const locators = m_startLocators.m_ppItems;
		m_gatePosition = locators[0]->m_world.row[3];
		m_gateFacing = locators[0]->m_world.row[2];
		const SlVector4 side = locators[0]->m_world.row[0];
		SlVector4 reach = SlVec::Splat(100.0f) * SlVec(side);
		if (ray.RayCast(m_gatePosition, reach, 0xFFFFFFFF, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			m_gateFirst = ray.m_pResults->m_point;
			(SlVec(m_gateFirst) + SlVec(side)).Store(m_gateFirst);
		}
		else
		{
			(SlVec::Splat(10.0f) * SlVec(side)).Store(m_gateFirst);
			(SlVec(m_gateFirst) + m_gatePosition).Store(m_gateFirst);
		}
		reach = SlVec(reach) * SlVec(-1.0f, -1.0f, -1.0f, -1.0f);
		if (ray.RayCast(m_gatePosition, reach, 0xFFFFFFFF, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			m_gateSecond = ray.m_pResults->m_point;
			(SlVec(m_gateSecond) + SlVec(side)).Store(m_gateSecond);
		}
		else
		{
			(SlVec::Splat(-10.0f) * SlVec(side)).Store(m_gateSecond);
			(SlVec(m_gatePosition) + m_gateSecond).Store(m_gateSecond);
		}
		m_hasStartFinish = 1;
		physics->m_world.Remove(static_cast<SlCollisionObjectBase*>(&ray));
	}
	else
	{
		m_hasStartFinish = 0;
	}
}

// A grid slot's world matrix: dropped onto the ground (a ray from 5 units above, 10 units down,
// taking the hit's position and normal), then built from the forward and up axes and
// orthonormalised (the SIMD normalisations of SlVector4.h).
SlSimdMath::SlMatrix4 Track::GenerateGridWorldMatrix(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& up, SlSimdMath::SlVector4& forward)
{
	using namespace SlSimdMath;
	SlCollisionWorld* const world = &SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world;
	SlCollisionRay ray;
	const SlVector4 from = SlVec(up) * SlVec::Splat(5.0f) + position;
	const SlVector4 down = SlVec(up) * SlVec::Splat(-10.0f);
	world->Add(static_cast<SlCollisionObjectBase*>(&ray));
	if (ray.RayCast(from, down, 0xFFFFFFFF, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlCollisionRayCastResult* const result = ray.m_pResults;
		position = result->m_point;
		up = result->m_normal;
	}
	world->Remove(static_cast<SlCollisionObjectBase*>(&ray));

	const SlVec ahead(forward);
	const SlVec side = Cross3(ahead, SlVec(up));
	Normalise4(Cross3(side, ahead)).Store(up);
	const SlVec forwardRow = Normalise4(ahead);
	SlMatrix4 matrix;
	const SlVec sideRow = Normalise4(side) * SlVec::Splat(-1.0f);
	sideRow.Store(matrix.row[0]);
	matrix.row[1] = up;
	forwardRow.Store(matrix.row[2]);
	matrix.row[3] = position;
	Normalise3(sideRow).Store(matrix.row[0]);
	Normalise3(SlVec(matrix.row[1])).Store(matrix.row[1]);
	Cross3(SlVec(matrix.row[0]), SlVec(matrix.row[1])).Store(matrix.row[2]);
	Cross3(SlVec(matrix.row[2]), SlVec(matrix.row[0])).Store(matrix.row[1]);
	return matrix;
}

// A grid slot: the start configuration's slot matrices (0x40 bytes each, counted). Without a configuration for the
// keys any configuration of the vehicle type with the slot will do (the last one found; false when none). For a
// rolling start the slot moves back down its racing line (the configuration tracker's line) by 10 m plus 22.35 m per
// racer in the game, keeping its lateral offset, and the racer's tracker is placed there.
bool Track::GenerateGridPosition(int slot, SlSimdMath::SlMatrix4& matrix, unsigned int mode, unsigned int variant, Racer* racer,
	unsigned int rolling)
{
	VehicleStartInfo* start = GetVehicleStartPos(mode, variant, mode, variant + 1);
	if (start == 0)
	{
		start = GetVehicleStartPos(mode, 0, 0, 0);
	}
	if (start == 0)
	{
		bool found = false;
		for (unsigned int i = 0; i != m_numStarts; ++i)
		{
			const VehicleStartInfo* const candidate = &m_pStarts[i];
			const SlSimdMath::SlMatrix4* const slots = candidate->m_pSlots;
			if (candidate->m_type == mode && slots != 0 && slot < candidate->m_numSlots)
			{
				SlSimdMath::CopyMatrix(matrix, slots[slot]);
				found = true;
			}
		}
		return found;
	}
	SlSimdMath::CopyMatrix(matrix, start->m_pSlots[slot]);
	if (rolling != 0)
	{
		NavRacingLineTracker tracker;
		tracker.SetFixedRacingLine(start->m_tracker.m_location.m_pLine, 0xFFFFFFFF, 0);
		tracker.UpdatePosition(start->m_pSlots[slot].row[3], 0);
		const float lateral = tracker.m_location.m_across;
		const float back = static_cast<float>(RaceHandler::m_pCurrentGame->m_countdownLength) * kRollingStartSpeedMps + 10.0f;
		float travelled = 0.0f;
		NavRacingLineLocation location;
		tracker.GetPointDownRacingLine(-back, &location, &travelled, 0, 0);
		location.m_across = lateral;
		location.LocalToWorld();
		matrix.row[3] = location.m_position;
		if (racer != 0)
		{
			NavRacingLineTracker* const racerTracker = &racer->m_lineTracker;
			racerTracker->SetFixedRacingLine(start->m_tracker.m_location.m_pLine, 0xFFFFFFFF, 0);
			racerTracker->UpdatePosition(location.m_position, 0);
			racerTracker->SetFixedRacingLine(0, 0xFFFFFFFF, 0);
		}
	}
	return true;
}

// the grid marker after `index` (1-based in the navigation data): its position, up
// and forward make the matrix
bool Track::GetGridPosition(unsigned int index, SlSimdMath::SlMatrix4& matrix)
{
	if (Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return false;
	}
	Siff::NavData::NavTrackMarker* const marker = Siff::NavData::Navigation::s_pNavigation->FindGridPosition(index + 1);
	if (marker == 0)
	{
		return false;
	}
	SlSimdMath::SlVector4 up;
	up = marker->m_up;
	SlSimdMath::SlVector4 position;
	position = marker->m_position;
	SlSimdMath::CopyMatrix(matrix, GenerateGridWorldMatrix(position, up, marker->m_forward));
	return true;
}

// the checkpoint the distance lies in (between a checkpoint's distance and the next one's, the
// last one wrapping round); `lap` is 1 when it moved from the last checkpoint to the first, -1
// for the reverse, else 0. Returns the start configuration used (none: lap 0, returns null).
VehicleStartInfo* Track::CalcCurrentCheckpoint(float distance, int& current, unsigned int mode, unsigned int variant, int& lap)
{
	int crossed = 0;
	VehicleStartInfo* start = GetVehicleStartPos(mode, variant, mode, variant + 1);
	if (start == 0)
	{
		start = GetVehicleStartPos(mode, 0, 0, 0);
		if (start == 0)
		{
			start = GetVehicleStartPos(mode, variant, 0, 0);
			if (start == 0)
			{
				lap = 0;
				return 0;
			}
		}
	}
	if (start->m_noCheckpoints == 0)
	{
		const int count = start->m_numCheckpoints;
		const float* const checkpoints = start->m_checkpoints;
		int index = 0;
		for (; index < count; ++index)
		{
			const float& from = checkpoints[index];
			const float& to = checkpoints[(index + 1) % count];
			if (to > from ? (from <= distance && to >= distance) : (from <= distance || to >= distance))
			{
				break;
			}
		}
		const int previous = current;
		if (previous != index)
		{
			if (index == 0 && previous == count - 1)
			{
				current = 0;
				lap = 1;
				return start;
			}
			if (previous == 0 && index == count - 1)
			{
				crossed = -1;
			}
			current = index;
		}
	}
	lap = crossed;
	return start;
}

void Track::PostCarUpdate_Task(SlRenderContext& context, void*)
{
	WriteRacerPositions(context, 0, 0);
}

// Not in the original: the body of PostCarUpdate_Task, which read the cars' physics positions on the render thread;
// uncapped, the positions (count of them, xyz each) come with the frame's task instead
void Track::WriteRacerPositions(SlRenderContext& context, const float* positions, int count)
{
	if ((SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode != 0 && SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested != 1) ||
		m_pMaterial == 0 || m_constantBufferSlot == 0xFFFFFFFF)
	{
		return;
	}
	const int racers = positions != 0 ? count : RaceHandler::m_iNumActiveRacers;
	const unsigned int slot = m_constantBufferSlot;
	SlConstantBuffer* const buffer = slot < 8 ? m_pMaterial->m_pConstantBuffers[slot] : 0;
	if (buffer != 0)
	{
		unsigned char* const constants = reinterpret_cast<unsigned char*>(buffer->Lock(context));
		if (constants != 0 && g_Track_RacerPositionsEnabled != 0)
		{
			int racer = 0;
			for (; racer < racers; ++racer)
			{
				const int offset = m_racerPositionOffsets[racer];
				if (offset != -1 && positions != 0)
				{
					TrackRacerPositionConstant& value = *reinterpret_cast<TrackRacerPositionConstant*>(constants + offset);
					value.m_xyzw[0] = positions[racer * 3 + 0];
					value.m_xyzw[1] = positions[racer * 3 + 1];
					value.m_xyzw[2] = positions[racer * 3 + 2];
					value.m_xyzw[3] = g_Track_RacerPositionW;
				}
				else if (offset != -1)
				{
					Racer* const car = (RaceHandler::m_ppCar != 0 && racer >= 0 && racer < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[racer] : 0;
					const SlSimdMath::SlVector4 position(car->GetPhysPosition());
					TrackRacerPositionConstant& value = *reinterpret_cast<TrackRacerPositionConstant*>(constants + offset);
					value.m_xyzw[0] = position.X();
					value.m_xyzw[1] = position.Y();
					value.m_xyzw[2] = position.Z();
					value.m_xyzw[3] = g_Track_RacerPositionW;
				}
			}
			for (; racer < 10; ++racer)
			{
				const int offset = m_racerPositionOffsets[racer];
				if (offset != -1)
				{
					TrackRacerPositionConstant& value = *reinterpret_cast<TrackRacerPositionConstant*>(constants + offset);
					value.m_xyzw[0] = -10000.0f;
					value.m_xyzw[1] = -10000.0f;
					value.m_xyzw[2] = -10000.0f;
				}
			}
		}
	}
	SlConstantBuffer* const done = m_constantBufferSlot < 8 ? m_pMaterial->m_pConstantBuffers[m_constantBufferSlot] : 0;
	if (done != 0)
	{
		done->Unlock();
	}
}

// the waypoints' bounding box: centre and half size; w stays 0
void Track::CalculateNetworkExtents()
{
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 low(g_SlVector4_Zero);
	SlSimdMath::SlVector4 high(g_SlVector4_Zero);
	float* const minimum = &low.X();
	float* const maximum = &high.X();
	minimum[0] = minimum[1] = minimum[2] = FLT_MAX;
	maximum[0] = maximum[1] = maximum[2] = -FLT_MAX;
	for (unsigned int i = 0; i < navigation->m_waypointCount; ++i)
	{
		const float* const point = &Siff::NavData::Navigation::s_pNavigation->GetWaypoint(static_cast<int>(i))->m_position.X();
		if (point == 0)
		{
			continue;
		}
		for (unsigned int axis = 0; axis < 3; ++axis)
		{
			if (point[axis] < minimum[axis])
			{
				minimum[axis] = point[axis];
			}
		}
		for (unsigned int axis = 0; axis < 3; ++axis)
		{
			if (point[axis] > maximum[axis])
			{
				maximum[axis] = point[axis];
			}
		}
	}
	m_extentsCentre = SlSimdMath::SlVec(high) + SlSimdMath::SlVec(low);
	m_extentsCentre = SlSimdMath::SlVec(m_extentsCentre) * SlSimdMath::SlVec(SlSimdMath::cHalf);
	m_extentsHalfSize = SlSimdMath::SlVec(high) - SlSimdMath::SlVec(low);
	m_extentsHalfSize = SlSimdMath::SlVec(m_extentsHalfSize) * SlSimdMath::SlVec(SlSimdMath::cHalf);
}

int Track::IsRollingStart()
{
	return GetVehicleTypeForStartPos(0) == kStartType_Rolling;
}

void Track::InitGridPositions(unsigned int numRacers)
{
	using namespace SlSimdMath;
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_numStarts; ++i)
	{
		if (m_pStarts[i].m_valid == 0)
		{
			continue;
		}
		SlVector4 up;
		up = m_pStarts[i].m_frame[2];
		SlVector4 position;
		position = m_pStarts[i].m_frame[0];
		NavRacingLineTracker tracker;
		tracker.m_heightLimit = 10.0f;
		tracker.m_lookAhead = 8;
		tracker.m_targetWaypoint = static_cast<unsigned int>(-8);
		const Siff::NavData::NavTrackMarker* const lineMarker = navigation->FindTrackMarker(Siff::NavData::NavTrackMarker::eType_NamedGrid);
		if (lineMarker != 0)
		{
			tracker.SetFixedRacingLine(lineMarker->m_pWaypoint->m_pLinks->m_pLines->m_pLine, 0xFFFFFFFF, 0);
		}
		tracker.UpdatePosition(position, 0);
		m_pStarts[i].m_numGridPositions = numRacers;
		m_pStarts[i].m_numSlots = numRacers;
		m_pStarts[i].m_pSlots = new (16) SlMatrix4[numRacers];

		// the grid markers linked to the start marker
		unsigned int slot = 0;
		Siff::NavData::NavTrackMarker* gridMarker;
		do
		{
			gridMarker = navigation->FindTrackMarkerLinkedTo(m_pStarts[i].m_pMarker, Siff::NavData::NavTrackMarker::eType_Grid, slot);
			if (gridMarker == 0)
			{
				break;
			}
			SlMat(GenerateGridWorldMatrix(gridMarker->m_position, gridMarker->m_up, gridMarker->m_forward)).Store(m_pStarts[i].m_pSlots[slot]);
		} while (++slot != kMaxGridMarkers);
		if (gridMarker != 0)
		{
			// all ten from grid markers
		}
		else if (m_pStarts[i].m_hasGrid == 0)
		{
			// two abreast
			for (int n = 0; n < static_cast<int>(numRacers); ++n)
			{
				float distance = -5.5f * n;
				distance += m_pInfo->m_autoStartGridOffset;
				distance = distance - n / 2 * 1.5f;
				distance = distance - 1.0f;
				NavRacingLineLocation location;
				float across = 0.0f;
				SlVector4 point = tracker.GetPointDownRacingLine(distance, &location, &across, 0, 0);
				point = location.GetPointOnCrossSection(0.5f, 0);
				SlVector4 side;
				location.GetTrackUp(&side);
				SlVector4 dir;
				location.GetTrackDir(&dir);
				const float offset = ((n & 1) * 2 - 1) * 3.0f;
				SlVector4 placed = Normalise4(Cross3(SlVec(dir), SlVec(side))) * offset + SlVec(point);
				SlMat(GenerateGridWorldMatrix(placed, up, dir)).Store(m_pStarts[i].m_pSlots[n]);
			}
		}
		else
		{
			// the grid layout: the shift per row from the last row with cars
			float rowShift = 0.0f;
			int hasRows = 0;
			for (unsigned int row = 0; row < kMaxGridRows; ++row)
			{
				if (m_pStarts[i].m_rows.m_counts[row] != 0)
				{
					rowShift = m_pStarts[i].m_rowShift / static_cast<float>(row + 1);
					hasRows = 1;
				}
			}
			if (m_pStarts[i].m_spacing.m_rowSpacing < 0.1f)
			{
				m_pStarts[i].m_spacing.m_rowSpacing = 5.5f;
			}
			if (m_pStarts[i].m_spacing.m_columnSpacing < 0.1f)
			{
				m_pStarts[i].m_spacing.m_columnSpacing = 3.0f;
			}
			int placedCount = 0;
			float distance = m_pStarts[i].m_startDistance - 1.0f;
			if (GetVehicleTypeForStartPos(0) != eVehicleType_Plane)
			{
				distance = m_pInfo->m_autoStartGridOffset + distance;
			}
			for (unsigned int row = 0; row < kMaxGridRows; ++row)
			{
				const int inRow = hasRows != 0 ? m_pStarts[i].m_rows.m_counts[row] : 2;
				for (int column = 0; column < inRow; ++column)
				{
					const double rowOffset = static_cast<float>(row) * rowShift;
					// random jitter in [-range, range) in steps of 0.01
					const int alongSteps = static_cast<int>(m_pStarts[i].m_spacing.m_distanceJitter * 2 * 100.0f);
					float along = alongSteps != 0 ? (static_cast<float>(RandGame.genrand_u32() % alongSteps) / 100.0f - m_pStarts[i].m_spacing.m_distanceJitter) : 0.0f;
					along += distance;
					along -= m_pStarts[i].m_spacing.m_columnStagger * column;
					NavRacingLineLocation location;
					float across = 0.0f;
					SlVector4 point = tracker.GetPointDownRacingLine(along, &location, &across, 0, 0);
					point = location.GetPointOnCrossSection(0.5f, 0);
					SlVector4 side;
					location.GetTrackUp(&side);
					SlVector4 dir;
					location.GetTrackDir(&dir);
					float lateral = inRow % 2 != 0 ? 0.0f : 0.5f;
					lateral = (column - inRow / 2 + lateral) * m_pStarts[i].m_spacing.m_columnSpacing;
					const int acrossSteps = static_cast<int>(m_pStarts[i].m_spacing.m_lateralJitter * 2 * 100.0f);
					float offset = acrossSteps != 0 ? (static_cast<float>(RandGame.genrand_u32() % acrossSteps) / 100.0f - m_pStarts[i].m_spacing.m_lateralJitter) : 0.0f;
					offset += lateral;
					lateral = static_cast<float>(offset + rowOffset);
					SlVector4 placed = Normalise4(Cross3(SlVec(dir), SlVec(side))) * lateral + SlVec(point);
					SlMat(GenerateGridWorldMatrix(placed, up, dir)).Store(m_pStarts[i].m_pSlots[placedCount]);
					if (++placedCount >= static_cast<int>(numRacers))
					{
						break;
					}
					if (column == inRow - 1)
					{
						distance = along;
					}
				}
				if (placedCount >= static_cast<int>(numRacers))
				{
					break;
				}
				distance -= m_pStarts[i].m_spacing.m_rowSpacing;
			}
		}
	}
}

void Track::Disable()
{
	if (m_pRoot != 0)
	{
		m_pRoot->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	if (m_lensFlare.Get() != 0)
	{
		m_lensFlare->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
}

void Track::Enable()
{
	if (m_pRoot != 0)
	{
		m_pRoot->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
	if (m_lensFlare.Get() != 0)
	{
		m_lensFlare->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
}

void Track::InitPVS(SlFileHandle* file)
{
	m_pPvs = 0;
	if (file == 0)
	{
		return;
	}
	const SePtr<SeInstanceNode > entity(SeEntityManager::ms_pSE_RTTI_SINGLETON->FindInstance("EM_ENTITY_AfterBurn_0").Get());
	if (entity.Get() != 0)
	{
		entity->IsA(SeInstanceNode::m_SE_RTTI);
	}
}

void Track::InitStarterLocators()
{
	char tag[256];
	SePtr<SeInstanceTransformNode> locator;
	int i;
	i = 0;
	do
	{
		++i;
		SeNodeRelease::Release(locator);
		sprintf_s(tag, sizeof(tag), "Vehicle_spawn%i", i);
		Se_TPointerArray<SeManagedNode> found;
		if (SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag(tag, found) != 0)
		{
			for (unsigned int n = 0; n < found.GetSize(); ++n)
			{
				SeNodeBase* const node = found[n];
				if (node->IsA(SeInstanceLocatorNode::m_SE_RTTI) &&
					(node->m_nodeFlags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled |
					SeNodeBaseFlag_EnableUpdate) && (node->m_nodeFlags & SeNodeBaseFlag_DisableThisUpdate) == 0)
				{
					locator = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node));
					break;
				}
			}
			SeInstanceTransformNode* const node = locator.Get();
			if (node != 0)
			{
				m_startLocators.Add(node);
			}
		}
	} while (locator.Get() != 0);
	i = 0;
	do
	{
		++i;
		SeNodeRelease::Release(locator);
		sprintf_s(tag, sizeof(tag), "Plane_spawn%i", i);
		Se_TPointerArray<SeManagedNode> found;
		if (SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag(tag, found) != 0)
		{
			for (unsigned int n = 0; n < found.GetSize(); ++n)
			{
				SeNodeBase* const node = found[n];
				if (node->IsA(SeInstanceLocatorNode::m_SE_RTTI) &&
					(node->m_nodeFlags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled |
					SeNodeBaseFlag_EnableUpdate) && (node->m_nodeFlags & SeNodeBaseFlag_DisableThisUpdate) == 0)
				{
					locator = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node));
					break;
				}
			}
			SeInstanceTransformNode* const node = locator.Get();
			if (node != 0)
			{
				m_startLocators.Add(node);
			}
		}
	} while (locator.Get() != 0);
	i = 0;
	do
	{
		++i;
		SeNodeRelease::Release(locator);
		sprintf_s(tag, sizeof(tag), "Boat_spawn%i", i);
		Se_TPointerArray<SeManagedNode> found;
		if (SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag(tag, found) != 0)
		{
			for (unsigned int n = 0; n < found.GetSize(); ++n)
			{
				SeNodeBase* const node = found[n];
				if (node->IsA(SeInstanceLocatorNode::m_SE_RTTI) &&
					(node->m_nodeFlags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled |
					SeNodeBaseFlag_EnableUpdate) && (node->m_nodeFlags & SeNodeBaseFlag_DisableThisUpdate) == 0)
				{
					locator = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node));
					break;
				}
			}
			SeInstanceTransformNode* const node = locator.Get();
			if (node != 0)
			{
				m_startLocators.Add(node);
			}
		}
	} while (locator.Get() != 0);
	i = 0;
	do
	{
		++i;
		SeNodeRelease::Release(locator);
		sprintf_s(tag, sizeof(tag), "TestLoc%i", i);
		Se_TPointerArray<SeManagedNode> found;
		if (SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag(tag, found) != 0)
		{
			for (unsigned int n = 0; n < found.GetSize(); ++n)
			{
				SeNodeBase* const node = found[n];
				if (node->IsA(SeInstanceLocatorNode::m_SE_RTTI) &&
					(node->m_nodeFlags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled |
					SeNodeBaseFlag_EnableUpdate) && (node->m_nodeFlags & SeNodeBaseFlag_DisableThisUpdate) == 0)
				{
					locator = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node));
					break;
				}
			}
			SeInstanceTransformNode* const node = locator.Get();
			if (node != 0)
			{
				m_startLocators.Add(node);
			}
		}
	} while (locator.Get() != 0);
}

void Track::InitTrackPortals()
{
	m_count = 0;
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	const unsigned int count = navigation->CountTrackMarkersOfType(Siff::NavData::NavTrackMarker::eType_Portal);
	m_count = count;
	if (count != 0)
	{
		m_pPortals = new TrackPortal[count];
	}
	if (m_pPortals == 0)
	{
		return;
	}
	Siff::NavData::NavTrackMarker* marker = 0;
	for (int i = 0; i < m_count; ++i)
	{
		marker = marker == 0 ? navigation->FindTrackMarker(Siff::NavData::NavTrackMarker::eType_Portal) : navigation->FindNextTrackMarker(marker, 0);
		m_pPortals[i].m_startDistance = marker->m_pWaypoint->m_trackDist;
		m_pPortals[i].m_endDistance = marker->m_pLinkedMarker->m_pWaypoint->m_trackDist;
		m_pPortals[i].m_pNode = static_cast<SeGraphNode*>(SeApp::ms_pSingleton->FindNodeByUid(marker->m_nodeUid, 1, 1).Get());
		m_pPortals[i].m_pMarker = marker;
	}
}

// The track root leaves the graph (RemoveFromGraph(1)) when it is in it and its flag is set, and its pointers are cleared;
// the lens flare leaves with 0.
void Track::RemoveFromWorld()
{
	SeGraphNode* const root = m_pRoot.Get();
	if (root != 0)
	{
		if (root->GetParent().Get() != 0 && m_hasRoot != 0)
		{
			root->RemoveFromGraph(1);
			m_pRoot = static_cast<SeInstanceNode*>(0);
			m_pEffectsNode = static_cast<SeInstanceNode*>(0);
			m_hasRoot = 0;
		}
	}
	if (m_lensFlare.Get() != 0)
	{
		m_lensFlare.Get()->RemoveFromGraph(0);
		m_lensFlare = static_cast<SeInstanceNode*>(0);
	}
}

namespace
{
	// Not in the original: the track whose racer positions the frame hook sends
	Track* g_Track_FrameTrack = 0;

	// SART_NORACERFRAME=1 keeps the original: the render thread reads the cars' positions once a 60 Hz update
	bool Track_RacerFrameOn()
	{
		static const int off = getenv("SART_NORACERFRAME") != 0 && getenv("SART_NORACERFRAME")[0] == '1' ? 1 : 0;
		return SeTickRate::g_uncapped != 0 && off == 0;
	}
}

void Track::PostCarUpdate()
{
	if (m_pMaterial == 0)
	{
		return;
	}
	if (!Track_RacerFrameOn())
	{
		SlRenderer::AddRenderTask(this, &Track::PostCarUpdate_Task, 0, 0);
		return;
	}
	// Not in the original: the positions taken here, after the cars' update, and sent every display frame moved on
	// by the frame's time past this update (FramePositions), so the shader's racer effects stay with the drawn cars
	int count = RaceHandler::m_iNumActiveRacers;
	count = count < 0 ? 0 : (count > 10 ? 10 : count);
	for (int racer = 0; racer < count; ++racer)
	{
		Racer* const car = (RaceHandler::m_ppCar != 0 && racer < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[racer] : 0;
		float* const position = m_tickRacerPos[racer];
		float* const move = m_tickRacerMove[racer];
		if (car == 0)
		{
			position[0] = position[1] = position[2] = -10000.0f;
			move[0] = move[1] = move[2] = 0.0f;
			m_tickRacersValid &= ~(1u << racer);
			continue;
		}
		const SlSimdMath::SlVector4 now(car->GetPhysPosition());
		const float next[3] = { now.X(), now.Y(), now.Z() };
		float length = 0.0f;
		for (int axis = 0; axis < 3; ++axis)
		{
			move[axis] = next[axis] - position[axis];
			length += move[axis] * move[axis];
		}
		// a racer new to the list or put somewhere else (more than 4 m in an update) is not moved on
		if ((m_tickRacersValid & (1u << racer)) == 0 || length > 16.0f)
		{
			move[0] = move[1] = move[2] = 0.0f;
		}
		position[0] = next[0];
		position[1] = next[1];
		position[2] = next[2];
		m_tickRacersValid |= 1u << racer;
	}
	m_tickRacers = count;
	g_Track_FrameTrack = this;
	g_SeWindowManager_GameFrame = &Track::FramePositions;
}

void Track::FramePositions(float offset)
{
	Track* const track = g_Track_FrameTrack;
	if (track == 0 || track->m_pMaterial == 0 || !Track_RacerFrameOn())
	{
		return;
	}
	// as far on as the boat shadow is moved: at most two updates either way
	const float shift = (offset < -0.034f ? -0.034f : (offset > 0.034f ? 0.034f : offset)) * 60.0f;
	struct Positions
	{
		int m_count;
		float m_xyz[10][3];
	} data;
	data.m_count = track->m_tickRacers;
	for (int racer = 0; racer < data.m_count; ++racer)
	{
		for (int axis = 0; axis < 3; ++axis)
		{
			data.m_xyz[racer][axis] = track->m_tickRacerPos[racer][axis] + track->m_tickRacerMove[racer][axis] * shift;
		}
	}
	SlRenderer::AddRenderTask(track, &Track::FramePositions_Task, &data, sizeof(data));
	++SeTickRate::g_statRacerFrames;
}

void Track::FramePositions_Task(SlRenderContext& context, void* data)
{
	const int* const count = static_cast<const int*>(data);
	WriteRacerPositions(context, reinterpret_cast<const float*>(count + 1), *count);
}

// The track shader's racer position constants: no slot and no offsets until found; the first entity
// instance with a "trackshader" material (any case) gives the material and, per racer, the slot and
// offset of its gRacerPosRadius<i> float4 constant.
void Track::InitMaterials_Task(SlRenderContext& context, void*)
{
	m_constantBufferSlot = 0xFFFFFFFF;
	for (unsigned int racer = 0; racer < 10; ++racer)
	{
		m_racerPositionOffsets[racer] = -1;
	}
	SeManagerBase* const manager = SeEntityManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = SeEntityManager::ms_pSE_RTTI_SINGLETON->m_pInstances->begin(); node != SeEntityManager::ms_pSE_RTTI_SINGLETON->m_pInstances->end(); ++node)
	{
		SeInstanceNode* const instance = static_cast<SeInstanceNode*>(node->second);
		if (instance == 0 || instance->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) == 0)
		{
			continue;
		}
		SeInstanceEntityNode* const entity = static_cast<SeInstanceEntityNode*>(instance);
		if (entity->m_pSceneEntity.Get() == 0 || entity->m_pSceneEntity->GetModel().Get() == 0)
		{
			continue;
		}
		const SlResPtr<SlModel> model = entity->m_pSceneEntity->GetModel();
		unsigned int count = model->m_materialCount;
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlResPtr<SlMaterial2> material = model->GetMaterial(context, i);
			SlStringT<char> name(material->m_pName);
			name.SetToLower();
			if (name.FindFirst("trackshader") != -1)
			{
				m_pMaterial = material.Get();
				for (unsigned int racer = 0; racer < 10; ++racer)
				{
					SlStringT<char> constant;
					constant.Sprintf("gRacerPosRadius%i", racer);
					const SlShaderConstantDesc* const desc = material->FindBufferMember(context, constant.GetHash(), &count);
					if (desc != 0 && desc->m_class == 1 && desc->m_columns == 4 && desc->m_type == 0)
					{
						m_constantBufferSlot = count;
						m_racerPositionOffsets[racer] = desc->m_offset;
					}
				}
				--SeEntityManager::ms_pSE_RTTI_SINGLETON->m_instanceWalks;
				SeEntityManager::ms_pSE_RTTI_SINGLETON->m_instanceLock.Unlock();
				return;
			}
		}
	}
	--SeEntityManager::ms_pSE_RTTI_SINGLETON->m_instanceWalks;
	SeEntityManager::ms_pSE_RTTI_SINGLETON->m_instanceLock.Unlock();
}

TrackObject30::~TrackObject30()
{
}

// The track's lens flare: the first definition whose name holds the track's entity name is instanced under
// the scene root. It is an error when none is found. Returns whether one was made.
int Track::InitLensFlare()
{
	int created = 0;
	if (m_lensFlare.Get() == 0)
	{
		const TrackInfo* const info = m_pInfo;
		const char* const entityName = info->m_pTrackEntity;
		SeManagerBase* const manager = SePostFxManager::ms_pSE_RTTI_SINGLETON;
		manager->m_definitionLock.Lock();
		++manager->m_definitionWalks;
		const SeManagedNodeMap::const_iterator end = SePostFxManager::ms_pSE_RTTI_SINGLETON->m_pDefinitions->end();
		for (SeManagedNodeMap::const_iterator node = SePostFxManager::ms_pSE_RTTI_SINGLETON->m_pDefinitions->begin(); node != end; ++node)
		{
			SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(node->second);
			if (!definition->IsA(SeDefinitionLensFlareNode::m_SE_RTTI))
			{
				continue;
			}
			const char* const definitionName = definition->GetName();
			if (SlStringT<char>::FindInStringNoCase(definitionName, entityName, -1) == -1)
			{
				continue;
			}
			const SePtr<SeNodeBase> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
			const SePtr<SeInstanceNode> parent(static_cast<SeInstanceNode*>(root.Get()));
			SlStringT<char> instanceName;
			instanceName.Sprintf("%s_Instance", definition->GetName());
			m_lensFlare = SePtr<SeInstanceNode>(definition->Instance(instanceName.AsChar(), parent.Get(), 1).Get());
			created = 1;
			SeNodeBase::AddToResolveList(m_lensFlare.Get());
			SeNodeBase::ResolveNodes();
			break;
		}
		--SePostFxManager::ms_pSE_RTTI_SINGLETON->m_definitionWalks;
		SePostFxManager::ms_pSE_RTTI_SINGLETON->m_definitionLock.Unlock();
		if (m_lensFlare.Get() == 0)
		{
			SlDebugPrintf(SlDebugLevel_Info, "Failed To Find or Create Lens Flare For Track: \"%s\" (%s)", info->m_pDisplayName, info->m_pTrackEntity);
		}
	}
	return created;
}

// a camera group of that name: from the folder of that short name every camera under each child
// (paired with the child; both unhidden, flag 4) and the children's animation streams stopped
// (weight 0), or else every camera under the entity whose name starts so; the group keeps the
// name, the value and the pairs (only when one was found)
void Track::InitScenicCameras(const char* name, float value)
{
	if (m_pRoot.Get() == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> folder(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstanceByShortName(name).Get());
	int children = 0;
	if (folder.Get() != 0)
	{
		for (SeGraphNode* child = folder->m_pFirstChild.Get(); child != 0; child = child->m_pNextSibling.Get())
		{
			++children;
		}
	}
	if (children != 0)
	{
		Track_AnimatedCameraGroup* const group = new Track_AnimatedCameraGroup;
		if (group == 0)
		{
			return;
		}
		int total = 0;
		for (SeGraphNode* child = folder->m_pFirstChild.Get(); child != 0; child = child->m_pNextSibling.Get())
		{
			Se_TPointerArray<SeGraphNode> cameras;
			SeGraphNodeFindVisitor visitor = { &cameras };
			child->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, 0);
			total += cameras.GetSize();
		}
		Track_ScenicCamera* const entries = new Track_ScenicCamera[total];
		if (entries == 0)
		{
			return;
		}
		int index = 0;
		for (SeGraphNode* child = folder->m_pFirstChild.Get(); child != 0 && index < total; child = child->m_pNextSibling.Get())
		{
			Se_TPointerArray<SeGraphNode> cameras;
			SeGraphNodeFindVisitor visitor = { &cameras };
			child->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, 0);
			for (unsigned int i = 0; i < cameras.GetSize() && index < total; ++i)
			{
				SeGraphNode* const camera = cameras[i];
				entries[index].m_pRoot = child;
				entries[index].m_pCamera = camera;
				camera->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
				++index;
			}
			Se_TPointerArray<SeGraphNode> streams;
			SeGraphNodeFindVisitor streamVisitor = { &streams };
			child->VisitDecendantsThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI, streamVisitor, 0);
			for (unsigned int i = 0; i < streams.GetSize(); ++i)
			{
				static_cast<SeInstanceAnimationStreamNode*>(streams[i])->m_weight = 0.0f;
			}
			child->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
		}
		if (index != 0)
		{
			strncpy(group->m_name, name, sizeof(group->m_name) - 1);
			group->m_count = index;
			group->m_unknown40 = value;
			group->m_pCameras = entries;
			m_cameraGroups.push_back(group);
		}
	}
	else
	{
		const SePtr<SeGraphNode> entity(SeEntityManager::ms_pSE_RTTI_SINGLETON->FindInstanceByPartialName(name, 0).Get());
		if (entity.Get() == 0)
		{
			return;
		}
		Track_AnimatedCameraGroup* const group = new Track_AnimatedCameraGroup;
		if (group == 0)
		{
			return;
		}
		Se_TPointerArray<SeGraphNode> cameras;
		SeGraphNodeFindVisitor visitor = { &cameras };
		entity->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, 0);
		const int total = cameras.GetSize();
		Track_ScenicCamera* const entries = new Track_ScenicCamera[cameras.GetSize()];
		if (entries == 0)
		{
			return;
		}
		unsigned int index = 0;
		for (; index < cameras.GetSize(); ++index)
		{
			entries[index].m_pRoot = entity.Get();
			entries[index].m_pCamera = cameras[index];
		}
		if (index != 0)
		{
			Se_TPointerArray<SeGraphNode> streams;
			SeGraphNodeFindVisitor streamVisitor = { &streams };
			entity->VisitDecendantsThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI, streamVisitor, 0);
			for (unsigned int i = 0; i < streams.GetSize() && static_cast<int>(index) < total; ++i)
			{
				static_cast<SeInstanceAnimationStreamNode*>(streams[i])->m_weight = 0.0f;
			}
			strncpy(group->m_name, name, sizeof(group->m_name) - 1);
			group->m_count = index;
			group->m_unknown40 = value;
			group->m_pCameras = entries;
			m_cameraGroups.push_back(group);
		}
	}
}

// a track root not yet in the graph goes under the scene root (AddChildTail) and is noted;
// the lens flare is made and the track starts disabled
void Track::AddToWorld()
{
	SeInstanceNode* const root = m_pRoot;
	if (root != 0)
	{
		const SeGraphNode* const parent = static_cast<SeGraphNode*>(root)->GetParent().Get();
		if (parent == 0)
		{
			const SePtr<SeGraphNode> scene(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
			scene->AddChildTail(SePtr<SeGraphNode>(m_pRoot.Get()));
			m_hasRoot = 1;
		}
	}
	InitLensFlare();
	Disable();
}

void Track::Update()
{
	EntityVisibilityManager::ms_Singleton.OnMainThreadUpdate();
	if (m_firstUpdateDone != 0 || RaceHandler::m_pTrack == 0)
	{
		return;
	}
	LightSetInfo* const lights = m_pLights;
	if (lights != 0)
	{
		lights->FirstTimeInit();
	}
	InitLensFlare();
	m_firstUpdateDone = 1;
}

// Every entity with the tag is culled for this drive mode.
void Track::AddToEntityVisibility(const char* tag, eDriveMode mode)
{
	Se_TPointerArray<SeManagedNode> found;
	const SeManagerBase* const manager = SeApp::ms_pSingleton->FindManager("SeEntityManager");
	if (manager != 0 && manager->FindInstancesByTag(tag, found) != 0)
	{
		for (unsigned int i = 0; i < found.GetSize(); ++i)
		{
			if (found[i]->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
			{
				EntityVisibilityManager::ms_Singleton.AddEntity(found[i], mode, 1, 0);
			}
		}
	}
}

// The destructor: out of the world, the entity visibility manager detached (render task) when it is
// attached, the node references dropped, the start infos' slot matrices and the start infos, the
// camera rails, lights, portals and camera groups freed, the small objects and PVS bytes deleted,
// no material and no racer position constants.
Track::~Track()
{
	if (g_Track_FrameTrack == this)  // not in the original
	{
		g_Track_FrameTrack = 0;
	}
	RemoveFromWorld();
	if (EntityVisibilityManager::ms_Singleton.m_attached != 0)
	{
		SlRenderer::AddRenderTask(&EntityVisibilityManager::ms_Singleton, &EntityVisibilityManager::Detach_Task, 0, 0);
	}
	m_pRoot = static_cast<SeInstanceNode*>(0);
	m_pEffectsNode = static_cast<SeInstanceNode*>(0);
	m_pNode = static_cast<SeNodeBase*>(0);
	m_node1C = static_cast<SeNodeBase*>(0);
	for (unsigned int i = 0; i < m_numStarts; ++i)
	{
		if (m_pStarts[i].m_pSlots != 0)
		{
			delete[] m_pStarts[i].m_pSlots;
		}
		m_pStarts[i].m_pSlots = 0;
	}
	if (m_pStarts != 0)
	{
		delete[] m_pStarts;
		m_pStarts = 0;
		m_numStarts = 0;
	}
	delete[] m_pCameraRails;
	m_pCameraRails = 0;
	m_numCameraRails = 0;
	if (m_pLights != 0)
	{
		m_pLights->FlushTransitions();
		m_pLights = 0;
	}
	if (m_pPortals != 0)
	{
		delete[] m_pPortals;
		m_pPortals = 0;
		m_count = 0;
	}
	for (unsigned int i = 0; i < m_cameraGroups.size(); ++i)
	{
		Track_AnimatedCameraGroup* const group = m_cameraGroups[i];
		if (group != 0)
		{
			delete[] group->m_pCameras;
			delete group;
		}
	}
	m_cameraGroups.clear();
	if (m_pLights != 0)
	{
		m_pLights->FlushTransitions();
	}
	delete m_pHandle2C;
	delete m_pObject30;
	delete[] m_pPvs;
	m_pMaterial = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_racerPositionOffsets[i] = -1;
	}
	m_constantBufferSlot = 0xFFFFFFFF;
}

// The constructor. In the approvals viewer the first entity tagged "Track" (else "Arena") in the editor managers
// becomes the node with a render instance under it; the scene, starter locators, PVS, start and grid data, rails,
// lights, portals, camera groups and entity visibility are then set up.
Track::Track(TrackInfo* info, TrackCreation& creation)
	: m_pInfo(info)
	, m_pRoot(0)
	, m_pNode(0)
	, m_node1C(0)
	, m_pEffectsNode(0)
	, m_pHandle2C(0)
	, m_pPvs(0)
	, m_pCameraRails(0)
	, m_extentsCentre(SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f))
	, m_extentsHalfSize(SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f))
	, m_firstUpdateDone(0)
	, m_lensFlare(0)
{
	static const char* k_AREA_TAG = "Track";                               // 0x00B7A5B0
	static const char* k_AREA_TAG_ARENA = "Arena";                         // 0x00B7A5AC
	static const char* cEntityMgrs[3] =
	{
		"SeAreaManager",
		"SeEntityManager",
		"TrackEditorManager",
	};  // 0x00B7A5B4
	m_count = 0;
	m_pPortals = 0;
	m_pCameraGroup = 0;
	m_cameraGroups.clear();
	m_hasRoot = 0;
	m_pStarts = 0;
	m_numStarts = 0;
	m_unknown0 = 0;
	m_node1C = static_cast<SeNodeBase*>(0);
	m_node1C = static_cast<SeNodeBase*>(0);
	m_pLights = 0;
	m_pNode = static_cast<SeNodeBase*>(0);
	if (g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer)
	{
		for (unsigned int i = 0; i < 3; ++i)
		{
			if (m_pRoot.Get() != 0)
			{
				break;
			}
			Se_TPointerArray<SeManagedNode> found;
			const SeManagerBase* const manager = SeApp::ms_pSingleton->FindManager(cEntityMgrs[i]);
			if (manager != 0 &&
				(manager->FindInstancesByTag(k_AREA_TAG, found) != 0 || manager->FindInstancesByTag(k_AREA_TAG_ARENA, found) != 0))
			{
				for (unsigned int j = 0; j < found.GetSize(); ++j)
				{
					if (found[j]->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
					{
						m_pNode = found[j];
						const SePtr<SeGraphNode> render(SeCreateNode<TrackRenderInstanceNode>());
						static_cast<SeGraphNode*>(m_pNode.Get())->AddChildTail(SePtr<SeGraphNode>(render.Get()));
						break;
					}
				}
			}
		}
	}
	m_pRoot = SeCreateNode<TrackRenderInstanceNode>();
	m_pEffectsNode = SeCreateNode<SeInstanceTransformNode>();
	m_pRoot.Get()->AddChildTail(SePtr<SeGraphNode>(m_pEffectsNode.Get()));
	InitStarterLocators();
	InitPVS(creation.m_pPvsFile);
	InitStartFinish();
	InitStartLines(kNumStartLineTypes);
	InitGridPositions(kNumGridPositions);
	InitCameraRails();
	m_pLights = &g_LightSetInfo;
	m_pLights->InitLightSetAnims();
	m_firstUpdateDone = 0;
	InitTrackPortals();
	InitScenicCameras("TrackIntroCameras", kScenicCameraValue);
	InitScenicCameras("GridCameras", kScenicCameraValue);
	m_pObject30 = new TrackObject30(creation);
	m_pMaterial = 0;
	m_tickRacers = 0;  // not in the original
	m_tickRacersValid = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_racerPositionOffsets[i] = -1;
	}
	m_constantBufferSlot = 0xFFFFFFFF;
	SlRenderer::AddRenderTask(this, &Track::InitMaterials_Task, 0, 0);
	CalculateNetworkExtents();
	AddToEntityVisibility("EntityVisibility", ::eDriveMode_Any);
	AddToEntityVisibility("EntityVisibilityAir", ::eDriveMode_Plane);
	AddToEntityVisibility("EntityVisibilityLand", ::eDriveMode_Car);
	AddToEntityVisibility("EntityVisibilityWater", ::eDriveMode_Boat);
}
