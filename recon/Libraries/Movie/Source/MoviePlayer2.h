#pragma once
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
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
    static void Initialise(SlRenderContext&, void*);  // 0x004DC850
    static void Shutdown(SlRenderContext&, void*);  // 0x004DCEA0
    static void PlayMovie(SlRenderContext&, void*);  // 0x004DD1A0
    static void StopMovie(SlRenderContext&, void*);  // 0x004DD240
    static void Update(SlRenderContext&, void*);  // 0x004DD260
    static unsigned char IsMovieStopped();  // 0x00722CA0
    static unsigned char IsMovieRunning();  // 0x00722CB0
    static bool PlayMovie(const char*, bool);  // 0x00722CC0 [callgraph2]
    static void StopMovie();  // 0x00722D50
    static void Shutdown();  // 0x00722D70
    static bool Initialise(bool);  // 0x00722DA0 [callgraph2]
    // AddSceneTask(SlRenderContext&, SlSceneRef<SlScenePostTask> const&) static;  // 0x00722E40
    // RemoveSceneTask(SlRenderContext&, SlSceneRef<SlScenePostTask> const&) static;  // 0x00723180
    static void CheckResize(SlRenderContext&, void*);  // 0x00723300
    static void Update();  // 0x00723550
};

extern bool g_MoviePlayer2_RenderReady;                                 // 0x00BD6B7A (MoviePlayer2.cpp)
