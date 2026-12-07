#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;
class SlScenePSSMTask;
class SlTexture;

class SlScenePSSMTask_Platform
{
public:
    // ~SlScenePSSMTask_Platform();  // 0x006432B0
    void Init(SlRenderContext&, unsigned int, unsigned int);  // 0x0064E8F0
    void PrepareRender(SlRenderContext&, unsigned int);  // 0x0064EC50

    SlScenePSSMTask * m_pTask; // +0x0
    SlResPtr<SlTexture> m_depthTarget; // +0x4
    SlResPtr<SlTexture> m_colourTarget; // +0x8
};
