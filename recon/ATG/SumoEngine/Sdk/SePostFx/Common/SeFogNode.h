#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeFogDefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052AEF0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x004036C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004036C0
    virtual SeManagerBase * GetManager() const override; // 0x004036D0
    virtual int GetManagerListVisible() override; // 0x004036F0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403700
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403710
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052B670

    static SE_RTTI m_SE_RTTI;  // 0x00EB81F8
};

#include "SePostFx/Common/SeFogInstanceParams.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;

class SeFogInstanceNode : public SeInstanceNode
{
public:
    virtual ~SeFogInstanceNode(); // 0x004038E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052B010
    virtual int OnCreate() override; // 0x00687920
    virtual void OnRender() override; // 0x0052B750
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403760
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403760
    virtual SeManagerBase * GetManager() const override; // 0x00403770
    virtual int GetManagerListVisible() override; // 0x00403790
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004037A0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004037B0
    virtual void OnRemovedFromGraph() override; // 0x0052B770
    virtual void OnAddedToGraph() override; // 0x0052AE90
    virtual void OnActivateRender() override; // 0x0052AE90
    virtual void OnDeactivateRender() override; // 0x0052B770

    // the fog parameters start at their defaults (their constructor)
    SeFogInstanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EAE058

    // SeFogInstanceNode();  // 0x004037C0
    void OnUpdateForSceneManagerTask(SlRenderContext&, void*);  // 0x0052AF00
    void SetBlend(SlRenderContext&, SeFogInstanceNode*, SeFogInstanceNode*, float);  // 0x00862740

    SeFogInstanceParams m_params; // +0x80
};
