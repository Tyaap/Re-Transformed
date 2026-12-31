#pragma once
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SePtr.h"

class SeWindowNode;
class SlRenderContext;
class SlScenePostTask;

class MoviePlayer2
{
public:
	static bool ms_bRunning;  // 0x00BD6B79
	static bool ms_bStopped;  // 0x00BD6B78
	static SlSceneRef<SlScenePostTask> ms_pRenderTask;  // 0x00BD6BC8
	static int ms_iPeakMemoryUsgage;  // 0x00BD6B7C
	static SePtr<SeWindowNode> m_pWindow;  // 0x00BD6BC0
	static void AddSceneTask(SlRenderContext& context, const SlSceneRef<SlScenePostTask>& task);  // 0x00722E40
	static void RemoveSceneTask(SlRenderContext& context, const SlSceneRef<SlScenePostTask>& task);  // 0x00723180
	static void Initialise(SlRenderContext& context, void* data);  // 0x004DC850
	static void Shutdown(SlRenderContext& context, void*);  // 0x004DCEA0
	static void PlayMovie(SlRenderContext& context, void* data);  // 0x004DD1A0
	static void StopMovie(SlRenderContext&, void*);  // 0x004DD240
	static void Update(SlRenderContext& context, void*);  // 0x004DD260
	static unsigned char IsMovieStopped();  // 0x00722CA0
	static unsigned char IsMovieRunning();  // 0x00722CB0
	static bool PlayMovie(const char* name, bool loop);  // 0x00722CC0
	static void StopMovie();  // 0x00722D50
	static void Shutdown();  // 0x00722D70
	static bool Initialise(bool flag);  // 0x00722DA0
	static void CheckResize(SlRenderContext& context, void*);  // 0x00723300
	static void Update();  // 0x00723550
};

class SlViewport;
void MoviePlayer2_FitBand(SlViewport& viewport, unsigned int width, unsigned int height);  // not in the original
extern bool g_MoviePlayer2_RenderReady;  // 0x00BD6B7A (MoviePlayer2.cpp)
