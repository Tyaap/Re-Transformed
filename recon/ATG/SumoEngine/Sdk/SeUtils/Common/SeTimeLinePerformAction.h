#pragma once
#include "SeCore/Common/SePtr.h"

#include "SeUtils/Common/SeTimeLineNodes.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionTimeLinePerformAction : public SeDefinitionTimeLineEventBaseNode
{
public:
    virtual ~SeDefinitionTimeLinePerformAction(); // 0x00661BB0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnPostLoadResolve() override; // 0x00661B60
    virtual int OnCreatedObjectFromFile() override; // 0x00573550
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00661B20
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00661B20
    virtual SeManagerBase * GetManager() const override; // 0x00661B70
    virtual int GetManagerListVisible() override; // 0x00661B30
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00661B40
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00661B50
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006623F0

    static SE_RTTI m_SE_RTTI;  // 0x00E9EA88

    SeDefinitionTimeLinePerformAction();  // 0x00661B90
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SeManagerBase;

class SeInstanceTimeLinePerformAction : public SeInstanceTimeLineEventNodeBase
{
public:
    // action values of m_startAction / m_endAction / m_updateAction; enumerator names from their attribute enum
    // strings ("Action None", "Action Stop Anim", ...), type name guessed
    enum EAction
    {
        Action_None, Action_StopAnim, Action_PlayAnim, Action_PauseAnim, Action_OnTrigger, Action_StopTrigger,
        Action_UpdateMonkeyBallRoll, Action_PlayCameoDropAnim, Action_CameoSpawnDropItem, Action_SetCameoFlag,
        Action_UnSetCameoFlag, Action_Enable, Action_Disable
    };
    virtual ~SeInstanceTimeLinePerformAction(); // 0x006624D0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00662830
    virtual int OnScheduledForDeletion() override; // 0x00661DB0
    virtual void OnUpdate() override; // 0x00661C80
    virtual int OnReset() override; // 0x00661BF0
    virtual int OnPostLoadResolve() override; // 0x006620D0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00661E90
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00661E90
    virtual SeManagerBase * GetManager() const override; // 0x00661ED0
    virtual int GetManagerListVisible() override; // 0x00661EA0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00661EB0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00661EC0
    virtual void OnEventStart() override; // 0x00661F10
    virtual void OnEventEnd() override; // 0x00661FF0
    virtual bool HasStartRecipient() override; // 0x00661EF0
    virtual bool HasEndRecipient() override; // 0x00661F00
    virtual void PerformAction(SePtr<SeNodeBase >, unsigned int); // 0x00662580

    static SE_RTTI m_SE_RTTI;  // 0x00EAAE78

    SeInstanceTimeLinePerformAction();  // 0x00661DE0

    int m_startAction; // +0xA0
    SePtr<SeNodeBase > m_startRecipient; // +0xA4
    unsigned int m_startUid; // +0xAC
    int m_endAction; // +0xB0
    unsigned int m_endUid; // +0xB4
    SePtr<SeNodeBase > m_endRecipient; // +0xB8
    int m_updateAction; // +0xC0
    unsigned int m_bitIndex; // +0xC4
    unsigned int m_unknownC8; // +0xC8
    unsigned int m_unknownCC; // +0xCC
    SlSimdMath::SlMatrix4 m_lastRecipientWorld; // +0xD0
};
