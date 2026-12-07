#pragma once
#include "vector"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cFrontEndScene.h"

class CSizedStringGen;

class cWorldTourSelectEvent : public ::cFrontEndScene
{
public:
    virtual ~cWorldTourSelectEvent(); // 0x0080A5F0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0080C870
    virtual void PreUpdate() override; // 0x0080A630
    virtual void Update() override; // 0x0080B600
    virtual void PostUpdate() override; // 0x00805C90
    virtual void ClearData() override; // 0x00805640
    virtual void Finish() override; // 0x008056E0

    static bool m_bGoToChapterSelect;  // 0x00C4E615
    static bool m_bResetAssets;  // 0x00C4E614
    static bool m_bReturnToWorldTourSelectEvent;  // 0x00C4E616
    static unsigned int m_uiSelectedEvent[10];  // 0x00B96EA0

    static int GetIslandLocator(int);  // 0x00804EB0
    static int GetAbsoluteIslandLocator(unsigned int);  // 0x00805060 [callers2]
    void CheckFurtherIslandUnlock();  // 0x008051F0
    void HighlightIslandInfo();  // 0x00805310
    void Update2dMove();  // 0x00805420 [fp-callees]
    static void PlayCameraZoom(bool);  // 0x008058F0
    static void PlayUnlockAnimations(unsigned int);  // 0x00805910
    void PlayCharacterAnimation(unsigned int);  // 0x00805940
    void StopCharacterAnimation();  // 0x008059E0
    static void Setup3dScene();  // 0x00805A40 [callgraph2]
    void UpdateCharacterAnimation();  // 0x00805EB0
    bool IsCharacterAnimationPlaying();  // 0x00805F70
    void ResetPadlockUnlockAnimation(bool);  // 0x00805F90
    cWorldTourSelectEvent();  // 0x008060F0 [scored]
    // ~cWorldTourSelectEvent();  // 0x00806430
    void PlayAppropriate3dPadlockAnim(bool);  // 0x00806540
    void OverrideDetails(bool);  // 0x008066F0
    void BuildUpGrid();  // 0x00808590
    void CheckAndMoveCam(unsigned int, bool);  // 0x0080ADD0 [callers2]
    void Trigger2dMove(unsigned int);  // 0x0080B280 [fp-callees]
    void MoveDirectlyToNode(unsigned int);  // 0x0080C3F0 [callers2]

    CSizedStringGen * m_pStarText; // +0x1C
    CSizedStringGen * m_pTexts[10]; // +0x20
    CSizedStringGen * m_pUnlockNumber; // +0x48
    CSizedStringGen * m_unknown4C; // +0x4C
    CSizedStringGen * m_pRacerName; // +0x50
    CSizedStringGen * m_pTokens; // +0x54
    bool m_back; // +0x58
    char m_credits; // +0x59
    char m_nextChapter; // +0x5A
    char m_warpGate; // +0x5B
    unsigned char m_unknown5C; // +0x5C
    char m_characterUnlock; // +0x5D
    char m_warpUnlocking; // +0x5E
    unsigned int m_displayedStars; // +0x60
    float m_starTimer; // +0x64
    ::std::vector< unsigned int > m_list; // +0x68
    unsigned int m_characterAsset; // +0x78
    ::c3dManager::ObjectAnimation m_characterAnimation; // +0x7C
    ::c3dManager::ObjectAnimation m_islandAnimation; // +0x80
    char m_moveFinished; // +0x84
    float m_time; // +0x88
    float m_targetX; // +0x8C
    float m_targetY; // +0x90
    float m_stepX; // +0x94
    float m_stepY; // +0x98
    char m_twoStages; // +0x9C
    unsigned int m_direction; // +0xA0
    float m_firstTime; // +0xA4
    float m_secondTime; // +0xA8
    unsigned int m_maxRow; // +0xAC
    float m_idleTime; // +0xB0
    char m_secondStage; // +0xB4
};
