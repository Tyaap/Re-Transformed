#pragma once
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
// Hand-written. RaceHandler's scenic camera statics: the requested camera group (StartScenicCameras) and
// the one playing, each a camera group name, its eCameraGroupType and a camera index (-1 = none).
struct RaceHandlerScenicCamera
{
	const char* m_pGroup;
	int m_type;
	int m_index;
};
