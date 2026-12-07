#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/Wwise_ControlEvent.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeAudio_Wwise_ParamControl_InstanceNode;
class SeInstanceNode;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_ParamControl_DefinitionNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EAA4F8
    void OnUpdate();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 19)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6530
    SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int);  // 0x004FE500
    SeAudio_Wwise_ParamControl_InstanceNode * GetInstanceFromData(int);  // 0x004FE600 [callgraph2]
    SeAudio_Wwise_ParamControl_DefinitionNode();  // 0x004FE760
    // GetSE_RTTI() const;  // 0x004FE820
    // GetManager() const;  // 0x004FE830
    // GetManagerListVisible();  // 0x004FE850
    // GetMetaFileSerialise() const;  // 0x004FE860
    // SetMetaFileSerialise(unsigned int);  // 0x004FE870
    ~SeAudio_Wwise_ParamControl_DefinitionNode();  // 0x004FE880
    // ~SeAudio_Wwise_ParamControl_DefinitionNode();  // 0x004FE980
    void AddEvent(const SlStringT<char>&, int);  // 0x004FE9C0

    Se_TDataArray<Wwise_ControlEvent> m_events; // +0xD0
    char m_unknownE8[0x8];
    int m_environmental; // +0xF0
};

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SeAudio_Wwise_Environment_Object;
class SeManagerBase;
class SeMessageBase;
class SlAudio_WwiseCallBackObject;
class Wwise_ControlEvent;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_ParamControl_InstanceNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    int IsAnyEventPlaying();  // 0x004FD9F0
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EAD6D8
    int OnCreatedObjectFromFile();  // 0x004F6540
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6660
    void SetAudioOutputControllerMask(unsigned int);  // 0x004FD900 [scored]
    int PostEvent(const char*);  // 0x004FD930
    int PostEvent(unsigned int);  // 0x004FD960 [file-fp]
    int IsPlaying(Wwise_ControlEvent*);  // 0x004FD990
    // IsAnyEventPlaying();  // 0x004FD9F0
    void StopAll();  // 0x004FDA30 [callgraph2]
    int SetParameter(const char*, float);  // 0x004FDA40 [callgraph2]
    int SetParameter(unsigned int, float);  // 0x004FDA70
    int SetSwitch(unsigned int, unsigned int);  // 0x004FDAA0 [callgraph3]
    void SetActiveListeners(unsigned int);  // 0x004FDAC0
    SeAudio_Wwise_ParamControl_InstanceNode();  // 0x004FDAE0
    // GetSE_RTTI() const;  // 0x004FDBF0
    // GetManager() const;  // 0x004FDC00
    // GetManagerListVisible();  // 0x004FDC20
    // GetMetaFileSerialise() const;  // 0x004FDC30
    // SetMetaFileSerialise(unsigned int);  // 0x004FDC40
    void CleanUp();  // 0x004FDC50 [scored]
    int OnScheduledForDeletion();  // 0x004FDD10 [file-fp]
    void OnUpdate();  // 0x004FDD80
    void OnUpdateWorldTransform();  // 0x004FDEE0
    int OnReset();  // 0x004FDF10 [file-fp]
    int OnPostLoadResolve();  // 0x004FDF40
    Wwise_ControlEvent * GetEvent(int);  // 0x004FDFF0 [callgraph2]
    int PlayEvent(int, unsigned int);  // 0x004FE040
    int IsPlaying(int);  // 0x004FE0C0
    int FadeEvent(int, int);  // 0x004FE100 [scored]
    ~SeAudio_Wwise_ParamControl_InstanceNode();  // 0x004FE370 [file-fp]
    int OnCreate();  // 0x004FE400 [file-fp]
    void OnMessage(SeMessageBase*);  // 0x004FE470

    unsigned int m_gameObject; // +0x160
    int m_registered; // +0x164
    unsigned int * m_pPlayingIDs; // +0x168
    unsigned int m_numPlayingIDs; // +0x16C
    unsigned int m_unknown170; // +0x170
    unsigned int m_unknown174; // +0x174
    unsigned int m_unknown178; // +0x178
    unsigned int m_unknown17C; // +0x17C
    SeWeakPtr<SlAudio_WwiseCallBackObject > m_pCallBack; // +0x180
    SeWeakPtr<SeAudio_Wwise_Environment_Object > m_pEnvironment; // +0x188
    int m_data; // +0x190
    unsigned int m_unknown194; // +0x194
    unsigned int m_unknown198; // +0x198
    unsigned int m_controllerMask; // +0x19C
};
