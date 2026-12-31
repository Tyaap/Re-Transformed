#pragma once
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;

class SlSceneForwardRenderTask : public SlSceneTask
{
public:
	int Id() const;  // 0x006372F0
	void InitForDeferredShading(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth);  // 0x00637960
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth);  // 0x0064D560 folded into SlSceneUnlitModelsTask::SetTargets on PC
	void ReleaseRenderTargetsForResize();  // 0x0064D490 folded into SlSceneUnlitModelsTask::ReleaseRenderTargetsForResize on PC
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	SlSceneForwardRenderTask();  // 0x00637250
	int Is(unsigned int id);  // 0x00637320
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x00637370

	char m_unknown108[0xC];
	unsigned int m_lightMask; // +0x114
	char m_unknown118[0x40];
	SlResPtr<SlTexture> m_sampler6Texture; // +0x158
};
