#pragma once
// The per-viewport data of a viewport overlay node (the original's ViewportOverlayNodeRenderTaskData, 0x340 bytes): the overlay
// renderables (TargetingAir, TargetingSystem) fill it in on the update thread (UpdateRenderData), the node posts it to the render
// thread and the renderables draw from that copy (RenderTask). The node also turns the blocks below into HUD messages:
// the targeting box   (messages 0x23 shown / 0x24 hidden; TargetingSystem fills it)
// the air reticle     (messages 0x1F shown / 0x22 hidden; TargetingAir fills it)
// the target group    (messages 0x25 shown / 0x26 hidden; at most five points)
// The ten 0x30-byte entries and the matrix are only set up by the constructor and copied so far.
// Not verified against the running game. The member names (and ViewportOverlayTargetEntry / ViewportOverlayTargetGroup) are
// descriptive.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <stddef.h>
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

class SeWindowNode;

// a vector on a 16-byte boundary (the data is copied with aligned SSE moves)
typedef SlSimdMath::SlVector4 ViewportOverlayVector4;

// one of the ten entries at +0xC0 of the render data
class ViewportOverlayTargetEntry
{
public:
	ViewportOverlayTargetEntry()
		: m_unknown0(0), m_unknown4(0.0f), m_unknown8(1.0f), m_unknownC(0),
		m_unknown20(0.0f), m_unknown24(0.0f), m_unknown28(0.0f), m_unknown2C(0)
	{
		m_unknown10 = g_SlVector4_Zero;
	}

	int m_unknown0;                       // +0x00
	float m_unknown4;                     // +0x04
	float m_unknown8;                     // +0x08 (1)
	int m_unknownC;                       // +0x0C
	ViewportOverlayVector4 m_unknown10;    // +0x10
	float m_unknown20;                     // +0x20
	float m_unknown24;                     // +0x24
	float m_unknown28;                     // +0x28
	int m_unknown2C;                       // +0x2C
};

// the target group at +0x2A0 of the render data: its position and up to five points, each with a
// value (the HUD gets the position, the highlight flag, the count and each point's x, y and value)
class ViewportOverlayTargetGroup
{
public:
	enum { kMaxPoints = 5 };

	ViewportOverlayTargetGroup();                                           // 0x006510A0

	int m_active;                                   // +0x00
	int m_highlighted;                              // +0x04
	int m_count;                                    // +0x08
	ViewportOverlayVector4 m_points[kMaxPoints];    // +0x10
	int m_pointValues[kMaxPoints];                  // +0x60
	float m_unknown74[kMaxPoints];                 // +0x74
	ViewportOverlayVector4 m_position;              // +0x90
};

// the targeting box at +0x10 of the render data (TargetingSystem fills it): shown or not, the box's
// centre, its two screen corners and the target's distance (class and member names guessed)
class ViewportOverlayTargetBox
{
public:
	ViewportOverlayTargetBox()
		: m_active(0), m_point(g_SlVector4_Zero), m_screen(g_SlVector4_Zero), m_screen2(g_SlVector4_Zero),
		m_value(0.0f)
	{
	}

	int m_active;                           // +0x00
	ViewportOverlayVector4 m_point;         // +0x10
	ViewportOverlayVector4 m_screen;        // +0x20 (x, y sent)
	ViewportOverlayVector4 m_screen2;       // +0x30 (x, y sent)
	float m_value;                          // +0x40
};

class Racer;

class ViewportOverlayNodeRenderTaskData
{
public:
	ViewportOverlayNodeRenderTaskData();                                    // 0x00651120

	SeWindowNode* m_pWindow;                      // +0x00 the viewport's window (set each update)
	ViewportOverlayTargetBox m_targeting;           // +0x10
	SlSimdMath::SlMatrix4 m_unknown60;     // +0x60 (the identity)
	ViewportOverlayVector4 m_reticle;               // +0xA0 screen position (x, y sent)
	int m_reticleActive;                            // +0xB0
	Racer* m_pReticleTarget;                      // +0xB4 the racer in the reticle
	ViewportOverlayTargetEntry m_unknownC0[10];    // +0xC0
	ViewportOverlayTargetGroup m_targetGroup;       // +0x2A0
};
