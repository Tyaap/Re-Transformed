#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationState.h"

class AnimationStateSelector : public ::AnimationState
{
public:
    // values of m_selectMode (third constructor argument): how OnEnter picks the stream (Guessed: the names)
    enum SelectMode
    {
        kSelectMode_Random = 0,             // GetRandomStreamIndex()
        kSelectMode_SelectAnimToPlay = 1,   // GetStreamIndex(SelectAnimToPlay())
        kSelectMode_Probability = 2         // GetProbabilityStreamIndex()
    };

    virtual void Reset() override; // 0x0089DED0
    virtual int OnEnter() override; // 0x0089DF80
    virtual void OnExit() override; // 0x0089E050
    virtual bool UpdateAnimWeights(float) override; // 0x0089E0A0
    virtual bool SelectNewAnimByPriority() override; // 0x0089DEF0
    virtual int SelectAnimToPlay(); // 0x0045FC10
    virtual int GetStreamIndex(int); // 0x0089DF40
    virtual unsigned int GetRandomStreamIndex(); // 0x0089E100
    virtual int GetProbabilityStreamIndex(); // 0x0089E160

    AnimationStateSelector(GenHashTable_AnimationHashes, char*, int);  // 0x0089DE70 [vtable-ref]
    void SetAnimTable(GenHashTable_AnimationHashes*, int);  // 0x0089DEB0 [callgraph3]

    int m_selectMode; // +0x54
    int m_lastRandomIndex; // +0x58
    int m_currentStream; // +0x5C
    float m_variantProbability; // +0x60
    int m_animTableCount; // +0x64
    GenHashTable_AnimationHashes * m_pAnimTable; // +0x68
};

class AnimationStateFidget : public ::AnimationStateSelector
{
public:
    virtual unsigned int GetRandomStreamIndex() override; // 0x0089E250

    AnimationStateFidget(GenHashTable_AnimationHashes, char*);
};
