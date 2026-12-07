#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class sWaterProps
{
public:
    SePtr<SeInstanceTransformNode > m_pNode; // +0x0
    float m_angle; // +0x8
    float m_speed; // +0xC
};
