#pragma once
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"

namespace Siff {
namespace NavData {
class NavStart
{
public:
    signed char m_kind; // +0x0
    unsigned int m_gridA[4]; // +0x4
    unsigned int m_gridB[5]; // +0x14
    unsigned int m_grid28; // +0x28
    unsigned int m_grid2C; // +0x2C
    Siff::NavData::NavTrackMarker * m_pMarker; // +0x30
    unsigned int m_grid34; // +0x34
    char m_unknown38[0x8]; // up to the class size 0x40
};
}
}
