#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SePtr.h"

class SeInstanceEntityNode;
class SeWindowNode;
class SlRenderContext;

class ShieldRenderInfo
{
public:
    SlSimdMath::SlMatrix4A GetRenderMatrix(unsigned int);  // 0x007FB5D0
    void PreRenderCallback(SlRenderContext*, SeWindowNode*);  // 0x007FB7F0

    SePtr<SeInstanceEntityNode> m_entity; // +0x0
    SlSimdMath::SlMatrix4 m_savedMatrix; // +0x10
    SlSimdMath::SlMatrix4 m_windowMatrices[4]; // +0x50
    SeWindowNode * m_pWindows[4]; // +0x150
};
