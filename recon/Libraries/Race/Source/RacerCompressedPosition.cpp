#include "NetCompressedVector.h"
#include "RacerCompressedPosition.h"
#include <new>
#include "Libraries/Navigation/Game/Source/Navigation.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include <math.h>
#include <stdio.h>
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void RacerCompressedPosition::Initialise()
{
	m_relativeVector.Initialise();
	m_relative = 0;
}

int RacerCompressedPosition::ms_trackSetup;                                 // 0x00C40080
int RacerCompressedPosition::ms_allowRelative;                              // 0x00C4007C
// the box absolute positions are sent in: the default box (a point at the origin) until OnTrackSetup
__declspec(align(16)) SlAABB_CE RacerCompressedPosition::ms_absoluteBox;                       // 0x00C400D0
unsigned int RacerCompressedPosition::ms_absoluteBitsZ;                     // 0x00C40070
unsigned int RacerCompressedPosition::ms_absoluteBitsY;                     // 0x00C40074
unsigned int RacerCompressedPosition::ms_absoluteBitsX;                     // 0x00C40078

namespace
{
	const unsigned int kWaypointBits = 0xB;
	const unsigned int kMaxWaypoint = 0x7FF;
	const float kRelativeRange = 50.0f;
}

void RacerCompressedPosition::Write(SumoNet::NetOutPacket& packet) const
{
	if (RacerCompressedPosition::ms_allowRelative != 0 && m_relativeAllowed != 0)
	{
		packet.WriteBool(m_relative == 1);
	}
	if (m_relative != 0)
	{
		packet.Write(m_waypoint, kWaypointBits);
		m_relativeVector.Write(packet);
		return;
	}
	m_worldVector.Write(packet);
}

int RacerCompressedPosition::GetPacketSize() const
{
	int bits = (m_relative == 0 ? m_worldVector : m_relativeVector).GetBitSize();
	if (RacerCompressedPosition::ms_allowRelative != 0 && m_relativeAllowed != 0)
	{
		++bits;
	}
	return bits;
}

RacerCompressedPosition::RacerCompressedPosition(unsigned int relativeAllowed)
	: m_relativeAllowed(relativeAllowed), m_relative(0), m_relativeVector(-kRelativeRange, kRelativeRange, 0xD)
{
	m_relativeVector.Initialise();
	m_relative = 0;
}

// the destructor (the deleting one, and the body): both packed vectors go
RacerCompressedPosition::~RacerCompressedPosition()
{
}

// the offset from a waypoint, when the index fits in 11 bits, the waypoint exists and the
// offset is within 50 m on every axis (the waypoint index is kept either way); true when packed
int RacerCompressedPosition::CompressRelative(const SlSimdMath::SlVector4& vector, unsigned int waypoint)
{
	if (waypoint >= kMaxWaypoint)
	{
		return 0;
	}
	m_waypoint = waypoint;
	const Siff::NavData::NavWaypoint* const at = Siff::NavData::Navigation::s_pNavigation->GetWaypoint(static_cast<int>(waypoint));
	if (at == 0)
	{
		return 0;
	}
	SlSimdMath::SlVector4 offset;
	(SlSimdMath::SlVec(vector) - SlSimdMath::SlVec(at->m_position)).Store(offset);
	if (offset[0] < -kRelativeRange || offset[0] > kRelativeRange || offset[1] < -kRelativeRange || offset[1] > kRelativeRange ||
		offset[2] < -kRelativeRange || offset[2] > kRelativeRange)
	{
		return 0;
	}
	m_relativeVector.SetVector(offset);
	return 1;
}

SlSimdMath::SlVector4 RacerCompressedPosition::GetVector() const
{
	if (m_relative != 0)
	{
		const Siff::NavData::NavWaypoint* const at = Siff::NavData::Navigation::s_pNavigation->GetWaypoint(static_cast<int>(m_waypoint));
		SlSimdMath::SlVector4 out = SlSimdMath::SlVec(g_SlVector4_Zero);
		if (at != 0)
		{
			out = SlSimdMath::SlVec(at->m_position) + SlSimdMath::SlVec(m_relativeVector.GetVector());
		}
		return out;
	}
	return SlSimdMath::SlVec(m_worldVector.GetVector()) + SlSimdMath::SlVec(ms_absoluteBox.m_centre);
}

// the absolute vector's ranges: the world's half extents around its centre
void RacerCompressedPosition::SetAbsoluteConstraints()
{
	const SlSimdMath::SlVector4& half = ms_absoluteBox.m_extent;
	m_worldVector.Setup(-half[0], half[0], ms_absoluteBitsX, -half[1], half[1], ms_absoluteBitsY,
		-half[2], half[2], ms_absoluteBitsZ);
}

// the offset from the box's centre, packed over its extents (none until the track is set up)
bool RacerCompressedPosition::CompressAbsolute(const SlSimdMath::SlVector4& vector)
{
	if (ms_trackSetup == 0)
	{
		return true;
	}
	SetAbsoluteConstraints();
	SlSimdMath::SlVector4 offset;
	(SlSimdMath::SlVec(vector) - SlSimdMath::SlVec(ms_absoluteBox.m_centre)).Store(offset);
	return m_worldVector.SetVector(offset);
}

void RacerCompressedPosition::SetVector(const SlSimdMath::SlVector4& vector)
{
	m_relative = 0;
	CompressAbsolute(vector);
}

// near a waypoint the relative form is tried first; false when the absolute position had to be
// clamped
bool RacerCompressedPosition::SetVector(const SlSimdMath::SlVector4& vector, unsigned int waypoint)
{
	m_relative = 0;
	if (RacerCompressedPosition::ms_allowRelative != 0 && m_relativeAllowed != 0)
	{
		m_relative = CompressRelative(vector, waypoint);
	}
	if (m_relative != 0)
	{
		return true;
	}
	m_relative = 0;
	return CompressAbsolute(vector);
}

