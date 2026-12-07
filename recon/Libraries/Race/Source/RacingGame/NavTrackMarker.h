#pragma once
// Hand-written (docs/Overrides.csv: hand). A track marker of the navigation data (0x60 bytes each,
// Siff::NavData::Navigation holds m_markerCount of them).
// Known: the size, the words the fix-up turns into pointers (the waypoint and one more) and the words the
// code reads (Navigation::FindTrackMarker / FindNextTrackMarker / CountTrackMarkersOfType and
// LightSetInfo::InitLightSetAnims): the type (0x27 / 0x28 start and end a light set transition), the group,
// which is the uid of the marker's node, and the track distance. Assumed: the class and member names.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

namespace Siff
{
	namespace NavData
	{
		class NavWaypoint;

		// Guessed: the names. The side of a turn: Navigation::CalcTurnTypes sets each segment's by the sign of
		// its turn; a drift marker names one, and the track AI drifts to it.
		enum TurnType
		{
			kTurn_Straight = 0,
			kTurn_Left = 1,
			kTurn_Right = 2
		};
	}
}

namespace Siff
{
	namespace NavData
	{
		class NavTrackMarker
		{
		public:
			// The marker types. Known: the type name (Wii U symbols) and the values; Guessed: the enumerator names.
			enum eType
			{
				eType_Start = 0x02,              // a start position
				eType_NoCheckpoints = 0x03,      // the track has no checkpoints
				eType_Grid = 0x05,               // a grid position
				eType_Drift = 0x06,              // the track AI drifts from here (m_driftSide)
				eType_Jump = 0x0D,               // a jump the jump assist helps over (flag 1)
				eType_NamedGrid = 0x11,          // a grid of a name (m_name); its waypoint gives the start racing line
				eType_DriftEnd = 0x12,           // the track AI stops drifting
				eType_NoCatchup = 0x13,          // no catch-up help here
				eType_AmbienceNone = 0x19,       // the level ambience: none (AudioState_Ambience2D)
				eType_AmbienceInterior = 0x1A,   // the level ambience: AudioState_Interior
				eType_AmbienceExterior1 = 0x1B,  // the level ambience: AudioState_Exterior_1
				eType_AmbienceExterior2 = 0x1C,  // the level ambience: AudioState_Exterior_2
				eType_AmbienceExterior3 = 0x1D,  // the level ambience: AudioState_Exterior_3
				eType_LightSetStart = 0x27,      // a light set transition starts
				eType_LightSetEnd = 0x28,        // a light set transition ends
				eType_CameraRailStart = 0x2E,    // a camera rail starts
				eType_CameraRailEnd = 0x2F,      // a camera rail ends
				eType_LineSwitch = 0x30,         // switches racing lines of its group on / off
				eType_Flight = 0x33,             // planes fly up from here
				eType_Braking = 0x34,            // a braking point; its group (0..2) picks the corner
				eType_Portal = 0x35              // a portal
			};

			SlSimdMath::SlVector4 m_position;     // +0x00
			SlSimdMath::SlVector4 m_forward;      // +0x10
			SlSimdMath::SlVector4 m_up;           // +0x20 (the grid matrices' up: the ground ray runs along it)
			eType m_type;                           // +0x30
			char m_unknown34[0x4];                  // +0x34
			Siff::NavData::NavWaypoint* m_pWaypoint;  // +0x38 (fixed up from an offset on load)
			unsigned int m_nodeUid;                 // +0x3C (the group)
			float m_distance;                       // +0x40
			NavTrackMarker* m_pLinkedMarker;      // +0x44 (the marker this one is linked to; fixed up from an offset on load)
			unsigned int m_unknown48;               // +0x48
			union
			{
				struct
				{
					unsigned char m_flags;          // +0x4C grid markers: the start types (0x8 rolling, 0x10 standing, 0x20 the third)
					unsigned char m_pad4D[0x3]; // +0x4D
				};
				TurnType m_driftSide;                  // +0x4C drift markers (type 6): the side the AI drifts to (0 = from the track)
			};
			char m_name[0x10];                      // +0x50 (a named grid marker's grid name)
		};
	}
}
