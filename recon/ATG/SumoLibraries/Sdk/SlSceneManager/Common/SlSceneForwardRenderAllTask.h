#pragma once
#include "SlModelWorkInstance.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlRenderContext;
class SlSceneManager;
struct SlModelWorkInstance;

class SlSceneForwardRenderAllTask : public SlSceneTask
{
public:
	int Id() const;  // 0x00637B00
	void SetTargets(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00637B80
	void Init(SlRenderContext&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x00637C70
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	SlSceneForwardRenderAllTask();  // 0x00637A80
	int Is(unsigned int);  // 0x00637B30
	void Process(SlRenderContext&, SlSceneManager*);  // 0x00637DB0

	SlModelWorkInstance m_instances[512]; // +0x110
	unsigned int m_lightMask; // +0x22110
};
