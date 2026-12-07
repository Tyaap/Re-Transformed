#pragma once
#include "cFrontEndScene.h"

class CSizedStringGen;
class GPInfo;

class cGrandPrixDiffSelect : public ::cFrontEndScene
{
public:
    virtual ~cGrandPrixDiffSelect(); // 0x008CA570
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008CB3C0
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x008CA180
    virtual void PreUpdate() override; // 0x008CABD0
    virtual void Update() override; // 0x008CB160
    virtual void PostUpdate() override; // 0x008CA240
    virtual void ClearData() override; // 0x008CA3D0
    virtual void Finish() override; // 0x008CA450
    virtual void OnSceneData(void*) {}  // guessed: PC-only empty function after AfterUpdate, no caller found

    virtual void MouseMenu_AreaClicked(unsigned int);
    virtual void MouseMenu_AreaPressed(unsigned int) override {};  // IMouseMenu slot 1 (folded: ret 4)
    virtual void MouseMenu_AreaRollOver(unsigned int) override;

    cGrandPrixDiffSelect();  // 0x008C9F80
    void Setup3dScene();  // 0x008CA0E0
    void DisplayInfo();  // 0x008CA620
    void SetDifficulty(unsigned int, bool);  // 0x008CAA00

    bool m_goBack; // +0x1C
    unsigned int m_selected; // +0x20
    char m_unknown24[0x4];
    CSizedStringGen * m_pShortText; // +0x28
    CSizedStringGen * m_pBestTimeText; // +0x2C
    unsigned int m_maxSelection; // +0x30
    float m_timer; // +0x34
    GPInfo * m_pGrandPrix; // +0x38
    bool m_reselected; // +0x3C
};
