#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeEntity.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionSkyNode : public SeDefinitionEntityNode
{
public:
    virtual ~SeDefinitionSkyNode() {} // 0x00537720
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00538260
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00537680
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00537680
    virtual SeManagerBase *GetManager() const; // 0x00537690
    virtual int GetManagerListVisible(); // 0x005376B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005376C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005376D0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00537B40

    static SE_RTTI m_SE_RTTI;  // 0x00EAC178

    SeDefinitionSkyNode();  // 0x005375F0
};

class SeManagerBase;

class SeInstanceSkyNode : public SeInstanceEntityNode
{
public:
    virtual ~SeInstanceSkyNode(); // 0x005377F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*); // 0x0079C370
    virtual int OnCreateObjects() override; // 0x00537610
    virtual int OnCreatedObjectFromFile(); // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00537760
    virtual SE_RTTI *GetSE_RTTIPtr() const; // 0x00537760
    virtual SeManagerBase *GetManager() const; // 0x00537770
    virtual int GetManagerListVisible(); // 0x00537790
    virtual unsigned int GetMetaFileSerialise() const; // 0x005377A0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005377B0
    virtual void OnRemovedFromGraph() override; // 0x00538230
    virtual void OnAddedToGraph() override; // 0x00538170

    static SE_RTTI m_SE_RTTI;  // 0x00EA91F8

    SeInstanceSkyNode();  // 0x005377C0
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x00537DB0
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x005380A0
};
