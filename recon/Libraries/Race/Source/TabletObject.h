#pragma once
#include "GenHashTable_HUDHashes.h"
#include "HUDObject.h"
#include "Libraries/Race/Source/HUDObjectID.h"

namespace HUD {
class TabletObject : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00711F50
    virtual void Update(float) override; // 0x007125A0
    virtual void Press(); // 0x00712A30
    virtual void Release(); // 0x00712A90
    virtual unsigned int GetTexture(); // 0x00711F40

    TabletObject(const char*, unsigned int, HUD::ObjectID, int, int, int, GenHashTable_HUDHashes, GenHashTable_HUDHashes, GenHashTable_HUDHashes, GenHashTable_HUDHashes);  // 0x00711ED0
    void ShowTouchFeedback(int);  // 0x00712820
    void ApplyPosition();  // 0x007129B0

    int m_object2C; // +0x2C
    int m_object30; // +0x30
    int m_buttonObject; // +0x34
    int m_pressed; // +0x38
    float m_x; // +0x3C
    float m_y; // +0x40
    float m_scaleX; // +0x44
    float m_scaleY; // +0x48
};
}

namespace HUD {
class HUDObject_TabletAcceleration : public HUD::TabletObject
{
public:
    virtual unsigned int GetTexture() override; // 0x00721B40

    HUDObject_TabletAcceleration(unsigned int);  // 0x00721AF0
};
}

namespace HUD {
class HUDObject_TabletRearView : public HUD::TabletObject
{
public:
    virtual unsigned int GetTexture() override; // 0x00721A90

    HUDObject_TabletRearView(unsigned int);  // 0x00721A40
};
}

namespace HUD {
class HUDObject_TabletSteering : public HUD::TabletObject
{
public:
    virtual void Update(float) override; // 0x00712AF0
    virtual void Hide(unsigned int) override; // 0x00712BC0
    virtual void Show(unsigned int) override; // 0x00712B70
    virtual void Enable() override; // 0x00712CD0
    virtual unsigned int GetTexture() override; // 0x00712B60

    HUDObject_TabletSteering(unsigned int);  // 0x00712B00
    bool IsPointInside(float, float);  // 0x00712C10
    void SetStickPosition(float, float);  // 0x00712DC0

    int m_areaObject; // +0x4C
    float m_stickX; // +0x50
    float m_stickY; // +0x54
    float m_baseX; // +0x58
    float m_baseY; // +0x5C
};
}

namespace HUD {
class HUDObject_TabletStunt : public HUD::TabletObject
{
public:
    virtual unsigned int GetTexture() override; // 0x00721A30

    HUDObject_TabletStunt(unsigned int);  // 0x007219E0
};
}

namespace HUD {
class HUDObject_TabletWeapon : public HUD::TabletObject
{
public:
    virtual unsigned int GetTexture() override; // 0x00721980

    HUDObject_TabletWeapon(unsigned int);  // 0x00721990
};
}
