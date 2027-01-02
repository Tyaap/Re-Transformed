#include "SeWindow_Tasks_Create.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneCopyRenderTargetTask.h"
#include "SlSceneManager/Common/SlSceneDOFTask.h"
#include "SlSceneManager/Common/SlSceneForwardRenderAllTask.h"
#include "SlSceneManager/Common/SlScenePassThroughTask.h"
#include "SlSceneManager/Common/SlSceneTaskList.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlSceneManager/Common/SlUpscaling.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SlSceneManager/Common/SlSceneCamera.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlSceneManager/Common/SlSceneFogTask.h"
#include "SlSceneManager/Common/SlSceneForwardRenderTask.h"
#include "SlSceneManager/Common/SlSceneGBufferTask.h"
#include "SlSceneManager/Common/SlScenePSSMMaskTask.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlSceneManager/Common/SlSceneSSAOFogTask.h"
#include "SlSceneManager/Common/SlSceneSSAOTask.h"
#include "SlSceneManager/Common/SlSceneUnlitModelsTask.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlModel/Common/SlCamera.h"
#include "SeTexture.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeApp.h"
#include "SlRender/Common/SlTextureLock.h"
#include "SlRender/Common/SlTexture.inl"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlModel/Common/SlCamera.inl"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "SeWindow.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlSceneManager/PcDx9/SlTextureFormat.h"
#include <new>
#include "SlMaths/Common/SlMathsConstants.h"

// Guessed: the function names.

// The scene library's allocation hook (malloc by default).
SlSceneRef<SlSceneCamera> SeWindow_CreateSceneCamera()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneCamera), 16);
	return SlSceneRef<SlSceneCamera>(new (memory) SlSceneCamera());
}

// (handed back as a plain task: the deferred window keeps it as its last screen task)
SlSceneRef<SlSceneTask> SeWindow_CreateForwardRenderTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneForwardRenderTask), 16);
	return SlSceneRef<SlSceneTask>(new (memory) SlSceneForwardRenderTask());
}

SlSceneRef<SlSceneForwardRenderAllTask> SeWindow_CreateForwardRenderAllTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneForwardRenderAllTask), 16);
	return SlSceneRef<SlSceneForwardRenderAllTask>(new (memory) SlSceneForwardRenderAllTask());
}

SlSceneRef<SlSceneDeferredShadingTask> SeWindow_CreateDeferredShadingTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneDeferredShadingTask), 16);
	return SlSceneRef<SlSceneDeferredShadingTask>(new (memory) SlSceneDeferredShadingTask());
}

SlSceneRef<SlSceneTonalBloomColourGradingTask> SeWindow_CreateTonalBloomColourGradingTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneTonalBloomColourGradingTask), 16);
	return SlSceneRef<SlSceneTonalBloomColourGradingTask>(new (memory) SlSceneTonalBloomColourGradingTask());
}

SlSceneRef<SlSceneGBufferTask> SeWindow_CreateGBufferTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneGBufferTask), 16);
	return SlSceneRef<SlSceneGBufferTask>(new (memory) SlSceneGBufferTask());
}

SlSceneRef<SlSceneSSAOTask> SeWindow_CreateSSAOTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneSSAOTask), 16);
	return SlSceneRef<SlSceneSSAOTask>(new (memory) SlSceneSSAOTask());
}

// (handed back as a plain task: the window keeps it as its flare-before task)
SlSceneRef<SlSceneTask> SeWindow_CreatePassThroughTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlScenePassThroughTask), 16);
	return SlSceneRef<SlSceneTask>(new (memory) SlScenePassThroughTask());
}

SlSceneRef<SlScenePSSMTask> SeWindow_CreatePSSMTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlScenePSSMTask), 16);
	return SlSceneRef<SlScenePSSMTask>(new (memory) SlScenePSSMTask());
}

SlSceneRef<SlScenePSSMMaskTask> SeWindow_CreatePSSMMaskTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlScenePSSMMaskTask), 16);
	return SlSceneRef<SlScenePSSMMaskTask>(new (memory) SlScenePSSMMaskTask());
}

SlSceneRef<SlSceneCopyRenderTargetTask> SeWindow_CreateCopyRenderTargetTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneCopyRenderTargetTask), 16);
	return SlSceneRef<SlSceneCopyRenderTargetTask>(new (memory) SlSceneCopyRenderTargetTask());
}

