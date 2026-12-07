#pragma once
#include "Animator.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SeInstanceTransformNode;
class SeNodeBase;

class HeadTrackingProcNode
{
public:
    ~HeadTrackingProcNode();  // inlined into ~DriverModelInfo
    void Init(SePtr<SeInstanceTransformNode >, SePtr<SeInstanceAnimatorNode >, const char *);  // inlined into Driver::InitHeadTracking
    void SetTarget(SlSimdMath::SlVector4&);  // 0x0046A6D0
    void SetActive(bool);  // 0x007611F0 [callgraph2]
    void SetHasTarget();  // 0x00761200
    bool IsTargetInView(const SlSimdMath::SlVector4&);  // 0x00761210
    unsigned char IsCapable();  // 0x00761880
    HeadTrackingProcNode();  // 0x007621B0 [file-fp]

    SePtr<SeInstanceAnimatorNode > m_animatorNode; // +0x0
    int m_boneIndex; // +0x8
    SlSimdMath::SlVector4 m_target; // +0x10
    unsigned int m_hasTarget; // +0x20
    float m_unknown24; // +0x24
    float m_unknown28; // +0x28
    float m_pitchLimit; // +0x2C
    float m_unknown30; // +0x30
    float m_yawLimit; // +0x34
    unsigned int m_unknown38; // +0x38
    unsigned int m_unknown3C; // +0x3C
    float m_unknown40; // +0x40
    float m_unknown44; // +0x44
    char m_unknown48[0x38];
    SlSimdMath::SlVector4 m_headPosition; // +0x80
    char m_unknown90[0x40];
    SlSimdMath::SlMatrix4 m_localSpace; // +0xD0
    bool m_active; // +0x110
};

class DriverModelInfo
{
public:
    ~DriverModelInfo();
    DriverModelInfo();  // 0x00762290 [callers2]
    void DestructorBody();  // 0x00762320

    SlStringT<char> m_modelName; // +0x0
    SlStringT<char> m_entityName; // +0x20
    SePtr<SeInstanceTransformNode > m_model; // +0x40
    Animator m_animator; // +0x48
    HeadTrackingProcNode m_headTracking; // +0x650
    SeNodeBase * m_pEntity; // +0x770
    const char * m_locatorName; // +0x774
};

class SeInstanceAnimatorNode;
namespace SlSimdMath { class SlVector4; }

#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "GenHashTableAnimationHashes.h"

class DriverCreation;
class Racer;
class RacerInfo;
class SeFile;
class SeGraphNode;
class SeInstanceNode;

class Driver
{
public:
    virtual ~Driver(); // 0x007626D0

    void Update(float);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by DriverManager)
    void SynchronisedUpdate();  // 0x0075B850 (folded empty body; called by DriverManager)
    void OnUpdateNodeTransform();  // 0x0075B850 (folded empty body; called by DriverManager)
    void OnPreIntegrate(float);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by DriverManager)
    HeadTrackingProcNode * GetHeadTrackingProcNode();  // 0x00761140
    DriverModelInfo* GetDriverModelInfo();  // in line at every PC site

    // GetHeadTrackingProcNode();  // 0x00761140
    void SetAnimParams(void*);  // 0x00761160
    void UpdateAnimations();  // 0x007611A0
    Animator * GetMyAnimator();  // 0x00761640
    SeInstanceNode * GetDriverModel();  // 0x00761670
    SeInstanceNode * GetAltDriverModel();  // 0x00761690
    void SetDefaultAnimation();  // 0x007616A0
    void RemoveFromWorld();  // 0x00761760 [log-string]
    void RequestAnimation(GenHashTable_AnimationHashes);  // 0x00761810
    void Destroy();  // 0x007618A0
    void Enable(unsigned int, unsigned int);  // 0x00761AA0
    void Disable(unsigned int, unsigned int);  // 0x00761B60
    void AddToWorld(::eVehicleTypes, SeInstanceNode*, SeInstanceNode*);  // 0x00761C20
    void SwitchVehicle(::eVehicleTypes);  // 0x00762010 [scored]
    void DestructorBody();  // 0x007623E0
    void InitHeadTracking(const char*);  // 0x007624B0
    void CreateDriverModel(::eVehicleTypes, SlStringT<char>&, const char*, const char*, const char*, RacerAnimParams*);  // 0x00762710
    void Create(RacerAnimParams*, SePtr<SeFile >);  // 0x00762D30
    void LinkDriverAnimatorToVehicleAnimator(Animator*);  // 0x00762FE0
    Driver(DriverCreation&, RacerInfo*);  // 0x00763050

    Racer * m_pRacer; // +0x10
    RacerInfo * m_pInfo; // +0x14
    unsigned int m_unknown18; // +0x18
    unsigned int m_unknown1C; // +0x1C
    SePtr<SeFile > m_pFile; // +0x20
    DriverModelInfo m_models[4]; // +0x30
    DriverModelInfo m_altModel; // +0x1E30
    SePtr<SeGraphNode > m_pExtraNode; // +0x25B0
    SlStringT<char> m_modelPath; // +0x25B8
    SlStringT<char> m_name; // +0x25D8
};

void SlMatrix4_PreRotateX(SlSimdMath::SlMatrix4* matrix, float angle);  // 0x00761310
void SlMatrix4_PreRotateY(SlSimdMath::SlMatrix4* matrix, float angle);  // 0x007614A0
