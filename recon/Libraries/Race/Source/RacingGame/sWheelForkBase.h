#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeSceneGraph/Common/SeTransform.h"

namespace SlSimdMath { class SlVector4; }

class sWheelForkBase
{
public:
    SePtr<SeInstanceTransformNode > m_pNode; // +0x0
    SlSimdMath::SlVector4 m_axis; // +0x10
    SlSimdMath::SlVector4 m_rest; // +0x20
    SlSimdMath::SlVector4 m_pivot; // +0x30
};