SlSceneRef<SlSceneFogTask> SeWindow_CreateFogTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneFogTask), 16);
	return SlSceneRef<SlSceneFogTask>(new (memory) SlSceneFogTask());
}

SlSceneRef<SlSceneSSAOFogTask> SeWindow_CreateSSAOFogTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneSSAOFogTask), 16);
	return SlSceneRef<SlSceneSSAOFogTask>(new (memory) SlSceneSSAOFogTask());
}

SlSceneRef<SlSceneUnlitModelsTask> SeWindow_CreateUnlitModelsTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneUnlitModelsTask), 16);
	return SlSceneRef<SlSceneUnlitModelsTask>(new (memory) SlSceneUnlitModelsTask());
}

SlSceneRef<SlSceneDOFTask> SeWindow_CreateDOFTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneDOFTask), 16);
	return SlSceneRef<SlSceneDOFTask>(new (memory) SlSceneDOFTask());
}

SlSceneRef<SlSceneDeferredGIShadingTask> SeWindow_CreateDeferredGIShadingTask()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneDeferredGIShadingTask), 16);
	return SlSceneRef<SlSceneDeferredGIShadingTask>(new (memory) SlSceneDeferredGIShadingTask());
}

void SeWindowNode::RemoveDOFTaskInternal()
{
	if (m_dofTask.Get() == 0)
	{
		return;
	}
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_dofTask));
	m_dofTask = SlSceneRef<SlSceneTask>();
	SetWindowFlag(WindowFlag_HasDOF, false);
}

void SeWindowNode::DeleteDeferredRenderTasks(SlRenderContext&)
{
	m_whiteTexture.Reset();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_screenToneMappingTask));
	m_screenToneMappingTask = SlSceneRef<SlSceneTonalBloomColourGradingTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_screenFlareBeforeTask));
	m_screenFlareBeforeTask = SlSceneRef<SlSceneTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_screenLastTask));
	m_screenLastTask = SlSceneRef<SlSceneTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_unlitModelsTask));
	m_unlitModelsTask = SlSceneRef<SlSceneUnlitModelsTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_copyToColourTask));
	m_copyToColourTask = SlSceneRef<SlSceneCopyRenderTargetTask>();
	m_colourToCopyTask = SlSceneRef<SlSceneCopyRenderTargetTask>();
	m_fogTask = SlSceneRef<SlSceneFogTask>();
	m_ssaoFogTask->OnDelete();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_ssaoFogTask));
	m_ssaoFogTask = SlSceneRef<SlSceneSSAOFogTask>();
	m_ssaoTask = SlSceneRef<SlSceneSSAOTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_deferredGiTask));
	m_deferredGiTask = SlSceneRef<SlSceneDeferredGIShadingTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_deferredShadingTask));
	m_deferredShadingTask = SlSceneRef<SlSceneDeferredShadingTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_pssmMaskTask));
	m_pssmMaskTask = SlSceneRef<SlScenePSSMMaskTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_gBufferTask));
	m_gBufferTask = SlSceneRef<SlSceneGBufferTask>();
	m_pTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_pssmTask));
	m_pssmTask = SlSceneRef<SlScenePSSMTask>();
	if (m_bHasDOF)
	{
		RemoveDOFTaskInternal();
	}
	for (int i = 0; i < 10; ++i)
	{
		m_targets[i].Reset();
	}
	SlSceneTaskList* const list = m_pTaskList;
	if (list != 0)
	{
		list->~SlSceneTaskList();
		g_SlSceneAllocator.m_pFree(list);
	}
}

// The window's render tasks taken off its base task list and dropped (tone mapping, flare, last,
// copy target), its ten render targets dropped, the base task list deleted, then the model
// library shut down.
void SeWindowNode::DeleteForwardRenderTasks(SlRenderContext& context)
{
	m_pBaseTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_toneMappingTask));
	m_toneMappingTask = SlSceneRef<SlSceneTonalBloomColourGradingTask>();
	m_pBaseTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_flareBeforeTask));
	m_flareBeforeTask = SlSceneRef<SlSceneTask>();
	m_pBaseTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_lastTask));
	m_lastTask = SlSceneRef<SlSceneForwardRenderAllTask>();
	m_pBaseTaskList->RemoveTask(SlSceneRef<SlSceneTask>(m_copyTargetTask));
	m_copyTargetTask = SlSceneRef<SlSceneCopyRenderTargetTask>();
	for (int i = 0; i < 10; ++i)
	{
		m_targets[i].Reset();
	}
	SlSceneTaskList* const list = m_pBaseTaskList;
	if (list != 0)
	{
		list->~SlSceneTaskList();
		g_SlSceneAllocator.m_pFree(list);
	}
	SlModelLibrary::Shutdown(context);
}

