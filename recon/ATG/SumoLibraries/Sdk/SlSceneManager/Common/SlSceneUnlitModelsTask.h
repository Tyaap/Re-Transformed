#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;

class SlSceneUnlitModelsTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth);  // 0x0064D560
	void InitForDeferredShading(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth);  // 0x0064D630
	int Id() const;  // 0x0064D240
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	SlSceneUnlitModelsTask();  // 0x0064D1B0
	int Is(unsigned int id);  // 0x0064D270
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x0064D300
	void ReleaseRenderTargetsForResize();  // 0x0064D490
};
