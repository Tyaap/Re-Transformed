#pragma once

class SeGraphNode;

namespace Siff { namespace NavData { class NavTrackMarker; } }

// one track portal: the node shown while the player is between the portal marker's track
// distance and its linked marker's
struct TrackPortal
{
	TrackPortal();  // 0x00732B00

	float m_startDistance; // +0x00
	float m_endDistance; // +0x04
	SeGraphNode* m_pNode; // +0x08
	Siff::NavData::NavTrackMarker* m_pMarker; // +0x0C
	unsigned int m_shown; // +0x10 the render mask last applied (-1 none)
};
