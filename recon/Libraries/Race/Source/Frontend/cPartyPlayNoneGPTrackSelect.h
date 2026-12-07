#pragma once
#include "vector"
#include "cFrontEndScene.h"

class PPEventInfo;

class cPartyPlayNoneGPTrackSelect : public ::cFrontEndScene
{
public:
    virtual ~cPartyPlayNoneGPTrackSelect(); // 0x007565D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0086BE50
    virtual void PreUpdate() override; // 0x0086B5C0
    virtual void Update() override; // 0x0086B860
    virtual void PostUpdate() override; // 0x0086BF60
    virtual void ClearData() override; // 0x0086B150
    virtual void Finish() override; // 0x0086ABF0

    static unsigned int m_uiSelectedTrack;  // 0x00C52A78
    static ::std::vector<PPEventInfo * > m_AvailTracks;  // 0x00C52ABC
    void MarkAsOld();  // Declares MarkAsOld.

    void OverrideInfo();  // 0x0086AE80
    void Navigate(unsigned int);  // 0x0086B1D0
    cPartyPlayNoneGPTrackSelect();  // 0x0086C0C0 [vtable-ref]

    unsigned char m_backToNetType; // +0x1C
    unsigned char m_allUnlocked; // +0x1D
    bool m_goBack; // +0x1E
    float m_idleTime; // +0x20
};
