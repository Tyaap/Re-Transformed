#pragma once
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SeAudio_Wwise_Event_InstanceNode;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_EventCallBack : public SlAudio_WwiseCallBackObject
{
public:
    SeAudio_Wwise_EventCallBack() : m_pNode(0) {}
    void OnCallBack(unsigned int, int, unsigned int*, float*);  // 0x004FC570

    SeAudio_Wwise_Event_InstanceNode * m_pNode; // +0x4
};

#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/kTriggerType.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
class SeMessageBase;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_Event_DefinitionNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~SeAudio_Wwise_Event_DefinitionNode();  // 0x004FC590
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA4D18
    int OnCreatedObjectFromFile();  // 0x004F6390
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6F00
    int OnCreate();  // 0x004FC430
    // ~SeAudio_Wwise_Event_DefinitionNode();  // 0x004FC590
    // GetSE_RTTI() const;  // 0x004FC600
    // GetManager() const;  // 0x004FC610
    // GetManagerListVisible();  // 0x004FC630
    // GetMetaFileSerialise() const;  // 0x004FC640
    // SetMetaFileSerialise(unsigned int);  // 0x004FC650
    SeOnGameResult OnGameStop(unsigned int);  // 0x004FC660
    SeAudio_Wwise_Event_DefinitionNode();  // 0x004FCDB0
    // ~SeAudio_Wwise_Event_DefinitionNode();  // 0x004FCE80
    SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int);  // 0x004FD3A0
    void OnTrigger();  // 0x004FD4A0
    void OnMessage(SeMessageBase*);  // 0x004FD570

    int m_unknownD0; // +0xD0
    SlStringT<char> m_eventName; // +0xD4
    unsigned int m_static; // +0xF4
    int m_triggered; // +0xF8
    ::kTriggerType m_triggerType; // +0xFC
    int m_simultaneousPlay; // +0x100
    unsigned int m_gameEvent; // +0x104
    int m_playingId; // +0x108
    float m_unknown10C; // +0x10C
    float m_attenuationScale; // +0x110
    int m_environmental; // +0x114
    unsigned int m_areaSound; // +0x118
    unsigned int m_comboIndex; // +0x11C  Guessed: the name.
    unsigned int m_prevComboIndex; // +0x120
};

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SeAudio_Wwise_Environment_Object;
class SeManagerBase;
class SlAudio_WwiseCallBackObject;

class SeAudio_Wwise_Event_InstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~SeAudio_Wwise_Event_InstanceNode(); // 0x004FD2A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F6980
    virtual int OnCreate() override; // 0x004FD330
    virtual int OnScheduledForDeletion() override; // 0x004FC8F0
    virtual void OnDelete() override; // 0x004FC7E0
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x004FC930
    virtual void OnUpdate() override; // 0x004FD820
    virtual int OnReset() override; // 0x004FCB80
    virtual void OnTrigger(); // 0x004FD040
    virtual void OnStopTrigger() override; // 0x004FC990
    virtual void OnMessage(SeMessageBase*) override; // 0x004FCF70
    virtual int OnPostLoadResolve() override; // 0x004FCC50
    virtual int OnCreatedObjectFromFile() override; // 0x004F63F0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004FC780
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004FC780
    virtual SeManagerBase *GetManager() const; // 0x004FC790
    virtual int GetManagerListVisible(); // 0x004FC7B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x004FC7C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x004FC7D0
    virtual void OnActivateUpdate() override; // 0x004FCCF0
    virtual void OnDeactivateUpdate() override; // 0x004FCD50
    virtual void OnUpdateWorldTransform() override; // 0x004FC9D0
    virtual void UpdatePosition(unsigned int); // 0x004FC9A0

    static SE_RTTI m_SE_RTTI;  // 0x00EB2C58

    bool IsPlaying();  // 0x004FC460
    void FadeEvent(int);  // 0x004FC490
    void SetActiveListeners(unsigned int);  // 0x004FC550
    SeAudio_Wwise_Event_InstanceNode();  // 0x004FC680
    void CleanUp();  // 0x004FC820
    int PostEventFromDef(unsigned int);  // 0x004FCA10 [fp-callees]
    int PostEvent(unsigned int, unsigned int);  // 0x004FCAF0
    // ~SeAudio_Wwise_Event_InstanceNode();  // 0x004FCF10
    void PostEvent(const char*, unsigned int);  // 0x004FD080 [callgraph3]
    void UpdateAudioViewCulling();  // 0x004FD650

    int m_registered; // +0x160
    unsigned int m_gameObject; // +0x164
    unsigned int m_unknown168; // +0x168
    SeWeakPtr<SlAudio_WwiseCallBackObject > m_pCallBack; // +0x16C
    int m_viewCulling; // +0x174
    float m_viewCullingThresh; // +0x178
    SeWeakPtr<SeAudio_Wwise_Environment_Object > m_pEnvironment; // +0x17C
    float m_attenuationOverride; // +0x184
    float m_attenuationSent; // +0x188
    unsigned int m_unknown18C; // +0x18C
};
