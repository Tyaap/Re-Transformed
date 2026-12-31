#pragma once
// WaterSceneTask::GuardSceneObject, the entity the water scene task adds
// to the scene manager. It only takes part in the water pass: gathering sorts two entries in around the water draw, and
// processing them flushes the water commands queued by WaterSceneTask::Process. Guessed: the member names.
#include "WaterSceneTaskHD.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneRtti.h"

class SlRenderContext;
class SlSceneSortList;

class WaterSceneTask::GuardSceneObject : public SlSceneEntity
{
public:
	GuardSceneObject();  // 0x00461390
	// the class id (made on first use)
	static int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const; // 0x00460000
	virtual int Is(unsigned int id); // 0x00460030
	virtual void Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int flags); // 0x004614F0
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list); // 0x00461410

	WaterSceneTask* m_pTask; // +0xD0 the task drawing water (0: none this frame)
	unsigned int m_frameGathered; // +0xD4
	unsigned int m_frameFlushed; // +0xD8 pass 0 processed
	unsigned int m_frameFinished; // +0xDC later pass processed
};

// a node of the lists of water entities (next, entity; new nodes at the head)
struct SceneEntityListNode
{
	SceneEntityListNode* m_pNext;
	SlSceneEntity* m_pEntity;
};
