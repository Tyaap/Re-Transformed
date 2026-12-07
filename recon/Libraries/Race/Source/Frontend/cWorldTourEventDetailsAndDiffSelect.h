#pragma once
#include "cFrontEndScene.h"

class CSizedStringGen;

class cWorldTourEventDetailsAndDiffSelect : public ::cFrontEndScene
{
public:
    virtual ~cWorldTourEventDetailsAndDiffSelect(); // 0x008BDF70
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008BF160
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x008BDD60
    virtual void PreUpdate() override; // 0x008BE8E0
    virtual void Update() override; // 0x008BEED0
    virtual void PostUpdate() override; // 0x008BF1E0
    virtual void ClearData() override; // 0x008CA3D0
    virtual void Finish() override; // 0x008BDE60
    virtual void OnSceneData(void*) {}  // guessed: PC-only empty function after AfterUpdate, no caller found

    virtual void MouseMenu_AreaPressed(unsigned int) override {};  // IMouseMenu slot 1 (folded: ret 4)
    virtual void MouseMenu_AreaRollOver(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    cWorldTourEventDetailsAndDiffSelect();  // 0x008BDA80
    // ~cWorldTourEventDetailsAndDiffSelect();  // 0x008BDCB0
    void DisplayInfo();  // 0x008BDFB0
    void SetDifficulty(unsigned int, bool);  // 0x008BE710

    unsigned int m_maxClass; // +0x1C
    unsigned char m_noAI; // +0x20
    bool m_back; // +0x21
    unsigned int m_selected; // +0x24
    char m_unknown28[0x4];
    CSizedStringGen * m_pXPText; // +0x2C
    CSizedStringGen * m_unknown30; // +0x30
    CSizedStringGen * m_pTargetText; // +0x34
    CSizedStringGen * m_pGoalText; // +0x38
    unsigned char m_reselected; // +0x3C
};
