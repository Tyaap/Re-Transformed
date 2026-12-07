#pragma once
#include "SeCore/Common/SePtr.h"

class RacerAnimParams;
class SeInstanceAnimatorNode;
class SeInstanceTransformNode;

class AnimationProcNode
{
public:
    // the axis it spins about, the racer parameter that drives it (Wii U eAxis / eInput; guessed: the values' names)
    enum eAxis
    {
        kAxis_X = 0,
        kAxis_Y = 1,
        kAxis_Z = 2
    };
    enum eInput
    {
        kInput_Throttle = 0,
        kInput_Speed = 1
    };

    void Update();  // 0x008A2F60
    AnimationProcNode();  // 0x008A3530
    ~AnimationProcNode();  // 0x008A35B0
    void Init(SePtr<SeInstanceTransformNode >, SePtr<SeInstanceAnimatorNode >, const char*, AnimationProcNode::eAxis, AnimationProcNode::eInput, void*);  // 0x008A3640

    SePtr<SeInstanceAnimatorNode> m_pAnimator; // +0x0
    SePtr<SeInstanceTransformNode> m_pTransform; // +0x8
    RacerAnimParams * m_pData; // +0x10
    int m_boneIndex; // +0x14
    int m_axis; // +0x18
    int m_input; // +0x1C
    float m_phase; // +0x20
    float m_spinSpeed; // +0x24
    float m_targetSpeed; // +0x28
};
