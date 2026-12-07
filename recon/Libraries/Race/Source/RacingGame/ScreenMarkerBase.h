#pragma once
// Hand-written. HUD::ScreenMarkerBase, 0x40 bytes: what a marker drawn over the 3D view keeps of its screen position, its fade
// and the smoothing of both (RacerMarkerService works them out). HUD::NameTagParams and HUD::NavTagParams derive from it. The
// markers are sorted far to near with MarkerDepthComparer.
// Known: the offsets and the size (RacerMarkerService::UpdateSmoothPosition and UpdateOpacities use all of them; the nav
// markers start their own fields after them). Guessed: the member names. Not verified against the running game.
class Racer;

namespace HUD
{
	class ScreenMarkerBase
	{
	public:
		Racer* m_pViewRacer;          // +0x0 whose view the marker is drawn in
		float m_x;                      // +0x4 -1..1 across the view, then 0..1 once smoothed
		float m_y;                      // +0x8
		float m_lastX;                  // +0xC
		float m_lastY;                  // +0x10
		float m_depth;                  // +0x14 the distance (signed)
		union
		{
			unsigned int m_frame;       // +0x18 as the HUD object reads it
			float m_sortIndex;          // +0x18 place in the depth order, as the service writes it
		};
		float m_scale;                  // +0x1C
		float m_rotation;               // +0x20
		float m_lastRotation;           // +0x24
		float m_alpha;                  // +0x28 0: not shown
		float m_targetAlpha;            // +0x2C
		int m_resetSmooth;              // +0x30 1: the next update takes the position as it is
		float m_smoothBlend;            // +0x34
		float m_fade;                   // +0x38
		float m_targetFade;             // +0x3C
	};
}

// nearer first: the marker with the smaller depth sorts first
bool MarkerDepthComparer(const HUD::ScreenMarkerBase* const& first, const HUD::ScreenMarkerBase* const& second);   // 0x00887290
