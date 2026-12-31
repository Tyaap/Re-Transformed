#include "SeWindow_Platform.h"
#include "SeRender/Common/SeWindowNodePlatform.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SeCore/Common/SeApp.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.inl"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "SeRender/Common/SeWindowDisplaySetup.h"
#include <malloc.h>
#include <new>

// The start of a frame's window rendering: the display's event query is issued.
void SeWindow_BeginFrame(SlRenderContext&)
{
	SlDisplay_Platform::IssueEventQuery();
}

// the pre and post render events around the main render
void SeEventListeners_NotifyPreRender(SlRenderContext& context)
{
	SlRenderer::TriggerEvent(context, kSlRenderEvent_PreRender);
}

void SeEventListeners_NotifyPostRender(SlRenderContext& context)
{
	SlRenderer::TriggerEvent(context, kSlRenderEvent_PostRender);
}

// the platform part of a window: no window handle of its own yet
SeWindowNode_Platform::SeWindowNode_Platform(SeWindowNode& window) : m_hWnd(reinterpret_cast<void*>(-1)), m_pWindow(&window)
{
}

SeWindowNode_Platform::~SeWindowNode_Platform()
{
}

// the application's display settings, into the display's init parameters
void SeWindowDisplaySetup::SetDisplayFromApp(SlRendererInitParams*, SlDisplayInitParams* display, SlAnimManagerInitParams*)
{
	display->m_fullScreen = SeApp::ms_pSingleton->m_settings.m_windowed == 0;
	display->m_width = SeApp::ms_pSingleton->m_settings.m_width;
	display->m_height = SeApp::ms_pSingleton->m_settings.m_height;
	display->m_colourBits = SeApp::ms_pSingleton->m_settings.m_displayColourBits;
	display->m_adapterGuidWord0 = SeApp::ms_pSingleton->m_deviceGuidWord0;
	display->m_adapterGuidWord1 = SeApp::ms_pSingleton->m_deviceGuidWord1;
	display->m_adapterGuidWord2 = SeApp::ms_pSingleton->m_deviceGuidWord2;
	display->m_adapterGuidWord3 = SeApp::ms_pSingleton->m_deviceGuidWord3;
	display->m_vsync = SeApp::ms_pSingleton->m_settings.m_displaySettingDC;
}

// the application platform refreshed and its window read
void SeApp_ReadRenderWindow(SlRenderContext&, void*, void** window)
{
	SeApp::ms_pSingleton->m_platform.InitWindow();
	*window = SeApp::ms_pSingleton->m_platform.GetWindow();
}

// a window with a handle of its own (not the render window) presents its back buffer there,
// without flipping
void SeWindowNode_Platform::EndWindowTask(SlRenderContext& context)
{
	SlPresentParams params(m_hWnd);
	if (params.m_hDestWindow != SeApp::ms_pSingleton->m_platform.GetRenderWindow() && params.m_hDestWindow != reinterpret_cast<void*>(-1))
	{
		params.m_flip = 0;
		SlDisplay::Present(context, &params);
	}
}

void SeWindowNode_Platform::CreateRenderTargets(SlRenderContext& context, unsigned int count, const SeWindowRenderTextureDesc* descs, SlResPtr<SlTexture>* textures, unsigned int)
{
	SlTextureCreationParams* const params = new (_alloca(count * sizeof(SlTextureCreationParams))) SlTextureCreationParams[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		params[i].m_width = descs[i].m_width;
		params[i].m_height = descs[i].m_height;
		params[i].m_format = descs[i].m_format;
		params[i].m_renderTarget = 1;
	}
	SlTexture_Platform::Create(context, count, params, textures);
}

// The PC's window defaults: deferred rendering unless the command line asks for "forwardrender".
void SeWindowNodeCreationParams::OverideDefaults_Platform()
{
	m_deferred = SeApp::ms_pSingleton->FindCommandLineArg("forwardrender") == 0;
}

SeWindowDisplaySetup::~SeWindowDisplaySetup()
{
}

void SeWindowNode_Platform::BeginWindowTask(SlRenderContext&)
{
}

// the PC targets need no update after a resize
void SeWindowNode_Platform::OnUpdateTargets(SlRenderContext&, void*)
{
}

// the end of the render task: the frame is flushed before it is shown
void SeWindowManager_Platform_EndRenderTask(SlRenderContext& context)
{
	SlPresentParams params(0);
	params.m_hDestWindow = SeApp::ms_pSingleton->m_platform.GetRenderWindow();
	SlDisplay_Platform::IssueEventQuery();
	SlDisplay_Platform::WaitForEventQuery();
	SlDisplay::Present(context, &params);
}

SlResPtr<SlTexture> SeWindowNode_Platform::CreateRenderTarget(SlRenderContext& context, unsigned int width, unsigned int height, unsigned int format, unsigned int)
{
	SlTextureCreationParams params;
	params.m_width = width;
	params.m_height = height;
	params.m_format = format;
	params.m_renderTarget = 1;
	SlResPtr<SlTexture> texture = SlTexture_Create();
	texture->Create(context, params);
	return texture;
}

void SeWindowNode_Platform::GetForwardRenderTargetDimensions(SlRenderContext& context, unsigned int* width, unsigned int* height)
{
	const SlResPtr<SlTexture> target = m_pWindow->GetTargetTexture(context);
	if (target.Get() != 0)
	{
		*width = target->m_width;
		*height = target->m_height;
	}
	else
	{
		*width = 1280;
		*height = 720;
	}
}

// the callback SeWindowManager::OnOpen gives SlRenderer::Init: once the device is up the
// render thread calls it with the init command, and the display's window is set to the app's
void SeWindowManager_PreInitRenderThread_Task(SlRenderContext& context, void* command)
{
	SlRendererInitCommand* const init = static_cast<SlRendererInitCommand*>(command);
	SeApp_ReadRenderWindow(context, init, &init->m_display.m_window);
}
