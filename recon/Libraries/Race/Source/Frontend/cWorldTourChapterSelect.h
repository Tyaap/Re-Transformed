#pragma once
#include "cFrontEndScene.h"

class CSizedStringGen;

class cWorldTourChapterSelect : public ::cFrontEndScene
{
public:
    virtual ~cWorldTourChapterSelect(); // 0x008BA650
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008B98F0
    virtual void PreUpdate() override; // 0x008BB3D0
    virtual void Update() override; // 0x008BBB00
    virtual void PostUpdate() override; // 0x008B9960
    virtual void ClearData() override; // 0x008B9B40
    virtual void Finish() override; // 0x008B9BF0

    static unsigned int m_uiSelectedChapter;  // 0x00C55F1C
    unsigned int GetTrophyLocator(int offset);  // no PC copy (in line)

    void OverrideGlobalsInfo();  // 0x008B9D10
    void SortOutArrows();  // 0x008B9D70
    void MoveNavPanel(bool, bool);  // 0x008B9E40
    void SortOutHighlighter();  // 0x008B9FC0 [callgraph2]
    void SetupTrophyCoins(int, int, bool);  // 0x008BA050 [callgraph2]
    static int GetCoin(unsigned int);  // 0x008BA380 [file-fp]
    cWorldTourChapterSelect();  // 0x008BA4A0
    void Setup3dScene();  // 0x008BA710
    void SortOutNavPanel();  // 0x008BA800
    void MoveCamera(unsigned int, bool);  // 0x008BAB20 [callgraph3]
    static void PlayUnlockAnimations(unsigned int, bool);  // 0x008BAC50
    void OverrideChapterInfo();  // 0x008BB010

    CSizedStringGen * m_pStarsText; // +0x1C
    CSizedStringGen * m_pStarCountText; // +0x20
    CSizedStringGen * m_pPageText; // +0x24
    float m_idleTime; // +0x28
    bool m_back; // +0x2C
    unsigned int m_unknown30[7]; // +0x30
};

bool cWorldTourChapterSelect_UpdateTrophyUnlock();  // 0x008BADD0
