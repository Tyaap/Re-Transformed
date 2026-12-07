#pragma once
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SumoToolRenderNode : public SeInstanceNode
{
public:
    virtual ~SumoToolRenderNode(); // 0x004033F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x00536700
    virtual void OnDelete() override; // 0x00697A80
    virtual void OnRender() override; // 0x00697AA0
    virtual int OnCreatedObjectFromFile() override; // 0x00697C60
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403390
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403390
    virtual SeManagerBase * GetManager() const override; // 0x004033A0
    virtual int GetManagerListVisible() override; // 0x004033C0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004033D0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004033E0

    SumoToolRenderNode() { m_list = 0; m_renderListId = 0; m_cloneRenderListId = -1; }
    static SE_RTTI m_SE_RTTI;  // 0x00EA0708

    void SetCloneRenderList(unsigned int);  // 0x00697A70
    void SetRenderList(unsigned int);  // 0x00697B60 [scored]

    unsigned int m_list; // +0x80
    unsigned int m_renderListId; // +0x84
    unsigned int m_cloneRenderListId; // +0x88
};
