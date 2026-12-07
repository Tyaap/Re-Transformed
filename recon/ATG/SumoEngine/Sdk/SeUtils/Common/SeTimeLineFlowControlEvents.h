#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeUtils/Common/SeTimeLineNodes.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionTimeLineFlowControlEvent : public SeDefinitionTimeLineEventBaseNode
{
public:
    virtual ~SeDefinitionTimeLineFlowControlEvent() {} // 0x00572FC0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00574580
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00572EE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00572EE0
    virtual SeManagerBase *GetManager() const; // 0x00572EF0
    virtual int GetManagerListVisible(); // 0x00572F10
    virtual unsigned int GetMetaFileSerialise() const; // 0x00572F20
    virtual void SetMetaFileSerialise(unsigned int); // 0x00572F30
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00573470

    static SE_RTTI m_SE_RTTI;  // 0x00EAB338

    SeDefinitionTimeLineFlowControlEvent();  // 0x00572FA0

    unsigned int m_autoLoopCountReset; // +0x90
    unsigned int m_loopCount; // +0x94
};

class SeManagerBase;

class SeInstanceTimeLineFlowControlEvent : public SeInstanceTimeLineEventNodeBase
{
public:
    virtual ~SeInstanceTimeLineFlowControlEvent(); // 0x00573000
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00573580
    virtual int OnCreate() override; // 0x00573430
    virtual void OnUpdate() override; // 0x00573260
    virtual int OnReset() override; // 0x00572EC0
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00572F40
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00572F40
    virtual SeManagerBase *GetManager() const; // 0x00572F50
    virtual int GetManagerListVisible(); // 0x00572F70
    virtual unsigned int GetMetaFileSerialise() const; // 0x00572F80
    virtual void SetMetaFileSerialise(unsigned int); // 0x00572F90

    static SE_RTTI m_SE_RTTI;  // 0x00EB8458

    SeInstanceTimeLineFlowControlEvent();  // 0x00572EA0

    unsigned int m_loops; // +0xA0
};
