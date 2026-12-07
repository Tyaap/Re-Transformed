#pragma once
#include "cMouseMenuHelper.h"
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "FeLicenceInfo.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "cFrontEndScene.h"

class CSizedStringGen;

class cLicence : public ::cFrontEndScene
{
public:
    virtual ~cLicence(); // 0x00751C00
    virtual void Update() override; // 0x00751C40
    virtual void PostUpdate() override; // 0x007501D0
    virtual void ClearData() override; // 0x007502F0
    virtual void Finish() override; // 0x00750360

    static bool m_bIsNetworkEntry;  // 0x00BE0459
    static bool m_bTriggeredLicence;
    static unsigned int m_uiIndex;  // 0x00BE045C

    void ChangeLicenceBadge(unsigned int);  // 0x00750420
    static void SetLicenceType(bool, unsigned int);  // 0x00750990
    void OverrideData();  // 0x007509B0
    // ~cLicence();  // 0x007515B0
    void SetupLicenceView(bool);  // 0x00751680 [fp-callees]
    cLicence();  // 0x00751A60 [scored]

    char m_unknown1C[0x1];
    unsigned char m_goBack; // +0x1D
    unsigned char m_openStickers; // +0x1E
    unsigned char m_front; // +0x1F
    unsigned char m_flipping; // +0x20
    float m_unknown24; // +0x24
    CSizedStringGen * m_texts[20]; // +0x28
    unsigned char m_built; // +0x78
    ::cMouseMenuHelper m_mouseHelper; // +0x7C
    ::cTouchMenuHelper m_touchHelper; // +0x9C
    ::cTouchAreaList m_areas; // +0xB0
    SlSingleTouchTracker m_tracker; // +0x1DB4
    FeLicenceInfo * m_pOpponent; // +0x1DEC
};
