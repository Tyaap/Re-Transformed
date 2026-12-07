#pragma once
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

namespace HUD {
class DisplayListNode : public SeInstanceNode
{
public:
    virtual ~DisplayListNode(); // 0x0066F930
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual int OnCreate() override; // 0x00536700
    virtual void OnRender() override; // 0x0066FB30
    virtual int OnCreatedObjectFromFile() override; // 0x00697C60
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0066F8F0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0066F8F0
    virtual SeManagerBase * GetManager() const override; // 0x0066F9A0
    virtual int GetManagerListVisible() override; // 0x0066F900
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0066F910
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0066F920

    static SE_RTTI m_SE_RTTI;  // 0x00EBAF20

    DisplayListNode();  // 0x0066F8D0
    void RemoveDisplayList();  // 0x0066F970 [scored]
    void CreateDisplayList(const char*, unsigned int, unsigned int);  // 0x00673190 [callgraph2]

    unsigned int m_renderList; // +0x80
    unsigned int m_viewportMask; // +0x84
};
}
