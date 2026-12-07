#pragma once
#include "cFrontEndScene.h"

class TrackInfo;

class cPartyPlayTrackSelect : public ::cFrontEndScene
{
public:
    virtual ~cPartyPlayTrackSelect(); // 0x007565D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0086A550
    virtual void PreUpdate() override; // 0x00868B20
    virtual void Update() override; // 0x00868F30
    virtual void PostUpdate() override; // 0x0086A840
    virtual void ClearData() override; // 0x00872900
    virtual void Finish() override; // 0x008674C0

    int IsTrackSelectable(unsigned int gp, unsigned int track);  // Declares IsTrackSelectable.
    int IsGPSelectable(unsigned int gp);  // Declares IsGPSelectable.
    void HideAllTrackStuff();  // 0x008783D0; folded with cSingleRaceTrackSelect::HideAllTrackStuff, so the generated header skips it
    static unsigned int m_uiSelectedGP;  // 0x00C529C8
    static unsigned int m_uiSelectedGPTrack;  // 0x00C529CC

    cPartyPlayTrackSelect();  // 0x00867480 [vtable-ref]
    void SetTrackNewToFalse();  // 0x008675F0 [callgraph3]
    static TrackInfo * GetSelectedTrack();  // 0x00867890
    void OverrideTrackTextures(bool);  // 0x008679B0
    void HideAllGpStuff();  // 0x00868050
    void Navigate(unsigned int);  // 0x00868440 [callgraph3]
    void OverrideTrophyTextures();  // 0x008689A0

    unsigned char m_backToNetType; // +0x1C
    bool m_goBack; // +0x1D
    char m_endGroup; // +0x1E
    char m_pad1F[0x1];
    char m_unknown20[0x30];
    float m_idleTime; // +0x50
};
