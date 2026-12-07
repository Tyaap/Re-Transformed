#pragma once
#include "cFrontEndScene.h"

class CSizedStringGen;

class cPartyPlayDiffSelect : public ::cFrontEndScene
{
public:
    virtual ~cPartyPlayDiffSelect(); // 0x008CBF00
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008CC920
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x008CCB20
    virtual void PreUpdate() override; // 0x008CC170
    virtual void Update() override; // 0x008CC650
    virtual void PostUpdate() override; // 0x008CB5A0
    virtual void ClearData() override; // 0x008CA3D0
    virtual void Finish() override; // 0x008CB730
    virtual void OnSceneData(void*) {}  // guessed: PC-only empty function after AfterUpdate, no caller found

    virtual void MouseMenu_AreaClicked(unsigned int) override;
    virtual void MouseMenu_AreaPressed(unsigned int) override {};  // IMouseMenu slot 1 (folded: ret 4)
    virtual void MouseMenu_AreaRollOver(unsigned int) override;

    cPartyPlayDiffSelect();  // 0x008CB440
    void Setup3dScene();  // 0x008CB530
    void OverrideInfo();  // 0x008CB8D0
    void SetDifficulty(unsigned int, bool);  // 0x008CBFA0

    bool m_leaveToNetType; // +0x1C
    bool m_goBack; // +0x1D
    unsigned int m_selected; // +0x20
    char m_unknown24[0x4];
    CSizedStringGen * m_pText; // +0x28
    unsigned int m_maxSelection; // +0x2C
    float m_timer; // +0x30
    bool m_reselected; // +0x34
};

void PartyPlay_LostConnectionPopupCallback(void* data, int answer);  // 0x0086ABD0
