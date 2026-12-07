#pragma once
// Hand-written. The records of a ghost recording (Zeitgeist), laid out from Zeitgeist::Clear,
// RecordDirect, FinishRecord and Compress: 600 samples of the vehicle's position and orientation
// (0x20 bytes each) and up to eight drive mode changes (8 bytes each).
// Not verified against the running game. The names are assumed.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlQuaternion; }
namespace SlSimdMath { class SlVector4; }

struct ZeitgeistSample
{
	SlSimdMath::SlVector4 m_position;     // +0x00 (w 1)
	SlSimdMath::SlQuaternion m_rotation;  // +0x10
};

struct ZeitgeistModeChange
{
	float m_time;                           // +0x0 (99999.9 when unused)
	int m_driveMode;                        // +0x4
};
