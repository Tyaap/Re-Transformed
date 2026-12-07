#pragma once
#include "HUDObject.h"

namespace HUD {
class HUDObject_LetterBox : public HUD::HUDObject
{
public:
    virtual void Reset() {} // 0x0075B850
    virtual void Update(float) {} // 0x0068CB30

    HUDObject_LetterBox(unsigned int);  // 0x00717460
};
}
