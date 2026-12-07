// The full minimap track: one vertex pair per navigation waypoint (its two track edges: the waypoint link's
// edge points, or the waypoint position moved half the HUD track width along the side vector (up x direction,
// flattened onto the ground when the HUD asks), the second vertex with w 1), shared by one mesh per racing line.
// A mesh (0x60 bytes) holds its bounding box, the vertices and indices and their counts, its colour (red, green,
// blue from the racing line flags 0x10 / 0x20 / 0x08, alpha 0xFF), its fade flags (bit 0 shown, bit 1 fading in,
// bit 2 fading out) and its current and target colour multipliers. A racing line's mesh has two triangles per
// segment whose waypoints are both drawn (waypoint flags 0x38), found through a map (std::map<void*, unsigned short>) from the
// Members: MiniMapTrackGen_Base (allocated bytes, player, bounding box, vertices, racing line meshes) plus
// m_created. Assumed: the member names (Libraries/Race/Source/RacingGame/MiniMapRacingLineMesh.h for the meshes).
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/HUDSetup.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "MiniMapTrackGen_Full.h"
#include "MiniMap_functions.h"

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <map>
#include <math.h>
#include <new>
#include <stddef.h>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kWaypointFlags_Drawn = 0x38;

	// the waypoint is drawn (one of the flags 0x38), in line on the PC
	// kept: a function of the original's anonymous namespace
	unsigned int IsValidWaypoint(const Siff::NavData::NavWaypoint& waypoint)
	{
		return waypoint.m_lineFlags & kWaypointFlags_Drawn;
	}
}

namespace MiniMap
{
	MiniMapTrackGen_Full::MiniMapTrackGen_Full()
	{
		m_created = 0;
	}

	MiniMapTrackGen_Full::~MiniMapTrackGen_Full()
	{
		ReleaseMeshes();
		RacingLineMesh* const meshes = m_pMeshes;
		m_lineCount = 0;
		if (meshes != 0)
		{
			delete[] meshes;
		}
		m_pMeshes = 0;
	}

	void MiniMapTrackGen_Full::ReleaseMeshes()
	{
		for (unsigned int i = 0; i < m_lineCount; ++i)
		{
			operator delete[](m_pMeshes[i].m_pIndices);
			m_pMeshes[i].m_pIndices = 0;
			m_pMeshes[i].m_pVertices = 0;
			m_pMeshes[i].m_indexCount = 0;
			m_pMeshes[i].m_vertexCount = 0;
		}
		operator delete[](m_pVertices);
		m_pVertices = 0;
		m_vertexCount = 0;
		m_unknown44 = 0;
	}

