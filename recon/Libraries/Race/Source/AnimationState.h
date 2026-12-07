#pragma once
#include "AnimStateCallback.h"
#include "vector"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeNodeBase.h"
#include "GenHashTableAnimationHashes.h"

class AnimationControllerStream;
class AnimationControllerStreamInfo;
class Animator;
class RacerAnimParams;
class SeInstanceAnimatorNode;
class SeInstanceTransformNode;

class AnimationState
{
public:
    virtual ~AnimationState(); // 0x0089EDC0
    virtual void Reset(); // 0x0089CE90
    virtual int OnEnter(); // 0x0089CE20
    virtual void OnExit(); // 0x0075B850
    virtual void OnTriggerStream(int); // 0x0089CF00
    virtual void OnStopStream(int); // 0x0089CF40
    virtual void OnLosePriority(); // 0x0075B850
    virtual void OnRestorePriority(); // 0x0075B850
    virtual bool UpdateAnimWeights(float); // 0x0068D5E0
    virtual bool UpdateExitState(float); // 0x0068D5E0
    virtual float GetQueueTime(); // 0x0089CE30
    virtual bool SelectNewAnimByPriority(); // 0x005D77E0
    virtual bool HasStopped() const; // 0x005FE060
    virtual void SetAnimLogicParams(void*); // 0x0089F870

    void AddAnimStateCallback(void (*)(void *, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));
    void RemoveAnimStateCallback(void (*)(void *, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));

    AnimationControllerStream * GetMyStream(GenHashTable_AnimationHashes);  // 0x0089CEC0
    // RemoveAnimStateCallback(void (void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int)*);  // 0x0089CF80
    AnimationState(GenHashTable_AnimationHashes, char*);  // 0x0089CFD0 [callgraph3]
    void Create(Animator*, SeInstanceTransformNode*, AnimationControllerStreamInfo*, void*, int, const char*, const char*);  // 0x0089D080
    // AddAnimStateCallback(void (void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int)*);  // 0x0089DB60
    // ~AnimationState();  // 0x0089DB70

    char * m_pName; // +0x4
    unsigned int m_hash; // +0x8
    int m_priority; // +0xC
    int m_10; // +0x10
    ::std::vector<AnimationControllerStream * > m_streamList; // +0x14
    int m_numStreams; // +0x24
    SePtr<SeInstanceTransformNode> m_pNode; // +0x28
    SePtr<SeInstanceAnimatorNode> m_pAnimatorNode; // +0x30
    RacerAnimParams * m_pParams; // +0x38
    Animator * m_pAnimator; // +0x3C
    bool m_exitRequested; // +0x40
    bool m_interrupted; // +0x41
    ::std::vector<AnimStateCallback > m_callbacks; // +0x44
};
