#pragma once
#include "cFrontEndScene.h"

class cOptionsAudio : public ::cFrontEndScene
{
public:
    virtual ~cOptionsAudio(); // 0x007565D0
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x008DEF80
    virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) override; // 0x008DF720
    virtual void TouchMenu_Progress() override; // 0x008DEF50
    virtual void PreUpdate() override; // 0x008DEA50
    virtual void Update() override; // 0x008DF1E0
    virtual void PostUpdate() override; // 0x008DECE0
    virtual void ClearData() override; // 0x008DEE40
    virtual void Finish() override; // 0x008DEE80

    static unsigned int m_uiSelectedPos;  // 0x00C57810

    cOptionsAudio();  // 0x008DE980 [vtable-ref]
    void SetOptionValue(unsigned int, unsigned int);  // 0x008DEFB0

    unsigned int m_effects; // +0x1C
    unsigned int m_music; // +0x20
    unsigned int m_voice; // +0x24
    unsigned int m_crowd; // +0x28
    unsigned int m_microphoneVolume; // +0x2C
    unsigned int m_microphoneOn; // +0x30
    unsigned int m_pushToTalk; // +0x34
    bool m_cancelled; // +0x38
};
