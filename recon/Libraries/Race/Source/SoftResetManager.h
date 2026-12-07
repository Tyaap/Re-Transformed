#pragma once
#include "SoftResetState.h"
#include "SoftResetType.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SoftResetManager : public SeManagerBase
{
public:
    virtual ~SoftResetManager(); // 0x0069DB30
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x0069D580
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnUpdate() override; // 0x0069D620
    virtual void OnTrigger() override; // 0x0069D5C0
    virtual void OnStopTrigger() override; // 0x0069D5F0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0069DA20
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0069DA20
    virtual SeManagerBase * GetManager() const override; // 0x0069DA60
    virtual int GetManagerListVisible() override; // 0x0069DA30
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0069DA40
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0069DA50
    virtual int OnOpen() override; // 0x005768C0
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x0075B850

    void SetSoftResetCallbackFunc(void (*callback)(SoftResetType));
    static SoftResetManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3F0
    static SE_RTTI m_SE_RTTI;  // 0x00EBEA88

    void EnableSystem();  // 0x0069D4D0
    void DisableSystem();  // 0x0069D4E0
    void EnablePolling();  // 0x0069D4F0
    void DisablePolling();  // 0x0069D500
    int Reset(SoftResetType);  // 0x0069D510
    int IsResetInProgress() const;  // 0x0069D550 [callgraph2]
    // SetSoftResetCallbackFunc(void (SoftResetType)*);  // 0x0069D560
    void ClearSoftResetCallbackFunc();  // 0x0069D570
    int RemoveListener(SoftResetInterface*);  // 0x0069D790
    int AddListener(SoftResetInterface*);  // 0x0069D870
    SoftResetManager();  // 0x0069D980

    SoftResetState * m_pState; // +0xD0
};
