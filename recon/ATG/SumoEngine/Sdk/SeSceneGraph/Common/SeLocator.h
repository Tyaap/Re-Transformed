#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionLocatorNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionLocatorNode(); // 0x00565A30
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00565820
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00565920
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00565920
    virtual SeManagerBase *GetManager() const; // 0x00565930
    virtual int GetManagerListVisible(); // 0x00565950
    virtual unsigned int GetMetaFileSerialise() const; // 0x00565960
    virtual void SetMetaFileSerialise(unsigned int); // 0x00565970
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00565CB0

    static SE_RTTI m_SE_RTTI;  // 0x00EA6E58

    SeDefinitionLocatorNode();  // 0x00565850
    // ~SeDefinitionLocatorNode();  // 0x00565870
};

#include "SeCore/Common/SeCallback.h"

class SeManagerBase;

class SeInstanceLocatorNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceLocatorNode(); // 0x00565A70
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual int OnReset() override; // 0x005658B0
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00565980
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00565980
    virtual SeManagerBase *GetManager() const; // 0x00565990
    virtual int GetManagerListVisible(); // 0x005659C0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005659D0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005659E0

    static SE_RTTI m_SE_RTTI;  // 0x00EBD068

    SeInstanceLocatorNode();  // 0x00565880
    // ~SeInstanceLocatorNode();  // 0x005658A0
};