// Render-thread entry point: removes the window's DOF task.
void SeWindowNode::RemoveDOFTaskWrapper(SlRenderContext&, void* window)
{
	static_cast<SeWindowNode*>(window)->RemoveDOFTaskInternal();
}

void SeWindowNode::AddDOFTaskInternal(SlRenderContext& context)
{
	if (m_dofTask.Get() != 0 || !m_bRenderDeferred)
	{
		return;
	}
	const SlResPtr<SlTexture> colour(m_targets[3]);
	const SlResPtr<SlTexture> depth(m_targets[1]);
	m_dofTask = SeWindow_CreateDOFTask();
	SlSceneDOFTask* const task = static_cast<SlSceneDOFTask*>(m_dofTask.Get());
	task->Init(context, colour, depth, colour);
	task->SetSceneCamera(m_sceneCamera);
	const SlSceneRef<SlSceneTask> before(m_screenLastTask);
	const SlSceneRef<SlSceneTask> added(m_dofTask);
	m_pTaskList->InsertAfter(added, before);
	SetWindowFlag(WindowFlag_HasDOF, true);
}

// The render-thread half of a window's deletion (queued by OnScheduledForDeletion): the camera,
// the camera task, the screen and scene cameras and the library camera dropped; a window with its
// own user task list (flag 0x200) deletes that list, any other deletes its deferred or forward
// render tasks; then the ten render target nodes are released.
void SeWindowNode::OnDeleteWindowTask(SlRenderContext& context, void*)
{
	if (!m_camera.IsNull())
	{
		m_camera = SlSceneRef<SlSceneCamera>();
	}
	if (!m_shadowCamera.IsNull())
	{
		m_shadowCamera = SlSceneRef<SlSceneCamera>();
	}
	if (!m_screenCamera.IsNull())
	{
		m_screenCamera = SlSceneRef<SlSceneCamera>();
	}
	if (!m_sceneCamera.IsNull())
	{
		m_sceneCamera = SlSceneRef<SlSceneCamera>();
	}
	m_slCamera.Reset();
	if (!m_bUserTasks)
	{
		if (m_bRenderDeferred)
		{
			DeleteDeferredRenderTasks(context);
		}
		else
		{
			DeleteForwardRenderTasks(context);
		}
	}
	else
	{
		SlSceneTaskList* const list = m_pUserTaskList;
		if (list != 0)
		{
			list->~SlSceneTaskList();
			g_SlSceneAllocator.m_pFree(list);
		}
	}
	for (int i = 0; i < 10; ++i)
	{
		m_renderTargets[i] = 0;
	}
}

// Not in the original: the view's size becomes the scene's (the renderscale setting), for a window on the screen (not one
// drawn to a texture)
SlSceneSize SeWindowNode::GetSceneSize(SlRenderContext& context, const SlResPtr<SlTexture>& target, unsigned int& width, unsigned int& height) const
{
	if (target.Get() != g_SlDefaultColourTarget.Get())
	{
		return kSlSceneSize_Screen;
	}
	const unsigned int viewWidth = width;
	SlUpscaling::GetSceneSize(context, target->m_width, target->m_height, width, height);
	return SlUpscaling::IsUsed() ? kSlSceneSize_Upscaled : width > viewWidth ? kSlSceneSize_Larger : kSlSceneSize_Screen;
}

