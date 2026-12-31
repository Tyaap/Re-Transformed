#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;

class SlSceneCopyRenderTargetTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064B490
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0064B210
	int Id() const;  // 0x0064AC60
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	SlSceneCopyRenderTargetTask();  // 0x0064ABD0
	int Is(unsigned int id);  // 0x0064AC90
	void OnRefCount0();  // 0x0064ACE0
	void ReleaseRenderTargetsForResize();  // 0x0064AE20
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x0064AEF0

	SlResPtr<SlMaterial2> m_material; // +0x108
};
