// The class is in SlSceneThreading.h. Its constructor, destructor and Init/Shutdown/StartFrame are
// empty on PC.
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneTask.h"
#include "SlSceneThreading.h"

// a task's sorted renderables drawn by its ThreadProcess (none without a task)
void SlSceneThreading::ProcessTask(SlRenderContext& context, SlSceneTask* task, SlSceneSortList* list, unsigned int minimumSize)
{
	if (task != 0)
	{
		task->ThreadProcess(context, list, minimumSize);
	}
}

SlSceneThreading::SlSceneThreading()
{
}

SlSceneThreading::~SlSceneThreading()
{
}

void SlSceneThreading::Init(SlRenderContext&)
{
}

void SlSceneThreading::Shutdown(SlRenderContext&)
{
}

void SlSceneThreading::StartFrame(SlRenderContext&)
{
}
