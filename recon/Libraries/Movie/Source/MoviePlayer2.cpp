#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/crimveasy_player.h"
#include "ExternalLibraries/cri/samples/crimovie/simple_playback/CriSmpMvFileReaderWin32fsLoc.h"
#include "ExternalLibraries/cri/samples/crimovie/simple_playback/CriSmpMvSoundPc.h"
#include "ExternalLibraries/cri/samples/crimovie/simple_playback/CriSmpMvSystemTimerLoc.h"
#include "MoviePlayer2.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlSampler.h"
#include "SlSceneManager/Common/SlScenePostObject.h"
#include "SlSceneManager/Common/SlScenePostTask.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlRender/Common/SlTexture.h"

#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include "MoviePlayer2Request.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The movie player runs on the render thread: the game thread only queues render tasks (the
// render-side bodies initialise, stop and shut down) and keeps a
// reference to the main render node while it is set up. Stopping a movie turns the front end's 3D
// back on.

SePtr<SeWindowNode> MoviePlayer2::m_pWindow;    // 0x00BD6BC0
SlSceneRef<SlScenePostTask> MoviePlayer2::ms_pRenderTask;              // 0x00BD6BC8 the task in the render node
bool MoviePlayer2::ms_bStopped;                                             // 0x00BD6B78
bool MoviePlayer2::ms_bRunning;                                             // 0x00BD6B79  MoviePlayer2::ms_bRunning
bool g_MoviePlayer2_RenderReady;                                        // 0x00BD6B7A
int MoviePlayer2::ms_iPeakMemoryUsgage;                                   // 0x00BD6B7C

struct _RTL_CRITICAL_SECTION;

namespace
{
	// a plain function render command ({no call, the function, the payload, the block size}) with
	// the request after it
	struct PlayMovieCommand
	{
		void* m_pCall;                                  // +0x00 (none)
		void (*m_pFunction)(SlRenderContext&, void*);   // +0x04
		PlayMovieRequest* m_pPayload;                   // +0x08
		unsigned int m_size;                            // +0x0C
		PlayMovieRequest m_payload;                     // +0x10
	};
}

// the game's frame time: the CRI sample timer's clock (CriSmpTimerLoc.cpp)
float CriSmpTimer_GetGameTime()
{
	return SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
}

unsigned char MoviePlayer2::IsMovieStopped()
{
	return ms_bStopped;
}

unsigned char MoviePlayer2::IsMovieRunning()
{
	return ms_bRunning;
}

// the play task gets the loop flag and a copy of the name (the block rounded up to 16 bytes); the
// front end's 3D goes off while the movie plays
bool MoviePlayer2::PlayMovie(const char* name, bool loop)
{
	const unsigned int length = static_cast<unsigned int>(strlen(name));
	SlRenderer::ms_tTaskMutex.Lock();
	const unsigned int size = ((length + 0x14) & ~0xFu) + 0x10;
	PlayMovieCommand* const command = static_cast<PlayMovieCommand*>(SlRenderer::TaskQueueAlloc(size));
	PlayMovieRequest* const request = &command->m_payload;
	command->m_pPayload = request;
	command->m_size = size;
	command->m_pCall = 0;
	command->m_pFunction = &MoviePlayer2::PlayMovie;
	request->m_loop = loop ? 1 : 0;
	strcpy(request->m_name, name);
	RenderCommand_Submit(request->m_name);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->TurnOff3D();
	return true;
}

