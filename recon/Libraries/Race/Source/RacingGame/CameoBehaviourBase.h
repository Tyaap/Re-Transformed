#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColourf.h"
#include "CameoBehaviourTypes.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/StateBase.h"
#include "Libraries/Race/Source/MessageReceiver.h"
#include "SeCore/Common/SeCallback.h"

class CameoFidgetRecord;
class CameoObjectInstanceNode;
class Message;
class Racer;
class SeGraphNode;
class SeInstanceAnimationStreamNode;
class SeInstanceEntityNode;
class SeInstanceNode;
class SeInstanceTransformNode;
class TriggerPhantomInstanceNode;

// base MessageReceiver at +0x10
class CameoBehaviourBase : public StateBase, public MessageReceiver
{
public:
    virtual ~CameoBehaviourBase(); // 0x0087D930
    virtual void OnEnter() override; // 0x0087DBD0
    virtual void OnExit() override; // 0x0087C310
    virtual void Reset() {} // 0x0075B850
    virtual void UpdateVisibility(SeInstanceEntityNode*, SlColourf<0, 1, 2, 3>&) {} // 0x0079C370

    void BuildTimeLines();
    virtual void OnMsg(Message *message) override;

    int IsRacerWithinActivateRadius(unsigned int);  // 0x0087C020 [fp-callers]
    int IsRacerWithinDeActivateRadius(unsigned int);  // 0x0087C120 [file-fp]
    void UpdateClosestRacers();  // 0x0087C220
    SeInstanceAnimationStreamNode* PlayAnimation(SeInstanceAnimationStreamNode*, unsigned int, float);  // 0x0087C350
    SeInstanceAnimationStreamNode* PlayAnimation(unsigned int, unsigned int, float);  // 0x0087C380
    void UpdateVisibility(float);  // 0x0087C3B0 [fp-callees]
    SeInstanceNode * PlayTimeLine(unsigned int, unsigned int, float);  // 0x0087C480
    void TurnToClosestRacer();  // 0x0087C5F0
    CameoBehaviourBase();  // 0x0087CE50
    // ~CameoBehaviourBase();  // 0x0087D050
    // BuildTimeLines();  // 0x0087D970

    SePtr<CameoObjectInstanceNode > m_object; // +0x24
    SePtr<SeInstanceAnimationStreamNode > m_animation; // +0x2C
    Se_TPointerArray<SeGraphNode > m_triggers; // +0x34
    Se_TPointerArray<TriggerPhantomInstanceNode > m_phantoms; // +0x4C
    Se_TPointerArray<TriggerPhantomInstanceNode > m_activateVolumes; // +0x64
    Se_TPointerArray<TriggerPhantomInstanceNode > m_deactivateVolumes; // +0x7C
    Se_TPointerArray<SeGraphNode > m_particleSystems; // +0x94
    Se_TPointerArray<SeGraphNode > m_waveGens; // +0xAC
    Se_TPointerArray<SeGraphNode > m_animators; // +0xC4
    Se_TPointerArray<SeGraphNode > m_timeLineNodes; // +0xDC
    Se_TPointerArray<SeGraphNode > m_locators; // +0xF4
    Se_TPointerArray<SeGraphNode > m_animatorLocators; // +0x10C
    std::vector<CameoTimeLine> m_timeLines; // +0x124
    const CameoFidgetRecord * m_pCurrent; // +0x134
    SlSimdMath::SlMatrix4 m_initialLocal; // +0x140
    SlSimdMath::SlMatrix4 m_initialWorld; // +0x180
    SePtr<SeInstanceTransformNode > m_positionNode; // +0x1C0
    Racer * m_pClosestRacer; // +0x1C8
    Racer * m_pNextClosestRacer; // +0x1CC
    float m_yaw; // +0x1D0
    SlCollisionRay m_ray; // +0x1E0
};