void SeWindowNode::CreateDeferredRenderTasks(SlRenderContext& context)
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneTaskList), 16);
	m_pTaskList = new (memory) SlSceneTaskList(50);

	const SlResPtr<SlTexture> target = GetTargetTexture(context);
	float scaleX = static_cast<float>(target->m_width) / SeWindowManager::ms_vcDimensions[0];
	float scaleY = static_cast<float>(target->m_height) / SeWindowManager::ms_vcDimensions[1];
	if (m_settings.m_scaleTargets != 0)
	{
		scaleX = m_settings.m_targetScaleX * scaleX;
		scaleY = m_settings.m_targetScaleY * scaleY;
	}
	const float rectWidth = m_rect.m_width;
	unsigned int width = static_cast<unsigned int>(rectWidth * scaleX);
	const float rectHeight = m_rect.m_height;
	unsigned int height = static_cast<unsigned int>(rectHeight * scaleY);
	if (m_settings.m_scaleTargets != 0)
	{
		width = (width + 0x1F) & ~0x1Fu;
		height = (height + 0x1F) & ~0x1Fu;
	}
	// not in the original: the scene of the screen's windows in another size than theirs
	const unsigned int viewWidth = width;
	const unsigned int viewHeight = height;
	const SlSceneSize sceneSize = GetSceneSize(context, target, width, height);

	if (m_targets[5].Get() == 0)
	{
		SeWindowRenderTextureDesc descs[7];
		descs[0].m_width = width;
		descs[0].m_height = height;
		descs[0].m_format = SlTextureFormat_A16B16G16R16F;
		descs[1].m_width = width;
		descs[1].m_height = height;
		descs[1].m_format = SlTextureFormat_A16B16G16R16F;
		for (int i = 2; i < 7; ++i)
		{
			descs[i].m_width = width;
			descs[i].m_height = height;
			descs[i].m_format = SlTextureFormat_A8R8G8B8;
		}
		const SlResPtr<SlTexture> defaultDepth = g_SlDefaultDepthTarget;
		if (defaultDepth->m_width == width && defaultDepth->m_height == height)
		{
			m_targets[1] = defaultDepth;
		}
		else
		{
			m_targets[1] = m_platform.CreateRenderTarget(context, width, height, defaultDepth->m_format, 0);
		}
		m_platform.CreateRenderTargets(context, 2, descs, &m_targets[3], 0);
		if (SlRenderer_IsDeferredShading() != 0)
		{
			m_platform.CreateRenderTargets(context, 4, &descs[2], &m_targets[5], 0);
			m_targets[9] = SlResPtr<SlTexture>();
		}
		else
		{
			m_platform.CreateRenderTargets(context, 5, &descs[2], &m_targets[5], 0);
		}
	}
	const SlResPtr<SlTexture> depth = m_targets[1];
	const SlResPtr<SlTexture> colour = m_targets[3];
	const SlResPtr<SlTexture> gBuffer0 = m_targets[5];
	const SlResPtr<SlTexture> gBuffer1 = m_targets[6];
	const SlResPtr<SlTexture> gBuffer2 = m_targets[7];
	const SlResPtr<SlTexture> gBuffer3 = m_targets[9];
	const SlResPtr<SlTexture> shadowMask = m_targets[8];
	const SlResPtr<SlTexture> copy = m_targets[4];
	const unsigned int clearFlags = (m_bClearColourRGBA ? kClear_ColourMask : 0) | (m_flags & kWindowFlags_ClearDepthStencil) * (kClear_Depth / kWindowFlag_ClearDepth);

	int quality = SeApp::ms_pSingleton->m_settings.m_shadowLevel;
	if (m_settings.m_hasShadowQuality != 0)
	{
		quality = m_settings.m_shadowQuality;
	}
	unsigned int shadowSize;
	unsigned int cascades;
	if (quality != 0)
	{
		// not in the original: past 2, the size doubled each step (halved again by the shadow task while the device or its
		// memory can't hold it)
		shadowSize = quality > 2 ? 1024u << (quality - 2 > 4 ? 4 : quality - 2) : 1024u;
		// not in the original: a fourth split (a cell the grid of three leaves empty)
		cascades = quality >= 2 && SlScenePSSMTask::s_quality >= 3 ? 4 : 3;
	}
	else
	{
		shadowSize = 512;
		cascades = 2;
	}
	if (m_settings.m_hasShadowQuality != 0)
	{
		shadowSize = m_settings.m_shadowSize;
	}
	m_pssmTask = SeWindow_CreatePSSMTask();
	m_pssmTask->Init(context, shadowSize, cascades);
	m_pssmTask->SetSceneCamera(m_shadowCamera);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_pssmTask));

	SlSimdMath::SlMatrixStack::PushUnitMatrix();
	SlSimdMath::SlMatrixStack::RotateX(3.9265928f);
	SlSimdMath::SlMatrix4 light;
	SlSimdMath::SlMatrixStack::GetMatrix(&light);
	SlSimdMath::SlMatrixStack::PopMatrix();
	if (m_pssmTask.Get() != 0)
	{
		m_pssmTask->SetLightMatrix(light);
	}

	m_gBufferTask = SeWindow_CreateGBufferTask();
	m_gBufferTask->Init(context, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth);
	m_gBufferTask->m_outputWidth = sceneSize == kSlSceneSize_Upscaled ? viewWidth : 0;
	m_gBufferTask->m_outputHeight = sceneSize == kSlSceneSize_Upscaled ? viewHeight : 0;
	m_gBufferTask->m_clear.m_flags = clearFlags;
	const SlColourfRGBA clearColour(static_cast<float>(m_backgroundColour[0] / (m_backgroundColour[0] + 0.5)),
		static_cast<float>(m_backgroundColour[1] / (m_backgroundColour[1] + 0.5)),
		m_backgroundColour[2] / (m_backgroundColour[2] + 0.5f), m_backgroundColour[3]);
	m_gBufferTask->m_clear.m_colour = clearColour;
	m_gBufferTask->SetSceneCamera(m_sceneCamera);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_gBufferTask));

	m_pssmMaskTask = SeWindow_CreatePSSMMaskTask();
	m_pssmMaskTask->Init(context, m_pssmTask, shadowMask, depth, gBuffer3);
	m_pssmMaskTask->m_normals = gBuffer2;  // not in the original
	m_pssmMaskTask->SetSceneCamera(m_shadowCamera);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_pssmMaskTask));

	const SlResPtr<SlTexture> none;
	m_deferredShadingTask = SeWindow_CreateDeferredShadingTask();
	m_deferredShadingTask->Init(context, SeWindowManager::ms_pSceneManager, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth, colour, shadowMask);
	m_deferredShadingTask->SetSceneCamera(m_screenCamera);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_deferredShadingTask));

	m_deferredGiTask = SeWindow_CreateDeferredGIShadingTask();
	m_deferredGiTask->Init(context, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth, colour, shadowMask, none);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_deferredGiTask));

	m_ssaoTask = SeWindow_CreateSSAOTask();
	m_ssaoTask->Init(context, colour, SlRenderer_IsDeferredShading() != 0 ? depth : gBuffer3, gBuffer2, gBuffer0, copy);
	m_ssaoTask->SetSceneCamera(m_sceneCamera);
	m_ssaoTask->m_available[0] = SeApp::ms_pSingleton->m_settings.m_ambientOcclusion;
	// not the original's motion blur setting: with motion blur off the occlusion went unblurred, its 3x3 noise left as
	// a checkerboard; the blur goes with the occlusion
	m_ssaoTask->m_available[1] = SeApp::ms_pSingleton->m_settings.m_ambientOcclusion;
	m_ssaoTask->m_available[2] = SeApp::ms_pSingleton->m_settings.m_motionBlurEnabled;

	m_fogTask = SeWindow_CreateFogTask();
	m_fogTask->Init(context, gBuffer0, SlRenderer_IsDeferredShading() != 0 ? depth : gBuffer3, colour, copy);
	m_fogTask->SetSceneCamera(m_sceneCamera);

	m_colourToCopyTask = SeWindow_CreateCopyRenderTargetTask();
	m_colourToCopyTask->Init(context, colour, copy);

	m_ssaoFogTask = SeWindow_CreateSSAOFogTask();
	m_ssaoFogTask->Init(context, m_ssaoTask, m_fogTask, m_colourToCopyTask, gBuffer0, gBuffer2);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_ssaoFogTask));

	m_unlitModelsTask = SeWindow_CreateUnlitModelsTask();
	m_unlitModelsTask->InitForDeferredShading(context, copy, depth);
	m_unlitModelsTask->SetSceneCamera(m_camera);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_unlitModelsTask));

	m_copyToColourTask = SeWindow_CreateCopyRenderTargetTask();
	m_copyToColourTask->Init(context, copy, colour);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_copyToColourTask));

	m_screenLastTask = SeWindow_CreateForwardRenderTask();
	static_cast<SlSceneForwardRenderTask*>(m_screenLastTask.Get())->m_sampler6Texture = copy;
	static_cast<SlSceneForwardRenderTask*>(m_screenLastTask.Get())->InitForDeferredShading(context, colour, depth);
	static_cast<SlSceneForwardRenderTask*>(m_screenLastTask.Get())->m_lightMask = m_renderMask & (SlSceneLayer_AllLights | SlSceneLayer_LightsExtra);
	static_cast<SlSceneForwardRenderTask*>(m_screenLastTask.Get())->SetSceneCamera(m_camera);
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_screenLastTask));

	if (m_bHasDOF)
	{
		AddDOFTaskInternal(context);
	}

	m_screenFlareBeforeTask = SeWindow_CreatePassThroughTask();
	SlScenePassThroughTask* const flare = static_cast<SlScenePassThroughTask*>(m_screenFlareBeforeTask.Get());
	flare->Init(context, colour, target);
	m_screenToneMappingTask = SeWindow_CreateTonalBloomColourGradingTask();
	m_screenToneMappingTask->m_sceneSize = sceneSize;
	m_screenToneMappingTask->m_screenWidth = viewWidth;
	m_screenToneMappingTask->m_screenHeight = viewHeight;
	m_screenToneMappingTask->m_solidScene = copy;
	m_screenToneMappingTask->Init(context, colour, depth, SlResPtr<SlTexture>(), target, gBuffer2);
	m_screenToneMappingTask->m_fxaaOn = SeApp::ms_pSingleton->m_settings.m_antiAliasing;
	m_screenFlareBeforeTask->m_enabled = 0;
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_screenFlareBeforeTask));
	m_pTaskList->AddTask(SlSceneRef<SlSceneTask>(m_screenToneMappingTask));

	SlTextureCreationParams params;
	params.m_width = 1;
	params.m_height = 1;
	params.m_format = SlTextureFormat_L8;
	m_whiteTexture = SlTexture_Create();
	m_whiteTexture->Create(context, params);
	SlTextureLock lock;
	m_whiteTexture->m_platform.Lock(context, &lock, 0, 0, 2);
	if (lock.m_pBits != 0)  // (not in the original: none while the device is lost)
	{
		*lock.m_pBits = '\xFF';
	}
	m_whiteTexture->m_platform.Unlock(context, &lock, 0, 0);
}

