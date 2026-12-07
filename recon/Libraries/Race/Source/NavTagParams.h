#pragma once
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/RacingGame/ScreenMarkerBase.h"

// Base class given by hand (docs/Overrides.csv).
namespace HUD {
class NavTagParams : public HUD::ScreenMarkerBase
{
public:
    SlColour<0, 1, 2, 3> m_colour; // +0x40
    unsigned int m_icon; // +0x44
};
}
