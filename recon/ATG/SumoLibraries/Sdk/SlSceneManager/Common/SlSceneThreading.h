#pragma once
// Hand-written: the scene manager's threading hooks (the original's SlSceneThreading.cpp). The one instance
// is a function-local static of the inline GetInstance; it has
// no data. On PC the constructor and the frame/init/shutdown hooks are empty; ProcessTask runs a task's ThreadProcess on the calling thread.
// Known: the class, method names and signatures (the original's symbols), the call sites
// (SlSceneManager::Process/InitRenderThread/ShutdownRenderThread, SlSceneGBufferTask::Process).
// Not verified against the running game.

class SlRenderContext;
class SlSceneTask;
class SlSceneSortList;

class SlSceneThreading
{
public:
	SlSceneThreading();                     // 0x004014E0 (folded trivial body; called by GetInstance)
	~SlSceneThreading();                    // 0x0075B850 (folded empty body; the static's at-exit 0x009B7500)

	static SlSceneThreading& GetInstance()
	{
		static SlSceneThreading s_SceneThreading;
		return s_SceneThreading;
	}

	void Init(SlRenderContext& context);          // 0x0068CB30 (folded empty body; called by SlSceneManager::InitRenderThread)
	void Shutdown(SlRenderContext& context);      // 0x0068CB30 (folded empty body; called by SlSceneManager::ShutdownRenderThread)
	void StartFrame(SlRenderContext& context);    // 0x0068CB30 (folded empty body; called by SlSceneManager::Process)
	void ProcessTask(SlRenderContext& context, SlSceneTask* task, SlSceneSortList* list, unsigned int minimumSize);   // 0x0064DBC0
};