void SeWindowNode::CreateForwardRenderTasks(SlRenderContext& context)
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneTaskList), 16);
	m_pBaseTaskList = new (memory) SlSceneTaskList(50);

	SlResPtr<SlTexture> target = GetTargetTexture(context);
	unsigned int width;
	unsigned int height;
	m_platform.GetForwardRenderTargetDimensions(context, &width, &height);
	if (m_targets[3].Get() == 0)
	{
		m_targets[3] = m_platform.CreateRenderTarget(context, width, height, 13, 1);
		m_targets[4] = m_platform.CreateRenderTarget(context, width, height, 13, 1);
	}
	const SlResPtr<SlTexture> colour = m_targets[3];
	const SlResPtr<SlTexture> colourCopy = m_targets[4];

	int colourWidth;
	int colourHeight;
	colour->m_platform.GetRenderSize(&colourWidth, &colourHeight);
	const float colourScaleX = static_cast<float>(static_cast<unsigned int>(colourWidth)) / SeWindowManager::ms_vcDimensions[0];
	const float colourScaleY = static_cast<float>(static_cast<unsigned int>(colourHeight)) / SeWindowManager::ms_vcDimensions[1];
	const unsigned int colourX = static_cast<unsigned int>(m_rect.m_left * colourScaleX);
	const unsigned int colourY = static_cast<unsigned int>(m_rect.m_top * colourScaleY);
	const unsigned int colourW = static_cast<unsigned int>(m_rect.m_width * colourScaleX);
	const unsigned int colourH = static_cast<unsigned int>(m_rect.m_height * colourScaleY);

	const unsigned int targetWidth = target->m_width;
	const unsigned int targetHeight = target->m_height;
	const SlResPtr<SlTexture> defaultDepth = g_SlDefaultDepthTarget;
	if (defaultDepth.Get() != 0 && defaultDepth->m_width == targetWidth && defaultDepth->m_height == targetHeight)
	{
		m_targets[1] = defaultDepth;
	}
	else
	{
		m_targets[1] = m_platform.CreateRenderTarget(context, targetWidth, targetHeight, defaultDepth.Get() != 0 ? defaultDepth->m_format : 8, 1);
	}
	const SlResPtr<SlTexture> depth = m_targets[1];

	const unsigned int clearFlags = (m_bClearColourRGBA ? kClear_ColourMask : 0) | (m_flags & kWindowFlags_ClearDepthStencil) * (kClear_Depth / kWindowFlag_ClearDepth);
	m_lastTask = SeWindow_CreateForwardRenderAllTask();
	const SlResPtr<SlTexture> none;
	m_lastTask->Init(context, colour, depth, none);
	m_lastTask->SetSceneCamera(m_camera);
	m_lastTask->m_viewport.m_x = static_cast<unsigned short>(colourX);
	m_lastTask->m_viewport.m_y = static_cast<unsigned short>(colourY);
	m_lastTask->m_viewport.m_width = static_cast<unsigned short>(colourW);
	m_lastTask->m_viewport.m_height = static_cast<unsigned short>(colourH);
	m_lastTask->m_viewport.m_scissorX = static_cast<unsigned short>(colourX);
	m_lastTask->m_viewport.m_scissorY = static_cast<unsigned short>(colourY);
	m_lastTask->m_viewport.m_scissorWidth = static_cast<unsigned short>(colourW);
	m_lastTask->m_viewport.m_scissorHeight = static_cast<unsigned short>(colourH);
	m_lastTask->m_lightMask = m_renderMask & (SlSceneLayer_AllLights | SlSceneLayer_LightsExtra);
	m_lastTask->m_clear.m_flags = clearFlags;
	m_pBaseTaskList->AddTask(SlSceneRef<SlSceneTask>(m_lastTask));

	m_copyTargetTask = SeWindow_CreateCopyRenderTargetTask();
	m_copyTargetTask->Init(context, colour, colourCopy);
	m_pBaseTaskList->AddTask(SlSceneRef<SlSceneTask>(m_copyTargetTask));

	target = GetTargetTexture(context);
	const float targetScaleX = static_cast<float>(target->m_width) / SeWindowManager::ms_vcDimensions[0];
	const float targetScaleY = static_cast<float>(target->m_height) / SeWindowManager::ms_vcDimensions[1];
	const unsigned int targetX = static_cast<unsigned int>(m_rect.m_left * targetScaleX);
	const unsigned int targetY = static_cast<unsigned int>(m_rect.m_top * targetScaleY);
	const unsigned int targetW = static_cast<unsigned int>(m_rect.m_width * targetScaleX);
	const unsigned int targetH = static_cast<unsigned int>(m_rect.m_height * targetScaleY);
	m_flareBeforeTask = SeWindow_CreatePassThroughTask();
	static_cast<SlScenePassThroughTask*>(m_flareBeforeTask.Get())->Init(context, colour, target);
	m_flareBeforeTask->m_viewport.m_x = static_cast<unsigned short>(targetX);
	m_flareBeforeTask->m_viewport.m_y = static_cast<unsigned short>(targetY);
	m_flareBeforeTask->m_viewport.m_width = static_cast<unsigned short>(targetW);
	m_flareBeforeTask->m_viewport.m_height = static_cast<unsigned short>(targetH);
	m_flareBeforeTask->m_viewport.m_scissorX = static_cast<unsigned short>(targetX);
	m_flareBeforeTask->m_viewport.m_scissorY = static_cast<unsigned short>(targetY);
	m_flareBeforeTask->m_viewport.m_scissorWidth = static_cast<unsigned short>(targetW);
	m_flareBeforeTask->m_viewport.m_scissorHeight = static_cast<unsigned short>(targetH);
	m_pBaseTaskList->AddTask(SlSceneRef<SlSceneTask>(m_flareBeforeTask));

	m_toneMappingTask = SeWindow_CreateTonalBloomColourGradingTask();
	m_toneMappingTask->Init(context, colour, depth, SlResPtr<SlTexture>(), target, SlResPtr<SlTexture>());
	m_pBaseTaskList->AddTask(SlSceneRef<SlSceneTask>(m_toneMappingTask));
}

