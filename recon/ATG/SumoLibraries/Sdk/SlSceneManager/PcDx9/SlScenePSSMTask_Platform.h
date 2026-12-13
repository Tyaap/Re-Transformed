#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;
class SlScenePSSMTask;
class SlTexture;

class SlScenePSSMTask_Platform
{
public:
	// not the original's (size, splits) with the splits stacked: the textures for a grid of columns by rows of splits
	// size square, the size halved until the device's largest texture holds the grid and its memory the textures; the
	// size made
	unsigned int Init(SlRenderContext& context, unsigned int size, unsigned int columns, unsigned int rows);  // 0x0064E8F0
	void PrepareRender(SlRenderContext&, unsigned int);  // 0x0064EC50

	SlScenePSSMTask* m_pTask; // +0x0
	SlResPtr<SlTexture> m_depthTarget; // +0x4
	SlResPtr<SlTexture> m_colourTarget; // +0x8
};
