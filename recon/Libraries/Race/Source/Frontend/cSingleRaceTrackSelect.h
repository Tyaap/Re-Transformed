#pragma once
#include "cFrontEndScene.h"

class TrackInfo;

class cSingleRaceTrackSelect : public ::cFrontEndScene
{
public:
    virtual ~cSingleRaceTrackSelect(); // 0x007565D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0087B920
    virtual void PreUpdate() override; // 0x00879E30
    virtual void Update() override; // 0x0087A290
    virtual void PostUpdate() override; // 0x0087BC20
    virtual void ClearData() override; // 0x00872900
    virtual void Finish() override; // 0x008785A0

    int IsTrackSelectable(unsigned int gp, unsigned int track);  // Declares IsTrackSelectable.
    int IsGPSelectable(unsigned int gp);  // Declares IsGPSelectable.
    void HideAllTrackStuff();  // Declares HideAllTrackStuff.
    static unsigned int m_uiSelectedSR;  // 0x00C53710
    static unsigned int m_uiSelectedSRTrack;  // 0x00C53714

    cSingleRaceTrackSelect();  // 0x00878390 [vtable-ref]
    static TrackInfo * GetSelectedTrack();  // 0x008788A0 [callgraph2]
    void OverrideTrackTextures(bool);  // 0x00878A00
    void HideAllGpStuff();  // 0x008790D0 [callgraph2]
    void SetTrackNewToFalse();  // 0x008794B0 [callgraph2]
    void AttachIslands(bool);  // 0x00879640 [fp-callees]
    void Setup3dScene();  // 0x008796F0
    void OverrideTrophyTextures();  // 0x00879750 [callgraph2]
    void Navigate(unsigned int);  // 0x008798D0 [callgraph3]

    bool m_goBack; // +0x1C
    float m_idleTime; // +0x20
    char m_endGroup; // +0x24
    char m_pad25[0x3];
    char m_unknown28[0x30];
    TrackInfo * m_pShownTrack; // +0x58
};
