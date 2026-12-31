#pragma once
#include "SlSceneRef.h"
#include "SlResPtr.h"
#include "SlSceneSSAOTask.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;

class SlSceneSSAOFogTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth);  // 0x0064D0D0
	int Id() const;  // 0x0064C9D0
	void Init(SlRenderContext&, SlSceneRef<SlSceneSSAOTask> ssao, SlSceneRef<SlSceneTask> withFog, SlSceneRef<SlSceneTask> noFog,
		const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth);  // 0x0064CBD0
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x0064C860
	SlSceneSSAOFogTask();  // 0x0064C920
	int Is(unsigned int id);  // 0x0064CA00
	void OnDelete();  // 0x0064CE40
	void ReleaseRenderTargetsForResize();  // 0x0064CFF0

	SlSceneRef<SlSceneTask> m_withFogTask; // +0x108
	SlSceneRef<SlSceneSSAOTask> m_ssaoTask; // +0x10C
	SlSceneRef<SlSceneTask> m_noFogTask; // +0x110
	SlResPtr<SlTexture> m_colour; // +0x114
	SlResPtr<SlTexture> m_depth; // +0x118
};
