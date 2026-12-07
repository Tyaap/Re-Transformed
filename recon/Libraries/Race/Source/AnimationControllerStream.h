#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"

class AnimationControllerStreamInfo;

class AnimationControllerStream
{
public:
    int IsPlaying() const { const SeInstanceAnimationStreamNode *const node = m_pStreamNode.Get(); if (node != 0) { return node->m_playing != 0; } return 0; }
    int HasLoopedEnd() const;
    // IsPlaying() const;  // 0x007B0640
    void SetAnimWeight(float);  // 0x007D2740 [callgraph3]
    void SetAnimLooped(unsigned int);  // 0x007D2790
    void SetAnimSpeed(float);  // 0x007D27B0
    float GetAnimWeight() const;  // 0x007D27C0
    void Trigger(float, bool);  // 0x007D27D0 [callgraph3]
    void StopTrigger();  // 0x007D2830 [callgraph3]
    void Stop();  // 0x007D2850 [callgraph3]
    void Reset();  // 0x007D2860
    void Create(const SePtr<SeInstanceAnimationStreamNode >&, const AnimationControllerStreamInfo&);  // 0x007D28B0
    float GetAnimFraction() const;  // 0x007D2930
    AnimationControllerStream();  // 0x007D2940
    ~AnimationControllerStream();  // 0x007D2960
    // HasLoopedEnd() const;  // 0x0089E3C0

    SePtr<SeInstanceAnimationStreamNode > m_pStreamNode; // +0x0
    unsigned int m_nameHash; // +0x8
    const char * m_animName; // +0xC
    unsigned int m_priority; // +0x10
    int m_looping; // +0x14
    float m_queueTime; // +0x18
    float m_time; // +0x1C
    float m_unknown20; // +0x20
    unsigned int m_unknown24; // +0x24
    unsigned int m_unknown28; // +0x28
};
