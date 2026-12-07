#pragma once
#include "HUDObject.h"

class Racer;
namespace HUD { class HUDObject_NameTag; }
namespace HUD { class NameTagParams; }

namespace HUD {
class HUDObject_NameTagGroup : public HUD::HUDObject
{
public:
    virtual ~HUDObject_NameTagGroup(); // 0x00713750
    virtual void Reset() override; // 0x00713350
    virtual void Update(float) override; // 0x007133F0
    virtual void StartTransition(unsigned int) {} // 0x0068CB30
    virtual void Hide(unsigned int) override; // 0x00713440
    virtual void Show(unsigned int) override; // 0x00713470
    virtual void Enable() override; // 0x007134B0
    virtual void Disable() override; // 0x007134E0
    virtual void SetParams(const HUD::NameTagParams*, unsigned int); // 0x00713520

    HUDObject_NameTagGroup(unsigned int);  // 0x00712F20
    void SetName(unsigned int, const char*);  // 0x007136A0
    void ResetTags();  // 0x007136C0
    void SetTagValues(unsigned int, int, int);  // 0x007136E0
    void UpdateRacer(Racer*);  // 0x00713710

    HUD::HUDObject_NameTag * m_tags[10]; // +0x2C
};
}
