#pragma once
#include "HomingBoltReticuleParams.h"
#include "HUDObject.h"

namespace HUD { class HUDObject_LockOnReticule; }

// Base class given by hand (docs/Overrides.csv).
namespace HUD {
// Guessed: the names (behaviour). The homing bolt reticule in m_state, HUDObject_Reticule's states without the overheat (names kept from the old file-local consts).
enum HomingBoltReticuleState
{
    HomingBoltReticuleState_Idle = 0,
    HomingBoltReticuleState_Acquiring = 1,
    HomingBoltReticuleState_Locked = 2,
    HomingBoltReticuleState_Losing = 3,
    HomingBoltReticuleState_Cooling = 4,
};

class HUDObject_HomingBoltReticule : public HUD::HUDObject
{
public:
    void SetHasTarget(unsigned int);  // 0x0071B9C0 [fp-callees]
    void SetParams(const HUD::HomingBoltReticuleParams&);  // 0x0071BA70 [callers2]

    HUD::HUDObject_LockOnReticule * m_locks[5]; // +0x2C
    int m_objectRow; // +0x40
    HUD::HomingBoltReticuleState m_state; // +0x44
    char m_unknown48[0xC];
    float m_lostTimer; // +0x54
    char m_unknown58[0x4];
    HUD::HomingBoltReticuleParams m_params; // +0x5C
};
}
