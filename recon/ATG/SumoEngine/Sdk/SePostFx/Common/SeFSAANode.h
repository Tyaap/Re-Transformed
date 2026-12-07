#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeFSAADefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005362B0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403820
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403820
    virtual SeManagerBase * GetManager() const override; // 0x00403830
    virtual int GetManagerListVisible() override; // 0x00403850
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403860
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403870
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x005367F0

    static SE_RTTI m_SE_RTTI;  // 0x00EB7150
};

#include "SePostFx/Common/SeFSAAParams.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;

class SeFSAAInstanceNode : public SeInstanceNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005362C0
    virtual int OnCreate() override; // 0x00536700
    virtual int OnScheduledForDeletion() override; // 0x00536280
    virtual void OnRender() override; // 0x005368D0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403880
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403880
    virtual SeManagerBase * GetManager() const override; // 0x00403890
    virtual int GetManagerListVisible() override; // 0x004038B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004038C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004038D0
    virtual void OnRemovedFromGraph() override; // 0x00536900
    virtual void OnAddedToGraph() override; // 0x0052AE90
    virtual void OnActivateRender() override; // 0x0052AE90
    virtual void OnDeactivateRender() override; // 0x00536900

    SeFSAAInstanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EB8920

    void OnUpdateForSceneManagerTask(SlRenderContext&, void*);  // 0x00536740

    SeFSAAParams m_params; // +0x80
};
