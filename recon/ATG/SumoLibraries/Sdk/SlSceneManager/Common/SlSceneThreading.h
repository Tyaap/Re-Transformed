#pragma once
// The scene manager's threading hooks (the original's SlSceneThreading.cpp). The one instance is a function-local
// static of the inline GetInstance; it has no data. On PC the constructor and the frame/init/shutdown hooks are empty;
// ProcessTask runs a task's ThreadProcess on the calling thread.

class SlRenderContext;
class SlSceneTask;
class SlSceneSortList;

class SlSceneThreading
{
public:
	SlSceneThreading();  // 0x004014E0
	~SlSceneThreading();  // 0x0075B850

	static SlSceneThreading& GetInstance()
	{
		static SlSceneThreading s_SceneThreading;
		return s_SceneThreading;
	}

	void Init(SlRenderContext& context);  // 0x0068CB30
	void Shutdown(SlRenderContext& context);  // 0x0068CB30
	void StartFrame(SlRenderContext& context);  // 0x0068CB30
	void ProcessTask(SlRenderContext& context, SlSceneTask* task, SlSceneSortList* list, unsigned int minimumSize);  // 0x0064DBC0
};
