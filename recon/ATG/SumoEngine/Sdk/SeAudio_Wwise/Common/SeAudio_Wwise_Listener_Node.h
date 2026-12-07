#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_Listener_DefinitionNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EAF358
    void OnUpdate();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 19)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6510
    SeAudio_Wwise_Listener_DefinitionNode();  // 0x004FBD00
    // GetSE_RTTI() const;  // 0x004FBD50
    // GetManager() const;  // 0x004FBD60
    // GetManagerListVisible();  // 0x004FBD80
    // GetMetaFileSerialise() const;  // 0x004FBD90
    // SetMetaFileSerialise(unsigned int);  // 0x004FBDA0
    SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int);  // 0x004FC350
};

#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SpeakerVolumes.h"

class SeInstanceCameraNode;
class SeManagerBase;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_Listener_InstanceNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA4858
    int OnReset();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 20)
    int OnPostLoadResolve();  // 0x0065AC90 folded into SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile on PC (vtable slot 38)
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6520
    SeAudio_Wwise_Listener_InstanceNode();  // 0x004FBAB0
    void SetAttachedNode(SeWindowNode*);  // 0x004FBB20
    void SetListenerIndex(unsigned int);  // 0x004FBB30
    SlSimdMath::SlVector4 * GetPosition();  // 0x004FBB50
    unsigned int GetListenerIndex() const;  // 0x004FBB60
    void SetSpatialized(int);  // 0x004FBB70
    void SetSpeakerVolumes(const SpeakerVolumes&);  // 0x004FBBA0
    void SetAudioEnabled(int);  // 0x004FBC00
    void SetMotionEnabled(int);  // 0x004FBC40
    // GetSE_RTTI() const;  // 0x004FBC80
    // GetManager() const;  // 0x004FBC90
    // GetManagerListVisible();  // 0x004FBCB0
    // GetMetaFileSerialise() const;  // 0x004FBCC0
    // SetMetaFileSerialise(unsigned int);  // 0x004FBCD0
    SeInstanceCameraNode * GetAttachedCamera() const;  // 0x004FBCE0
    int OnCreate();  // 0x004FBDB0
    void OnRender();  // 0x004FBE50

    SeWindowNode * m_pAttached; // +0x160
    unsigned int m_listenerIndex; // +0x164
    int m_spatialized; // +0x168
    SpeakerVolumes m_speakerVolumes; // +0x16C
    int m_audioEnabled; // +0x18C
    int m_motionEnabled; // +0x190
};
