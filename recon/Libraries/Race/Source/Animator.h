#pragma once
#include "vector"
#include "SeCore/Common/SePtr.h"
#include "AnimStateQueueItem.h"
#include "RacerAnimParams.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/eAnimatorPriorityLevel.h"

class AnimationControllerStream;
class SeInstanceAnimatorNode;
class SeInstanceTransformNode;
class sAnimStateInfo;

class Animator
{
public:
    virtual ~Animator(); // 0x007B1CD0

    void AddAnimationCallback(void (*)(void *, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));
    void RemoveAnimationCallback(void (*)(void *, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));
    void TriggerAnimation(AnimationControllerStream *, float, bool);  // no PC copy (in line in PlayAnimation)

    unsigned int GetTopQueuedStateHash();  // 0x006B1E10
    void ReSortAnimQueue();  // 0x007B0420
    void AddToStateQueue(::AnimationState*, float);  // 0x007B04A0 [callgraph2]
    void StackTopExitState();  // 0x007B0590 [callgraph2]
    void StopAnimation(AnimationControllerStream*);  // 0x007B0600 [callgraph3]
    // AddAnimationCallback(void (void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int)*);  // 0x007B06F0
    // RemoveAnimationCallback(void (void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int)*);  // 0x007B0740
    void Reset();  // 0x007B0790
    void SetAnimParams(void*);  // 0x007B07F0
    void SetEnabled(unsigned int);  // 0x007B0840 [callgraph2]
    void EnterState(::AnimationState*, void*);  // 0x007B08D0
    ::AnimationState * GetAnimationState(GenHashTable_AnimationHashes);  // 0x007B0970
    AnimationControllerStream * FindAnimation(const char*);  // 0x007B09C0
    AnimationControllerStream * PlayAnimation(unsigned int, float, bool);  // 0x007B0A80
    void UpdateAnimQueue(float);  // 0x007B0B70
    void RequestAnimState(GenHashTable_AnimationHashes, bool, bool);  // 0x007B0CA0
    void Update(float);  // 0x007B0DE0 [callgraph2]
    Animator();  // 0x007B0F90 [file-fp]
    void Create(SeInstanceTransformNode*, ::sAnimStateInfo*, void*, ::eAnimatorPriorityLevel, unsigned int);  // 0x007B1130
    void Destroy();  // 0x007B1A60
    // ~Animator();  // 0x007B1BE0

    char m_unknown4[0x4];
    int m_requestPending; // +0x8
    char m_unknownC[0x4];
    ::AnimationState * m_pPendingState; // +0x10
    float m_pendingArg; // +0x14
    RacerAnimParams m_pendingParams; // +0x18
    Animator * m_pVehicleAnimator; // +0xB0
    SePtr<SeInstanceAnimatorNode > m_animatorNode; // +0xB4
    ::std::vector< ::AnimationState * > m_states; // +0xBC
    RacerAnimParams * m_pParams; // +0xCC
    AnimationControllerStream * m_pStream; // +0xD0
    int m_entering; // +0xD4
    int m_enabled; // +0xD8
    int m_allowEmptyStack; // +0xDC
    int m_stateIndex; // +0xE0
    ::AnimationState * m_stack[3]; // +0xE4
    int m_queueCount; // +0xF0
    char m_unknownF4[0x4];
    AnimStateQueueItem m_queue[8]; // +0xF8
    float m_unknown5F8; // +0x5F8
    float m_unknown5FC; // +0x5FC
};