void MoviePlayer2::StopMovie()
{
	SlRenderer::QueueFunctionTask(&MoviePlayer2::StopMovie, 0, 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->TurnOn3D();
}

// the shutdown task runs, the renderer finishes its tasks, and the render node reference goes
void MoviePlayer2::Shutdown()
{
	SlRenderer::QueueFunctionTask(&MoviePlayer2::Shutdown, 0, 0);
	SlRenderer::FlushQueue(1);
	MoviePlayer2::m_pWindow = static_cast<SeWindowNode*>(0);
}

// keeps the main render node and queues the render-side set up (the flag travels as the task's
// data word)
bool MoviePlayer2::Initialise(bool flag)
{
	MoviePlayer2::m_pWindow = SeWindowManager::GetDefaultWindow();
	SlRenderer::QueueFunctionTask(&MoviePlayer2::Initialise,
		reinterpret_cast<const void*>(static_cast<unsigned int>(flag)), 0);
	return true;
}

// the task goes after the tone mapping task, in the deferred list when the render node has one
void MoviePlayer2::AddSceneTask(SlRenderContext& context, const SlSceneRef<SlScenePostTask>& task)
{
	MoviePlayer2::ms_pRenderTask = task;
	if ((MoviePlayer2::m_pWindow.Get()->m_flags & 0x2000) != 0)
	{
		SeWindowManager::GetDefaultWindow().Get()->AddDeferredRenderTaskAfter(context, task,
			SeWindowManager::GetDefaultWindow().Get()->GetToneMappingTask());
	}
	else
	{
		SeWindowManager::GetDefaultWindow().Get()->AddBaseRenderTaskAfter(context, task,
			SeWindowManager::GetDefaultWindow().Get()->GetToneMappingTask());
	}
}

void MoviePlayer2::RemoveSceneTask(SlRenderContext& context, const SlSceneRef<SlScenePostTask>& task)
{
	if ((MoviePlayer2::m_pWindow.Get()->m_flags & 0x2000) != 0)
	{
		SeWindowManager::GetDefaultWindow().Get()->RemoveDeferredRenderTask(context, SlSceneRef<SlSceneTask>(task));
	}
	else
	{
		SeWindowManager::GetDefaultWindow().Get()->RemoveBaseRenderTask(context, SlSceneRef<SlSceneTask>(task));
	}
	MoviePlayer2::ms_pRenderTask = SlSceneRef<SlScenePostTask>();
}

// the task draws on the render node's current target, its picture in a 16:9 band
void MoviePlayer2::CheckResize(SlRenderContext& context, void*)
{
	if (MoviePlayer2::ms_pRenderTask.Get() == 0 || MoviePlayer2::m_pWindow.Get() == 0)
	{
		return;
	}
	const SlResPtr<SlTexture> target = MoviePlayer2::m_pWindow.Get()->GetTargetTexture(context);
	const SlResPtr<SlTexture> current = MoviePlayer2::ms_pRenderTask->m_renderTarget.m_colour[0].m_texture;
	if (target != current)
	{
		MoviePlayer2::ms_pRenderTask->SetColourTexture(0, target);
	}
	float height = static_cast<float>(target->m_height);
	float top = 0.0f;
	if (g_SlDisplay_isWidescreen != 1)
	{
		height = static_cast<float>(target->m_height) * (static_cast<float>(target->m_width) / static_cast<float>(target->m_height) / 1.7777778f);
		top = (static_cast<float>(target->m_height) - height) * 0.5f;
		if (top < 0.0f)
		{
			height = top + height;
			top = 0.0f;
		}
	}
	SlScenePostTask* const task = MoviePlayer2::ms_pRenderTask.Get();
	const int width = target->m_width;
	task->m_viewport.m_x = 0;
	const unsigned short y = static_cast<unsigned short>(top);
	task->m_viewport.m_y = y;
	task->m_viewport.m_width = static_cast<unsigned short>(width);
	const unsigned short h = static_cast<unsigned short>(height);
	task->m_viewport.m_height = h;
	task->m_viewport.m_scissorX = task->m_viewport.m_x;
	task->m_viewport.m_scissorY = y;
	task->m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	task->m_viewport.m_scissorHeight = h;
}

// the movie's resize and frame update queued as render tasks
void MoviePlayer2::Update()
{
	SlRenderer::QueueFunctionTask(&MoviePlayer2::CheckResize, 0, 0);
	SlRenderer::QueueFunctionTask(&MoviePlayer2::Update, 0, 0);
}