	// fades each racing line's mesh in (white) or, when the line is hidden (flags 0x280), out to
	// the HUD's hidden alpha; the fade flags settle once the alpha arrives
	void MiniMapTrackGen_Full::Update()
	{
		if (m_created == 0)
		{
			return;
		}
		const Racer* const player = m_pPlayer;
		if (player == 0)
		{
			return;
		}
		const int control = player->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			return;
		}
		const NavRacingLineLocation* const location = &player->m_lineTracker.m_location;
		if (location == 0 || player->m_lineTracker.m_location.m_pLine == 0)
		{
			return;
		}
		const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
		if (navigation == 0)
		{
			return;
		}
		m_playerLine = navigation->GetRacingLineIndex(player->m_lineTracker.m_location.m_pLine);
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		const MiniMapSetupRecord* const setup = &GameDatabase::m_HUDSetup->m_miniMap;
		SlSimdMath::SlVector4 shown;
		SlSimdMath::SlVec(SlSimdMath::cOne).Store(shown);
		for (unsigned int i = 0; i < m_lineCount; ++i)
		{
			const Siff::NavData::NavRacingLine* const line = &navigation->m_pRacingLines[i];
			const bool hidden = line != 0 && (line->m_flags & (Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked)) != 0;
			SlSimdMath::SlVector4 hiddenColour;
			SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, 0.0f, setup->m_inactiveRacingLineAlpha)).Store(hiddenColour);
			if (hidden)
			{
				m_pMeshes[i].m_target = hiddenColour;
				if ((m_pMeshes[i].m_fadeFlags & RacingLineMesh::kFade_Shown) != 0)
				{
					m_pMeshes[i].m_fadeFlags &= ~RacingLineMesh::kFade_In;
					m_pMeshes[i].m_fadeFlags |= RacingLineMesh::kFade_Out;
				}
			}
			else
			{
				m_pMeshes[i].m_target = shown;
				if ((m_pMeshes[i].m_fadeFlags & RacingLineMesh::kFade_Shown) == 0)
				{
					m_pMeshes[i].m_fadeFlags |= RacingLineMesh::kFade_In;
					m_pMeshes[i].m_fadeFlags &= ~RacingLineMesh::kFade_Out;
				}
			}
			const float step = setup->m_racingLineFadeSpeed * frameTime;
			SlMoveTowards(&m_pMeshes[i].m_current.X(), m_pMeshes[i].m_target.X(), step);
			SlMoveTowards(&m_pMeshes[i].m_current.Y(), m_pMeshes[i].m_target.Y(), step);
			SlMoveTowards(&m_pMeshes[i].m_current.Z(), m_pMeshes[i].m_target.Z(), step);
			SlMoveTowards(&m_pMeshes[i].m_current.W(), m_pMeshes[i].m_target.W(), step);
			RacingLineMesh* const mesh = &m_pMeshes[i];
			const float currentAlpha = mesh->m_current.W();
			const float targetAlpha = mesh->m_target.W();
			if ((mesh->m_fadeFlags & RacingLineMesh::kFade_In) == 0)
			{
				if ((mesh->m_fadeFlags & RacingLineMesh::kFade_Out) != 0 && targetAlpha == currentAlpha && setup->m_inactiveRacingLineAlpha == targetAlpha)
				{
					mesh->m_fadeFlags &= ~RacingLineMesh::kFade_Shown;
					m_pMeshes[i].m_fadeFlags &= ~RacingLineMesh::kFade_Out;
				}
			}
			else if (targetAlpha == currentAlpha && 1.0f == targetAlpha)
			{
				mesh->m_fadeFlags |= RacingLineMesh::kFade_Shown;
				m_pMeshes[i].m_fadeFlags &= ~RacingLineMesh::kFade_In;
			}
		}
	}

	void MiniMapTrackGen_Full::CreateVertices()
	{
		const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
		if (navigation == 0)
		{
			return;
		}
		const unsigned int waypoints = navigation->m_waypointCount;
		const MiniMapSetupRecord* const settings = &GameDatabase::m_HUDSetup->m_miniMap;
		m_vertexCount = waypoints * 2;
		SlSimdMath::SlVector4* const vertices = new (4) SlSimdMath::SlVector4[waypoints * 2];
		const unsigned int bytes = m_vertexCount * 0x10;
		m_pVertices = vertices;
		memset(vertices, 0, bytes);
		SlDebugPrintfNoLevel("MiniMap::MiniMapTrackGen_Full::CreateVertices - allocated %.3fkB\n", static_cast<double>(static_cast<float>(bytes) * 0.0009765625f));
		m_allocatedBytes += bytes;
		for (unsigned int i = 0; i < waypoints; ++i)
		{
			const Siff::NavData::NavWaypoint* const waypoint = const_cast<Siff::NavData::Navigation*>(navigation)->GetWaypoint(static_cast<int>(i));
			if (waypoint == 0)
			{
				continue;
			}
			const bool valid = IsValidWaypoint(*waypoint) != 0;
			SlSimdMath::SlVector4* const pair = &m_pVertices[i * 2];
			const Siff::NavData::NavWaypointLink* const link = waypoint->m_pLinks;
			if (link == 0)
			{
				pair[0].X() = 0.0f;
				pair[0].Y() = 0.0f;
				pair[0].Z() = 0.0f;
				pair[0].W() = 0.0f;
				pair[1].X() = 0.0f;
				pair[1].Y() = 0.0f;
				pair[1].Z() = 0.0f;
				pair[0].W() = 0.0f;
			}
			else
			{
				using namespace SlSimdMath;
				SlVec side = Cross3(SlVec(waypoint->m_side), SlVec(waypoint->m_up));
				if (settings->m_alignTrackUpToYAxis != 0)
				{
					side = Normalise3(side - Dot3Splat(side, SlVec(cYAxis)) * SlVec(cYAxis));
				}
				SlVector4 edges[2];
				if (settings->m_useFixedTrackWidth != 0)
				{
					const float half = settings->m_trackWidth * 0.5f;
					const SlVec position = SlVec(waypoint->m_position);
					edges[0] = position - SplatX(SlVec(_mm_load_ss(&half))) * side;
					edges[1] = SplatX(SlVec(_mm_load_ss(&half))) * side + position;
				}
				else
				{
					edges[0] = SlVec(link->m_farCrossSectionStart);
					edges[1] = SlVec(link->m_farCrossSectionEnd);
				}
				const SlVector4& edge0 = edges[0];
				const SlVector4& edge1 = edges[1];
				pair[0].X() = edge0.X();
				pair[0].Y() = edge0.Y();
				pair[0].Z() = edge0.Z();
				pair[0].W() = 0.0f;
				pair[1].X() = edge1.X();
				pair[1].Y() = edge1.Y();
				pair[1].Z() = edge1.Z();
				pair[1].W() = 1.0f;
			}
			if (valid)
			{
				MiniMap::Min(waypoint->m_position, m_boundsMin, m_boundsMin);
				MiniMap::Max(waypoint->m_position, m_boundsMax, m_boundsMax);
			}
		}
	}

	void MiniMapTrackGen_Full::CreateRacingLines(std::map<void*, unsigned short>& indices)
	{
		const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
		if (navigation == 0)
		{
			return;
		}
		const unsigned int lines = navigation->m_lineCount;
		m_lineCount = lines;
		m_pMeshes = new (0x10) RacingLineMesh[lines];
		unsigned int bytes = m_lineCount * sizeof(RacingLineMesh);
		for (unsigned int i = 0; i < m_lineCount; ++i)
		{
			const Siff::NavData::NavRacingLine* const line = &navigation->m_pRacingLines[i];
			const unsigned int segments = line->m_count;
			m_pMeshes[i].m_indexCount = segments * 6;
			m_pMeshes[i].m_pIndices = static_cast<short*>(operator new[](m_pMeshes[i].m_indexCount * 2, 4));
			memset(m_pMeshes[i].m_pIndices, 0, m_pMeshes[i].m_indexCount * 2);
			bytes += m_pMeshes[i].m_indexCount * 2;
			unsigned int quads = 0;
			for (unsigned int s = 0; s < segments; ++s)
			{
				const Siff::NavData::NavRacingLineSeg* const segment = line->GetSegment(s);
				Siff::NavData::NavWaypoint* const from = segment->m_pLink->m_pFrom;
				Siff::NavData::NavWaypoint* const to = segment->m_pLink->m_pTo;
				const std::map<void*, unsigned short>::iterator fromIndex = indices.find(from);
				const std::map<void*, unsigned short>::iterator toIndex = indices.find(to);
				if (fromIndex == indices.end() || toIndex == indices.end() || IsValidWaypoint(*from) == 0
					|| IsValidWaypoint(*to) == 0)
				{
					continue;
				}
				const short a = static_cast<short>(fromIndex->second * 2);
				const short b = static_cast<short>(toIndex->second * 2);
				short* const triangles = m_pMeshes[i].m_pIndices + quads * 6;
				triangles[0] = a;
				triangles[1] = static_cast<short>(a + 1);
				triangles[2] = static_cast<short>(b + 1);
				triangles[3] = static_cast<short>(b + 1);
				triangles[4] = b;
				triangles[5] = a;
				MiniMap::Min(from->m_position, m_pMeshes[i].m_boundsMin, m_pMeshes[i].m_boundsMin);
				MiniMap::Max(from->m_position, m_pMeshes[i].m_boundsMax, m_pMeshes[i].m_boundsMax);
				MiniMap::Min(to->m_position, m_pMeshes[i].m_boundsMin, m_pMeshes[i].m_boundsMin);
				MiniMap::Max(to->m_position, m_pMeshes[i].m_boundsMax, m_pMeshes[i].m_boundsMax);
				++quads;
			}
			m_pMeshes[i].m_indexCount = quads * 6;
			const unsigned int lineFlags = line->m_flags;
			unsigned char* const colour = m_pMeshes[i].m_colourBytes;
			colour[1] = (lineFlags & 0x20) != 0 ? 0xFF : 0;
			colour[0] = (lineFlags & 0x10) != 0 ? 0xFF : 0;
			colour[2] = (lineFlags & 0x08) != 0 ? 0xFF : 0;
			colour[3] = 0xFF;
		}
		m_allocatedBytes += bytes;
		SlDebugPrintfNoLevel("MiniMap::MiniMapTrackGen_Full::CreateRacingLines - allocated %.3fkB\n", static_cast<double>(static_cast<float>(bytes) * 0.0009765625f));
	}

	void MiniMapTrackGen_Full::CreateIndices()
	{
		const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
		if (navigation == 0)
		{
			return;
		}
		const unsigned int waypoints = navigation->m_waypointCount;
		std::map<void*, unsigned short> indices;
		for (unsigned short i = 0; i < waypoints; ++i)
		{
			void* const waypoint = const_cast<Siff::NavData::Navigation*>(navigation)->GetWaypoint(i);
			if (waypoint != 0)
			{
				indices[waypoint] = i;
			}
		}
		CreateRacingLines(indices);
	}

	void MiniMapTrackGen_Full::CreateMeshes()
	{
		if (m_created != 0)
		{
			return;
		}
		CreateVertices();
		CreateIndices();
		m_playerLine = 0;
		for (unsigned int i = 0; i < m_lineCount; ++i)
		{
			m_pMeshes[i].m_pVertices = m_pVertices;
			m_pMeshes[i].m_vertexCount = m_vertexCount;
		}
		m_created = 1;
	}
}
