#pragma once
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/GameManager.h"

class CRacerView
{
public:
    CRacerView();
    ~CRacerView();
    // ~CRacerView();  // 0x0082B8E0
    // CRacerView();  // 0x008C06A0
    void SetRacerIndex(int);  // 0x008C07A0
    bool SequenceStarted();  // 0x008C07B0
    bool SequenceComplete();  // 0x008C07D0
    void UpdateTimerAndWaiting(int, int);  // 0x008C07F0
    void Hide();  // 0x008C0A80
    void Show();  // 0x008C0AA0
    void SetHudVisible(int);  // 0x008C0AC0
    void SetSceneVisible(int);  // 0x008C0AD0
    void Release();  // 0x008C0AE0
    bool Init(int, int);  // 0x008C0B90
    void Update();  // 0x008C0D10

    int m_initialised; // +0x0
    StateTimer m_timer; // +0x4
    CSceneHelper m_helperA; // +0x10
    CSceneHelper m_helperB; // +0x6C
    int m_racerIndex; // +0xC8
    CSizedStringGen m_pointsText; // +0xCC
    CSizedStringGen m_finishedText; // +0xE0
    float m_sequenceTime; // +0xF4
    int m_markerShown; // +0xF8
    int m_nameTagShown; // +0xFC
    int m_hudVisible; // +0x100
    int m_sceneVisible; // +0x104
    int m_step; // +0x108
};

class CViewPortManager
{
public:
    bool Init();  // 0x008C0430 [scored]
    void Release();  // 0x008C0500
    void Update();  // 0x008C0540
    bool SequenceComplete();  // 0x008C0580 [file-fp]
    void Hide(unsigned int);  // 0x008C05C0
    void Show(unsigned int);  // 0x008C05F0
    void SetViewportFlags(int, int);  // 0x008C0620

    int m_numViews; // +0x0
    CRacerView m_views[5]; // +0x4
};

extern CViewPortManager g_ViewportManager;        // 0x00C50580
