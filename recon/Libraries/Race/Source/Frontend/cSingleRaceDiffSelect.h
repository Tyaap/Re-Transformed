#pragma once
#include "cFrontEndScene.h"

class CStringGenerator;

class cSingleRaceDiffSelect : public ::cFrontEndScene
{
public:
    virtual ~cSingleRaceDiffSelect(); // 0x008CD050
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008CDA00
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x008CCB20
    virtual void PreUpdate() override; // 0x008CD2C0
    virtual void Update() override; // 0x008CD7A0
    virtual void PostUpdate() override; // 0x008CCBE0
    virtual void ClearData() override; // 0x008CA3D0
    virtual void Finish() override; // 0x008CCD70
    virtual void OnSceneData(void*) {}  // guessed: PC-only empty function after AfterUpdate, no caller found

    virtual void MouseMenu_AreaPressed(unsigned int) override {};  // IMouseMenu slot 1 (folded: ret 4)
    virtual void MouseMenu_AreaRollOver(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    cSingleRaceDiffSelect();  // 0x008CC9A0
    void Setup3dScene();  // 0x008CCAB0
    void OverrideInfo();  // 0x008CCE90 [callgraph2]
    void SetDifficulty(unsigned int, bool);  // 0x008CD0F0 [callgraph2]

    bool m_goBack; // +0x1C
    unsigned int m_selected; // +0x20
    char m_unknown24[0x4];
    CStringGenerator * m_pOwned; // +0x28
    unsigned int m_maxSelection; // +0x2C
    float m_timer; // +0x30
    bool m_reselected; // +0x34
};
