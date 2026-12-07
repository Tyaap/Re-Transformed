#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
namespace SlSimdMath { class SlVector4; }

namespace HUD {
class Minimap_Item
{
public:
    Minimap_Item();
    void Reset();
    void UpdateOpacityMul(unsigned int, float);  // 0x007220E0

    unsigned int m_type; // +0x0
    unsigned int m_icon; // +0x4
    int m_shown; // +0x8
    float m_alpha; // +0xC
    SlSimdMath::SlVector4 m_position; // +0x10
    float m_depth; // +0x20
    float m_scale; // +0x24
    float m_rotation; // +0x28
    int m_marked; // +0x2C
    float m_opacity; // +0x30
};
}

#include "HUDObject.h"
#include "Libraries/Race/Source/HUDObjectID.h"

namespace HUD {
class HUDObject_MiniMap : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00721D70
    virtual void Update(float) override; // 0x00722500
    virtual void Hide(unsigned int) override; // 0x00721EB0
    virtual void Show(unsigned int) override; // 0x00721E60
    virtual void OnTransitionOnStart() override; // 0x00721C90

    void CalcMiniMapViewport(float *);
    static void CalcScreenPos(SlSimdMath::SlVector4 &screen, const SlSimdMath::SlVector4 &projected, const SlSimdMath::SlVector4 &viewport, float offsetX, float offsetY);

    static void CalcClipPos(SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x00721B50
    // CalcScreenPos;  // 0x00721BF0
    void InternalReset();  // 0x00721CA0
    // CalcMiniMapViewport;  // 0x00721EF0 [file-fp]
    void OverrideKeyframe(HUD::ObjectID, const SlSimdMath::SlVector4&, float, float, float, float);  // 0x00721FA0
    HUDObject_MiniMap(unsigned int);  // 0x00722190 [vtable-ref]
    void UpdateIcon(HUD::Minimap_Item&, float);  // 0x007222A0 [const]

    HUD::Minimap_Item m_items[26]; // +0x30
    SlSimdMath::SlVector4 m_viewport; // +0x6B0
};
}
