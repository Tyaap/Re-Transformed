#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeEntity.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionEntityShadowNode : public SeDefinitionEntityNode
{
public:
    virtual ~SeDefinitionEntityShadowNode() {} // 0x0054BD90
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0054C230
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0054BCF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0054BCF0
    virtual SeManagerBase *GetManager() const; // 0x0054BD00
    virtual int GetManagerListVisible(); // 0x0054BD20
    virtual unsigned int GetMetaFileSerialise() const; // 0x0054BD30
    virtual void SetMetaFileSerialise(unsigned int); // 0x0054BD40
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0054C140

    static SE_RTTI m_SE_RTTI;  // 0x00E9ACB8

    SeDefinitionEntityShadowNode();  // 0x0054BC60
};

class SeManagerBase;

// Base class given by hand (docs/Overrides.csv).
class SeInstanceEntityShadowNode : public SeInstanceEntityNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~SeInstanceEntityShadowNode();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA0248
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2)
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    void OnAddedToGraph();  // 0x0054BC80
    // GetSE_RTTI() const;  // 0x0054BDD0
    // GetManager() const;  // 0x0054BDE0
    // GetManagerListVisible();  // 0x0054BE00
    // GetMetaFileSerialise() const;  // 0x0054BE10
    // SetMetaFileSerialise(unsigned int);  // 0x0054BE20
    SeInstanceEntityShadowNode();  // 0x0054BE30
    // ~SeInstanceEntityShadowNode();  // 0x0054BE60
};
