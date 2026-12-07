#pragma once
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

namespace HUD {
class HUDOverlayDisplayListNode : public SeInstanceNode
{
public:
    virtual ~HUDOverlayDisplayListNode(); // 0x00674100
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual void OnRender() override; // 0x00674160
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006740C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006740C0
    virtual SeManagerBase * GetManager() const override; // 0x00674140
    virtual int GetManagerListVisible() override; // 0x006740D0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006740E0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006740F0

    static SE_RTTI m_SE_RTTI;  // 0x00EBD2C8

    HUDOverlayDisplayListNode();  // 0x006740A0
    void CreateDisplayList(const char*, unsigned int);  // 0x00674590

    unsigned int m_renderList; // +0x80
    unsigned int m_windowMask; // +0x84
};
}