void RacerCompressedPosition::Read(SumoNet::NetInPacket& packet)
{
	if (RacerCompressedPosition::ms_allowRelative != 0 && m_relativeAllowed != 0)
	{
		m_relative = packet.ReadBool() ? 1 : 0;
	}
	if (m_relative != 0)
	{
		m_waypoint = packet.Read(kWaypointBits);
		m_relativeVector.Read(packet);
		return;
	}
	SetAbsoluteConstraints();
	m_worldVector.Read(packet);
}

// The range absolute positions are sent in, for the level being raced. A track with navigation data
// gives its network extents (and positions may also be sent relative to the path); otherwise the
// nodes tagged "BottomLeft" and "TopRight" mark the corners, in plan. With neither it is 1000 each
// way from the origin. Then the bits of each axis for its range at the precision wanted; if they
// come to too few, relative positions are no gain.
void RacerCompressedPosition::OnTrackSetup(Track* track)
{
	const float kDefaultHalfExtent = 1000.0f;
	const float kMargin = 400.0f;
	const unsigned int kRelativeBits = 0x32;
	const float kPrecision = 0.015f;

	SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(g_SlVector4_Zero);
	static const SlSimdConst::Vec4 kDefaultHalfExtents = { { 1000.0f, 1000.0f, 1000.0f, 0.0f } };
	SlSimdMath::SlVector4 halfExtent = SlSimdMath::ConstantAt(&kDefaultHalfExtents);
	ms_allowRelative = 0;
	if (Siff::NavData::Navigation::s_pNavigation != 0)
	{
		ms_allowRelative = 1;
		centre = SlSimdMath::SlVec(track->GetNetworkExtents()[0]);
		halfExtent = SlSimdMath::SlVec(track->GetNetworkExtents()[1]);
	}
	else if (SeLocatorManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		const SeManagerBase* const manager = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
		Se_TPointerArray<SeManagedNode > found;
		char tag[0x100];
		sprintf_s(tag, sizeof(tag), "BottomLeft");
		if (manager->FindInstancesByTag(tag, found) != 0)
		{
			const SePtr<SeInstanceTransformNode > bottomLeft(static_cast<SeInstanceTransformNode*>(found[0]));
			sprintf_s(tag, sizeof(tag), "TopRight");
			if (manager->FindInstancesByTag(tag, found) != 0)
			{
				const SlSimdMath::SlVector4 cornerA = SlSimdMath::SlVec(bottomLeft->m_world.row[3]);
				const SePtr<SeInstanceTransformNode > topRight(static_cast<SeInstanceTransformNode*>(found[0]));
				const SlSimdMath::SlVector4 cornerB = SlSimdMath::SlVec(topRight->m_world.row[3]);
				// the corners in plan, any way round; the height is not bounded by them
				SlSimdMath::SlVector4 lo = SlSimdMath::SlVec(g_SlVector4_Zero);
				SlSimdMath::SlVector4 hi = SlSimdMath::SlVec(g_SlVector4_Zero);
				lo.X() = cornerA.X() < cornerB.X() ? cornerA.X() : cornerB.X();
				lo.Y() = cornerA.Y() < cornerB.Y() ? cornerA.Y() : cornerB.Y();
				lo.Z() = cornerA.Z() < cornerB.Z() ? cornerA.Z() : cornerB.Z();
				hi.X() = cornerB.X() > cornerA.X() ? cornerB.X() : cornerA.X();
				hi.Y() = cornerB.Y() > cornerA.Y() ? cornerB.Y() : cornerA.Y();
				hi.Z() = cornerB.Z() > cornerA.Z() ? cornerB.Z() : cornerA.Z();
				halfExtent = (SlSimdMath::SlVec(hi) - SlSimdMath::SlVec(lo)) * SlSimdMath::SlVec(SlSimdMath::cHalf);
				centre = (SlSimdMath::SlVec(hi) + SlSimdMath::SlVec(lo)) * SlSimdMath::SlVec(SlSimdMath::cHalf);
				halfExtent.Y() = kDefaultHalfExtent;
			}
		}
	}

	ms_absoluteBox.Set(SlSimdMath::SlVec(centre), SlSimdMath::SlVec::Splat(kMargin) + SlSimdMath::SlVec(halfExtent));

	// the bits for which one step of the whole range is no more than the precision
	ms_absoluteBitsZ = 8;
	ms_absoluteBitsY = 8;
	ms_absoluteBitsX = 8;
	const float rangeX = ms_absoluteBox.m_extent[0] * 2.0f;
	while (static_cast<float>(rangeX / (1 << ms_absoluteBitsX)) > kPrecision && ms_absoluteBitsX++ < 32)
	{
	}
	const float rangeY = ms_absoluteBox.m_extent[1] * 2.0f;
	while (static_cast<float>(rangeY / (1 << ms_absoluteBitsY)) > kPrecision && ms_absoluteBitsY++ < 32)
	{
	}
	const float rangeZ = ms_absoluteBox.m_extent[2] * 2.0f;
	while (static_cast<float>(rangeZ / (1 << ms_absoluteBitsZ)) > kPrecision && ms_absoluteBitsZ++ < 32)
	{
	}
	if (ms_allowRelative != 0
		&& ms_absoluteBitsZ + ms_absoluteBitsY + ms_absoluteBitsX <= kRelativeBits)
	{
		RaceNetDebugPrintf("Relative positions are no better than absolute so reverting.\n");
		ms_allowRelative = 0;
	}
	ms_trackSetup = 1;
}
