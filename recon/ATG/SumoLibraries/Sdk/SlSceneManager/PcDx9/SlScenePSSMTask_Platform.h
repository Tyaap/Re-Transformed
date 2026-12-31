#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;
class SlScenePSSMTask;
class SlTexture;

class SlScenePSSMTask_Platform
{
public:
	void Init(SlRenderContext& context, unsigned int size, unsigned int splits);  // 0x0064E8F0
	void PrepareRender(SlRenderContext&, unsigned int);  // 0x0064EC50

	SlScenePSSMTask* m_pTask; // +0x0
	SlResPtr<SlTexture> m_depthTarget; // +0x4
	SlResPtr<SlTexture> m_colourTarget; // +0x8
};
