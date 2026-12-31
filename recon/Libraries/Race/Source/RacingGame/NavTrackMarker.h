#pragma once
// A track marker of the navigation data (0x60 bytes each, Siff::NavData::Navigation holds m_markerCount of them).
// Guessed: the class and member names.
#include "SlMaths/Common/SlVector4.h"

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
			// m_flags: of a grid marker the vehicles that start there; of a jump. Guessed: the names.
			enum
			{
				kStart_Plane = 8,
				kStart_Car = 0x10,
				kStart_Boat = 0x20,
				kJump_Assisted = 1
			};

			// The marker types. Guessed: the enumerator names.
			enum eType
			{
				eType_Start = 2,              // a start position
				eType_NoCheckpoints = 3,      // the track has no checkpoints
				eType_Grid = 5,               // a grid position
				eType_Drift = 6,              // the track AI drifts from here (m_driftSide)
				eType_Jump = 13,               // a jump the jump assist helps over (flag 1)
				eType_NamedGrid = 17,          // a grid of a name (m_name); its waypoint gives the start racing line
				eType_DriftEnd = 18,           // the track AI stops drifting
				eType_NoCatchup = 19,          // no catch-up help here
				eType_AmbienceNone = 25,       // the level ambience: none (AudioState_Ambience2D)
				eType_AmbienceInterior = 26,   // the level ambience: AudioState_Interior
				eType_AmbienceExterior1 = 27,  // the level ambience: AudioState_Exterior_1
				eType_AmbienceExterior2 = 28,  // the level ambience: AudioState_Exterior_2
				eType_AmbienceExterior3 = 29,  // the level ambience: AudioState_Exterior_3
				eType_LightSetStart = 39,      // a light set transition starts
				eType_LightSetEnd = 40,        // a light set transition ends
				eType_CameraRailStart = 46,    // a camera rail starts
				eType_CameraRailEnd = 47,      // a camera rail ends
				eType_LineSwitch = 48,         // switches racing lines of its group on / off
				eType_Flight = 51,             // planes fly up from here
				eType_Braking = 52,            // a braking point; its group (0..2) picks the corner
				eType_Portal = 53              // a portal
			};

			SlSimdMath::SlVector4 m_position; // +0x00
			SlSimdMath::SlVector4 m_forward; // +0x10
			SlSimdMath::SlVector4 m_up; // +0x20 (the grid matrices' up: the ground ray runs along it)
			eType m_type; // +0x30
			char m_unknown34[0x4]; // +0x34
			Siff::NavData::NavWaypoint* m_pWaypoint; // +0x38 (fixed up from an offset on load)
			unsigned int m_nodeUid; // +0x3C (the group)
			float m_distance; // +0x40
			NavTrackMarker* m_pLinkedMarker; // +0x44 (the marker this one is linked to; fixed up from an offset on load)
			unsigned int m_unknown48; // +0x48
			union
			{
				struct
				{
					unsigned char m_flags; // +0x4C grid markers: the start types (0x8 rolling, 0x10 standing, 0x20 the third)
					unsigned char m_pad4D[0x3]; // +0x4D
				};
				TurnType m_driftSide; // +0x4C drift markers (type 6): the side the AI drifts to (0 = from the track)
			};
			char m_name[16]; // +0x50 (a named grid marker's grid name)
			static char ms_szSeachText[16];  // 0x00E9A304
		};
	}
}