void SeWindowNode::RemoveDOFTask()
{
	if (m_bRenderDeferred)
	{
		SlRenderer::QueueFunctionTask(&SeWindowNode::RemoveDOFTaskWrapper, this, 0);
	}
}

// Render-thread entry point: adds the window's DOF task.
void SeWindowNode::AddDOFTaskWrapper(SlRenderContext& context, void* window)
{
	static_cast<SeWindowNode*>(window)->AddDOFTaskInternal(context);
}

void SeWindowNode::OnCreateWindowTask(SlRenderContext& context, void* data)
{
	if (m_bRenderDeferred && m_settings.m_hasShadowQuality != 0)
	{
		SetWindowFlag(WindowFlag_RenderTaskShadowMaps, m_settings.m_shadowsEnabled != 0);
	}
	m_slCamera = SlCamera::Create();
	m_slCamera->m_projectionType = 0;
	m_slCamera->CalcAABB();
	m_slCamera->m_handedness = 0;
	m_slCamera->CalcAABB();
	m_slCamera->m_far = 20000.0f;
	m_slCamera->CalcAABB();
	m_slCamera->m_near = 1.0f;
	m_slCamera->CalcAABB();
	m_slCamera->m_aspect = 16.0f / 9.0f;
	m_slCamera->CalcAABB();
	m_slCamera->m_fovY = 60.0f * kDegreesToRadians;
	m_slCamera->CalcAABB();

	const unsigned int renderMask = m_renderMask;
	const unsigned int cameraMask = (renderMask & (SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra)) | SlSceneLayer_Camera;
	const unsigned int shadowMask = m_bRenderTaskShadowMaps ? ((renderMask & (SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra)) | SlSceneLayer_ShadowCaster) : 0;
	const unsigned int screenMask = renderMask & (SlSceneLayer_AllLights | SlSceneLayer_LightsExtra);
	m_camera = SeWindow_CreateSceneCamera();
	m_camera.Get()->m_pCamera = m_slCamera;
	m_camera.Get()->SetGatherMask(cameraMask);
	m_screenCamera = SeWindow_CreateSceneCamera();
	m_screenCamera.Get()->m_pCamera = m_slCamera;
	m_screenCamera.Get()->SetGatherMask(screenMask);
	m_shadowCamera = SeWindow_CreateSceneCamera();
	m_shadowCamera.Get()->m_pCamera = m_slCamera;
	m_shadowCamera.Get()->SetGatherMask(shadowMask);
	m_sceneCamera = SeWindow_CreateSceneCamera();
	m_sceneCamera.Get()->m_pCamera = m_slCamera;
	m_sceneCamera.Get()->SetGatherMask(cameraMask);

	if (!m_bUserTasks)
	{
		if (m_bRenderDeferred)
		{
			CreateDeferredRenderTasks(context);
		}
		else
		{
			CreateForwardRenderTasks(context);
		}
	}
	else
	{
		void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneTaskList), 16);
		m_pUserTaskList = new (memory) SlSceneTaskList(50);
	}
	m_platform.OnUpdateTargets(context, data);
}

