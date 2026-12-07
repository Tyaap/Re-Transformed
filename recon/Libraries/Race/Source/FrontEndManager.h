#pragma once
#include "SceneRecord.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "sGameFile.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class FrontEndManager : public SeManagerBase
{
public:
    // the OnUpdate steps (m_state); Guessed: the names, from each step's work
    enum State
    {
        kState_LoadResources,
        kState_Voting,
        kState_ResourcesLoaded,
        kState_CreateScene,
        kState_TransitionIn,
        kState_StartTransitionOut,
        kState_TransitionOut,
        kState_Running
    };

    virtual ~FrontEndManager(); // 0x00682FC0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x00683000
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnUpdate() override; // 0x00683260
    virtual void OnTrigger() override; // 0x00683050
    virtual void OnStopTrigger() override; // 0x00683080
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00682C20
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00682C20
    virtual SeManagerBase * GetManager() const override; // 0x00682C60
    virtual int GetManagerListVisible() override; // 0x00682C30
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00682C40
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00682C50
    virtual int OnOpen() override; // 0x005768C0
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x0075B850

    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A414
    static SE_RTTI m_SE_RTTI;  // 0x00EB3AA0
    int IsTransitionFinished() const;  // 0x006829C0 (descriptive name; the transition and every item anim finished)

    void AddFrontEndResources(::sGameFile*);  // 0x006828B0
    void StartSceneTransition(bool);  // 0x00682920
    // IsTransitionFinished();  // 0x006829C0
    void CharSel_SelectCharacter(CollisionInfo&);  // 0x00682A50
    void TrackSel_SelectTrack(CollisionInfo&);  // 0x00682AC0
    FrontEndManager();  // 0x00682B90 [file-fp]
    void SetupScene(unsigned int);  // 0x00682C90
    void Start_Game(CollisionInfo&);  // 0x006830B0
    void Call(CollisionInfo&);  // 0x00683200 [const]

    SceneRecord * m_pScene; // +0xD0
    SlSingleTouchTracker m_tracker; // +0xD4
    unsigned int m_state; // +0x10C
    float m_fadeInTime; // +0x110
    float m_fadeTimer; // +0x114
    float m_fadeOutTime; // +0x118
    unsigned int m_nextScene; // +0x11C
    unsigned int m_car; // +0x120
    unsigned int m_track; // +0x124
};
