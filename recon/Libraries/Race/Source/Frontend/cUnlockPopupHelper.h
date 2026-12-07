#pragma once
#include "FeUnlock.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "cTouchMenuHelper.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cUnlockPopupTypes.h"
#include "cFrontEndScene.h"

class CSizedStringGen;

class cUnlockPopupHelper : public ::cFrontEndScene
{
public:
    virtual ~cUnlockPopupHelper(); // 0x008BC5D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008BC080
    virtual void PreUpdate() override; // 0x008BC610
    virtual void Update() override; // 0x008BD360
    virtual void PostUpdate() override; // 0x008BBDC0
    virtual void ClearData() override; // 0x008BBE70
    virtual void Finish() override; // 0x008BBF60

    static unsigned int m_FromScreenHash;  // 0x00C560BC
    static bool m_bJustTriggeredUnlockPopup;  // 0x00C560B9
    static bool m_bTriggeredUnlockPopup;  // 0x00C560B8

    void HideAllObjects();  // 0x008BBF80 [callgraph3]
    void StartFocus(unsigned int, unsigned int, float, float, bool);  // 0x008BC160
    void UpdateFocus();  // 0x008BC320 [callgraph2]
    cUnlockPopupHelper();  // 0x008BC420
    void OverrideData();  // 0x008BC880
    void AnimDetectAndStart();  // 0x008BD2B0 [callgraph2]

    unsigned char m_popupStarted; // +0x1C
    unsigned char m_firstPopup; // +0x1D
    unsigned int m_shown; // +0x20
    unsigned int m_current; // +0x24
    ResourceList m_resources; // +0x28
    CSizedStringGen * m_pNameText; // +0x2C
    unsigned char m_advanced; // +0x30
    unsigned char m_animFinished; // +0x31
    unsigned char m_upgrading; // +0x32
    unsigned char m_hasPopup; // +0x33
    unsigned int m_unlockA; // +0x34
    unsigned int m_unlockB; // +0x38
    unsigned char m_screenAnims; // +0x3C
    unsigned char m_eventOpening; // +0x3D
    unsigned char m_cupOpening; // +0x3E
    int m_eventsDone; // +0x40
    int m_cupsDone; // +0x44
    FeUnlock * m_pUnlock; // +0x48
    unsigned char m_hasExtraAnim; // +0x4C
    char m_extraAnimStart[50]; // +0x4D
    char m_extraAnimEnd[50]; // +0x7F
    char m_extraAnimObject[50]; // +0xB1
    char m_eventGroup[50]; // +0xE3
    unsigned int m_animHash; // +0x118
    unsigned char m_eventNotAnimated; // +0x11C
    unsigned char m_noLinkAnimating; // +0x11D
    char m_cupNode[50]; // +0x11E
    float m_gridX; // +0x150
    float m_gridY; // +0x154
    unsigned char m_focusDone; // +0x158
    unsigned char m_focusStarted; // +0x159
    float m_focusY; // +0x15C
    float m_focusX; // +0x160
    float m_focusTime; // +0x164
    float m_focusLength; // +0x168
    float m_focusStepX; // +0x16C
    float m_focusStepY; // +0x170
    unsigned char m_gridPlaced; // +0x174
    unsigned char m_pressed; // +0x175
    ::cTouchMenuHelper m_touchHelper; // +0x178
    ::cMouseMenuHelper m_mouseHelper; // +0x18C
    ::cTouchAreaList m_areas; // +0x1AC
    ::cUnlockUpgradeFinishedFn m_pUpgradeFinished; // +0x1EB0
};