void SeWindowNode::AddDOFTask()
{
	if (m_bRenderDeferred)
	{
		SlRenderer::QueueFunctionTask(&SeWindowNode::AddDOFTaskWrapper, this, 0);
	}
}

// Render thread, the manager's start: the matrix stack (16 matrices from the global heap), the
// model library, the frame targets (the default colour and depth targets), the occlusion
// material (a new instance of "sesimple.material") and the occlusion quads' vertex declarations:
// position and colour, and position, colour and texture coordinate.
void SeWindowManager::RenderTaskOnCreateObjects(SlRenderContext& context, void*)
{
	SlSimdMath::SlMatrixStack::InitMatrixStack(static_cast<SlSimdMath::SlMatrix4*>(SlGlobalMalloc(16 * sizeof(SlSimdMath::SlMatrix4), 16, 0, 0)), 16);
	char modelLibraryData;
	SlModelLibrary::Init(context, &modelLibraryData);
	ms_pSE_RTTI_SINGLETON->m_pFrameTarget = g_SlDefaultColourTarget;
	ms_pSE_RTTI_SINGLETON->m_pFrameTarget2 = g_SlDefaultDepthTarget;
	const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<18>::Calc("sesimple.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	m_pMaterial = SlMaterial2_Allocate();
	m_pMaterial->Instance(context, source);

	m_pVertexDeclaration = SlVertexDeclaration_Create();
	SlVertexAttribute* elements = m_pVertexDeclaration->Open(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	m_pVertexDeclaration->Close(context);

	m_pVertexDeclaration_PTC = SlVertexDeclaration_Create();
	elements = m_pVertexDeclaration_PTC->Open(context, 3);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 16, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	m_pVertexDeclaration_PTC->Close(context);
}
