#pragma once
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "cMouseMenuHelper.h"
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "cFrontEndScene.h"

class CSizedStringGen;

class cLicenceStickerGrid : public ::cFrontEndScene
{
public:
    virtual ~cLicenceStickerGrid(); // 0x0086CF30
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0086D3E0
    virtual void PreUpdate() override; // 0x0086D630
    virtual void Update() override; // 0x0086D8A0
    virtual void PostUpdate() override; // 0x0086C5D0
    virtual void ClearData() override; // 0x0086C790
    virtual void Finish() override; // 0x0086C7F0

    static unsigned int m_uiSelectedPage;  // 0x00C52B3C
    static unsigned int m_uiSelectedPos;  // 0x00C52B38

    void UpdateArrows();  // 0x0086C3A0
    void ParseStickerString(char*, char*, unsigned int);  // 0x0086C6B0
    // ~cLicenceStickerGrid();  // 0x0086C8D0
    void OverrideHighlighterTexture();  // 0x0086C9B0
    cLicenceStickerGrid();  // 0x0086CD50 [scored]
    void OverrideHighlight();  // 0x0086CF70 [callgraph3]
    void OverrideStickers();  // 0x0086D010
    void Highlighter(unsigned int);  // 0x0086D430 [callers2]

    unsigned char m_goBack; // +0x1C
    ::cMouseMenuHelper m_mouseHelper; // +0x20
    ::cTouchMenuHelper m_touchHelper; // +0x40
    ::cTouchAreaList m_areas; // +0x54
    SlSingleTouchTracker m_tracker; // +0x1D58
    CSizedStringGen * m_pPageText; // +0x1D90
    CSizedStringGen * m_pProgressText; // +0x1D94
    CSizedStringGen * m_pHelpText; // +0x1D98
};

// the licence's stickers, and a grid page's
const unsigned int kNumStickers = 100;
const unsigned int kPerPage = 50;
