#include "SeCore/Common/SeNodeRelease.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/Racer.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacerEffects.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SePostFx/Common/SeToneMappingRefNode_Attributes.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeApp.h"
#include "GameCamera.h"
#include "SeRender/Common/SeCamera.h"
#include "Libraries/Race/Source/MayaCamera.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "cFrontEndManager.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SePostFx/Common/SeToneMappingRefNode.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "SeRender/Common/SeWindowRect.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/Frontend/SumoToolRenderNode.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Libraries/Race/Source/World.h"
#include "GameAudioManager.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlRender/Common/SlRendererStatics.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

namespace
{
	const int kNumViews = 5;

	const unsigned int kNumMayaCameras = 6;

	const int kFullScreenView = 5;
	const int kNumWindows = 6;

	const unsigned int kFullScreenFlagsSet = 0x10080F;
	const unsigned int kFullScreenFlagsClear = 0x200;
	const unsigned int kViewportFlagsSet = 0x100208;
	const unsigned int kViewportFlagsClear = 0x807;
}

// the split screen windows' size and the right / lower windows' origin (a 5 by 8 gap between them)
float fXViewportHalfSize = 497.5f;  // 0x00B68D5C
float fYViewportHalfSize = 496.0f;  // 0x00B68D60
float fXViewportMidPos = 502.5f;  // 0x00B68D64
float fYViewportMidPos = 504.0f;  // 0x00B68D68

// the windows' origin and the window of a view that is not there: never written (the names are guesses)
static float s_viewportOrigin = 0.0f;
static SeWindowRect s_viewportUnused = { 0.0f, 0.0f, 0.0f, 0.0f };

SeWindowRect g_CameraManager_viewportRects[4][4] = {
	{ { 0.0f, 0.0f, 1000.0f, 1000.0f } },
	{ { 0.0f, 0.0f, 1000.0f, fYViewportHalfSize },{ 0.0f, fYViewportMidPos, 1000.0f, fYViewportHalfSize }, s_viewportUnused, s_viewportUnused },
	{ { s_viewportOrigin, s_viewportOrigin, fXViewportHalfSize, fYViewportHalfSize },
	 { fXViewportMidPos, s_viewportOrigin, fXViewportHalfSize, fYViewportHalfSize },
	 { (s_viewportOrigin + 250.0f + 2.5f), fYViewportMidPos, fXViewportHalfSize, fYViewportHalfSize },
	 s_viewportUnused },
	{ { s_viewportOrigin, s_viewportOrigin, fXViewportHalfSize, fYViewportHalfSize },
	 { fXViewportMidPos, s_viewportOrigin, fXViewportHalfSize, fYViewportHalfSize },
	 { s_viewportOrigin, fYViewportMidPos, fXViewportHalfSize, fYViewportHalfSize },
	 { fXViewportMidPos, fYViewportMidPos, fXViewportHalfSize, fYViewportHalfSize } }
};  // 0x00B68D70 [views - 1][view]

// Not in the original: two views side by side, each as wide as one of four players'
static const SeWindowRect s_sideBySideRects[2] = { { 0.0f, 0.0f, 497.5f, 1000.0f },{ 502.5f, 0.0f, 497.5f, 1000.0f } };

unsigned int CameraManager::ms_splitScreen = 0;

int CameraManager::IsRunning()
{
	return static_cast<int>(m_running);
}

void CameraManager::InternalUpdate(float dt)
{
	for (unsigned int view = 0; view < kNumViews; ++view)
	{
		CameraBase* const camera = m_gameCameras[view];
		if (camera != 0 && m_viewportWindows[static_cast<int>(view)].Get() != 0)
		{
			camera->Update(dt);
		}
	}
	for (unsigned int i = 0; i < kNumMayaCameras; ++i)
	{
		MayaCamera* const camera = m_mayaCameras[i];
		if (camera != 0)
		{
			camera->Update(dt);
		}
	}
}

void CameraManager::UpdatePostProcessNodes()
{
	for (int view = 0; view < kNumViews; ++view)
	{
		SeToneMappingRefInstanceNode* const tone = m_toneMapping[view];
		if (m_viewportWindows[view].Get() == 0 || tone == 0 || RaceHandler::m_ppCar == 0
			|| view < 0 || view >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[view];
		if (racer == 0)
		{
			continue;
		}
		RacerEffects* const effects = static_cast<RacerEffects*>(racer->m_services.GetService(ServiceHash_RACEREFFECTS));
		if (effects == 0)
		{
			continue;
		}
		if (RaceHandler::GetIsFinished(racer->m_index) != 0)
		{
			if (SeToneMappingRefInstanceNode::GetEnableMotionBlur() != 0 && tone->m_params.m_motionBlurGameUpdate != 0)
			{
				tone->m_params.m_motionBlurEnabled = 0;
				tone->m_params.m_motionBlurScale[0] = 0.0f;
				tone->m_params.m_motionBlurScale[1] = 0.06f;
				tone->m_params.m_motionBlurScale[2] = 0.17f;
				tone->m_params.m_ssaoFlags = 0;
			}
		}
		else
		{
			SlColourf<0, 1, 2, 3> params;   // the blur colour: GetMotionBlurParams copies all four floats
			if (effects->GetMotionBlurParams(&params) == 0 || SeApp::ms_pSingleton->m_settings.m_motionBlur == 0)
			{
				if (tone->m_params.m_motionBlurGameUpdate != 0)
				{
					tone->m_params.m_motionBlurEnabled = 0;
					tone->m_params.m_motionBlurScale[0] = 0.0f;
					tone->m_params.m_motionBlurScale[1] = 0.06f;
					tone->m_params.m_motionBlurScale[2] = 0.17f;
					tone->m_params.m_ssaoFlags = 0;
				}
			}
			else
			{
				float amount = 1.0f;
				SlSimdMath::SlVector4 velocity = racer->GetLinVelocity();
				if (SlSimdMath::Sqrt(SlSimdMath::Dot3(SlSimdMath::SlVec(velocity), SlSimdMath::SlVec(velocity))).X() > 0.0f)
				{
					velocity = SlSimdMath::Normalise3(SlSimdMath::SlVec(velocity));
					const SlSimdMath::SlVec forward = SlSimdMath::Normalise3(SlSimdMath::SlVec(racer->m_pGameCamera->m_pCameraNode->m_world.row[2]));
					amount = fabsf(SlSimdMath::Dot3(forward, SlSimdMath::SlVec(velocity)).X());
				}
				if (tone->m_params.m_motionBlurGameUpdate != 0)
				{
					amount = static_cast<float>(amount * 0.8f);
					tone->m_params.m_motionBlurEnabled = 1;
					tone->m_params.m_motionBlurScale[0] = amount * params[0];
					tone->m_params.m_motionBlurScale[1] = params[1];
					tone->m_params.m_motionBlurScale[2] = params[2];
					tone->m_params.m_ssaoFlags = 0;
				}
			}
		}
	}
}

// the racer whose view is this window
Racer* CameraManager::GetRacerForViewport(const SeWindowNode* window)
{
	for (int i = 0; i != RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		const int view = static_cast<int>(racer->m_view);
		if (view != -1 && view < kNumWindows && m_viewportWindows[view].Get() == window)
		{
			return racer;
		}
	}
	return 0;
}

void CameraManager::EnableViewport(unsigned int view)
{
	if (view >= kNumViews)
	{
		return;
	}
	SeWindowNode* const node = m_viewportWindows[view].Get();
	if (node == 0)
	{
		return;
	}
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	if (m_viewportWindows[view]->m_pssmTask.Get() != 0)
	{
		m_viewportWindows[view]->m_pssmTask.Get()->Invalidate();
	}
}

int CameraManager::IsAttachedToViewport(CameraBase* camera)
{
	int index = -1;
	if (camera != 0)
	{
		for (int view = 0; view < m_numViewsInUse; ++view)
		{
			if (m_viewportWindows[view].Get() != 0 && m_gameCameras[view] == camera)
			{
				index = view;
				break;
			}
		}
	}
	return index;
}

int CameraManager::IsAttachedToViewport(const SeInstanceCameraNode* camera)
{
	int index = -1;
	if (camera != 0)
	{
		for (int view = 0; view < m_numViewsInUse; ++view)
		{
			if (m_viewportWindows[view].Get() != 0 && m_viewportWindows[view].Get()->m_pCamera.Get() == camera)
			{
				index = view;
				break;
			}
		}
	}
	return index;
}

void CameraManager::OnPostIntegrate(float dt)
{
	InternalUpdate(dt);
	if (!(GameManager::m_GameConfig.m_pEvent != 0 && GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		UpdatePostProcessNodes();
	}
}

void CameraManager::Update(float dt)
{
	if (SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running == 0)
	{
		InternalUpdate(dt);
	}
}

// A new camera manager: no views, cameras, windows or render scene yet, each view with its own
// Maya camera, full screen.
CameraManager::CameraManager()
{
	m_pDefaultCamera = 0;
	m_numViewsInUse = 0;
	m_secondScreen = 0;
	m_renderList = 0;
	for (unsigned int view = 0; view < kNumWindows; ++view)
	{
		m_gameCameras[view] = 0;
		m_viewportWindows[view] = static_cast<SeWindowNode*>(0);
		m_mayaCameras[view] = new MayaCamera();
	}
	m_renderScene = static_cast<SeInstanceSceneNode*>(0);
	m_savedWindowFlags = 0;
	m_running = 0;
	m_isFullScreen = 1;
}

SePtr<SeWindowNode> CameraManager::GetViewportForRacer(const Racer* racer)
{
	if (racer != 0)
	{
		const int view = static_cast<int>(racer->m_view);
		if (view >= 0 && view < m_numViewsInUse)
		{
			return SePtr<SeWindowNode>(m_viewportWindows[view].Get());
		}
	}
	return SePtr<SeWindowNode>();
}

// Whether the window renders the scene.
bool CameraManager::IsSceneMemberOfWindow(SePtr<SeWindowNode> window, SePtr<SeInstanceSceneNode> scene)
{
	bool found = false;
	for (SeSceneGraphCache_v25::SceneList::const_iterator it =
		(window->m_pRenderScenes != 0 ? *window->m_pRenderScenes : window->m_scenes).begin(); it != (window->m_pRenderScenes != 0
		? *window->m_pRenderScenes : window->m_scenes).end(); ++it)
	{
		if (it->Get() == scene.Get())
		{
			found = true;
			break;
		}
	}
	return found;
}

// A Maya (cutscene) camera for a view (a negative view is the full-screen one, 5): the view's Maya
// camera follows the camera node with the field of view, the target and the flags given, and the
// view's window looks through that node.
void CameraManager::SetMayaCameraForViewport(int view, SeInstanceCameraNode* camera, float fov, SeInstanceTransformNode* target, unsigned int flags)
{
	if (view < 0)
	{
		view = kFullScreenView;
	}
	else if (view >= kNumWindows)
	{
		return;
	}
	if (m_mayaCameras[view] != 0)
	{
		m_mayaCameras[view]->SetBaseCamera(camera);
		m_mayaCameras[view]->m_fov = fov;
		m_mayaCameras[view]->m_pTarget = target;
		m_mayaCameras[view]->m_unknown10 = 0;
		m_mayaCameras[view]->m_flags = flags;
	}
	if (m_viewportWindows[view].Get() != 0)
	{
		m_viewportWindows[view].Get()->SetCamera(SePtr<SeInstanceCameraNode>(camera));
	}
}

void CameraManager::ResetViewportToDefaultCamera(int view)
{
	if (static_cast<unsigned int>(view) <= static_cast<unsigned int>(kFullScreenView) && view != kFullScreenView)
	{
		const CameraBase* const camera = m_gameCameras[view];
		if (camera == 0)
		{
			return;
		}
		SeInstanceCameraNode* node = camera->m_pCameraNode.Get();
		if (node == 0)
		{
			node = SeWindowManager::GetDefaultWindow().Get()->m_pCamera.Get();
		}
		if (m_viewportWindows[view].Get() != 0)
		{
			m_viewportWindows[view].Get()->SetCamera(SePtr<SeInstanceCameraNode>(node));
		}
		return;
	}
	SeWindowNode* const window = m_viewportWindows[kFullScreenView].Get();
	if (window != 0)
	{
		const SePtr<SeInstanceCameraNode> camera(m_pDefaultCamera);
		window->m_pCamera = camera;
	}
}

// the view's game camera; its window looks through the camera's node
void CameraManager::SetDefaultGameCameraForViewport(int view, CameraBase* camera)
{
	if (m_viewportWindows[view].Get() == 0)
	{
		return;
	}
	m_gameCameras[view] = camera;
	if (m_viewportWindows[view].Get() != 0)
	{
		const SePtr<SeInstanceCameraNode> node(camera->m_pCameraNode.Get());
		m_viewportWindows[view].Get()->m_pCamera = node;
	}
}

void CameraManager::SetFullscreenCameraToGameCamera(int view)
{
	if (m_viewportWindows[kFullScreenView].Get() == 0)
	{
		return;
	}
	const CameraBase* const camera = m_gameCameras[view];
	if (camera != 0)
	{
		m_viewportWindows[kFullScreenView]->m_pCamera = SePtr<SeInstanceCameraNode>(camera->m_pCameraNode.Get());
	}
	else
	{
		m_viewportWindows[kFullScreenView]->m_pCamera = SePtr<SeInstanceCameraNode>(m_pDefaultCamera);
	}
}

// the viewport's window hidden
void CameraManager::DisableViewport(unsigned int view)
{
	if (view < static_cast<unsigned int>(kNumViews) && m_viewportWindows[view].Get() != 0)
	{
		m_viewportWindows[view]->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// Each view with a window gets a tone mapping node when asked to (the one already there, else a new
// one under the scene root); the others have none.
void CameraManager::CreatePostProcessNodes(int create)
{
	for (int view = 0; view < kNumViews; ++view)
	{
		m_toneMapping[view] = 0;
		if (create != 1 || m_viewportWindows[view].Get() == 0)
		{
			continue;
		}
		SeManagerBase* const manager = SePostFxManager::ms_pSE_RTTI_SINGLETON;
		bool found = false;
		manager->m_instanceLock.Lock();
		++manager->m_instanceWalks;
		for (SeManagedNodeMap::const_iterator entry = manager->m_pInstances->begin(); entry != manager->m_pInstances->end(); ++entry)
		{
			SeToneMappingRefInstanceNode* const node = static_cast<SeToneMappingRefInstanceNode*>(entry->second);
			if (node->DerivesFrom(SeToneMappingRefInstanceNode::m_SE_RTTI) != 0)
			{
				found = true;
				m_toneMapping[view] = node;
				break;
			}
		}
		--manager->m_instanceWalks;
		manager->m_instanceLock.Unlock();
		if (found)
		{
			continue;
		}
		const SePtr<SeDefinitionNode> definition(SeCreateNode<SeToneMappingRefDefinitionNode>());
		if (definition.Get() == 0)
		{
			return;
		}
		const SePtr<SeInstanceNode > instance(definition->Instance("ToneMappingNode",
			static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()), 1).Get());
		if (instance.Get() != 0)
		{
			m_toneMapping[view] = static_cast<SeToneMappingRefInstanceNode*>(instance.Get());
		}
	}
}

void CameraManager::CreateViewports(int numViews, unsigned int secondScreen)
{
	static const char* const szCameraNames[4] = { "viewport0", "viewport1", "viewport2", "viewport3" };  // 0x00A030C0
	m_numViewsInUse = numViews;
	// not in the original
	const bool sideBySide = ms_splitScreen == 1 && numViews == 2 && secondScreen == 0;
	SiffScreenFit::SideBySide() = sideBySide;
	const unsigned int mirrored = GameManager::m_GameConfig.m_mirrored != 0;
	m_pDefaultCamera = SeWindowManager::GetDefaultWindow().Get()->m_pCamera.Get();
	m_viewportWindows[kFullScreenView] = SeWindowManager::GetDefaultWindow();
	int clearAll = (GameManager::m_GameConfig.m_pEvent != 0 && GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer);
	if (numViews == 1 && secondScreen == 0)
	{
		m_viewportWindows[0] = SeWindowManager::GetDefaultWindow();
		m_viewportWindows[0]->SetWindowFlag(SeWindowNode::WindowFlag_Flip3DWinding, mirrored != 0);
		m_viewportWindows[0]->SetWindowFlag(SeWindowNode::WindowFlag_ClearColourRGBA, clearAll != 0);
	}
	else
	{
		SeWindowNodeCreationParams params;
		params.m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLUE;
		params.m_pCamera = m_pDefaultCamera;
		clearAll = 1;
		params.m_clearAll = 0;
		for (int i = 0; i < numViews; ++i)
		{
			params.m_pName = szCameraNames[i];
			const SeWindowRect& rect = sideBySide ? s_sideBySideRects[i] : g_CameraManager_viewportRects[numViews - 1][i];
			params.m_rect.m_left = rect.m_left;
			params.m_rect.m_top = rect.m_top;
			params.m_rect.m_width = rect.m_width;
			params.m_rect.m_height = rect.m_height;
			params.m_renderMask = 1 << (i + 1);
			params.m_extraRenderMask = 0x1000 << (i + 1);
			params.m_hasShadowQuality = 1;
			params.m_shadowQuality = numViews <= 2;
			params.m_shadowSize = numViews <= 2 ? 1024 : 512;
			params.m_renderSumoTool = 1;
			params.m_clearDepth = 1;
			params.m_clearStencil = 1;
			// (not in the original: the view fills its part of a screen of any shape; the original kept 16:9 views
			// on other displays (m_notWidescreen), cut off above and below on a wider one)
			params.m_notWidescreen = 0;
			params.m_clearAll = 0;
			m_viewportWindows[i] = SeWindowNode::Create(params);
			m_viewportWindows[i]->SetWindowFlag(SeWindowNode::WindowFlag_Flip3DWinding, mirrored != 0);
			m_viewportWindows[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			SeWindowManager::AddActiveWindow(m_viewportWindows[i]);
			WaterSceneTask::AddWindow(m_viewportWindows[i]);
		}

		m_renderScene = SeCreateNode<SeInstanceSceneNode>();
		m_renderScene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_DontShow, 0);
		m_renderScene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
		m_renderScene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
		m_renderScene->SetUidName("FullScreenOverlayScene", 1);
		m_renderList = Hash("FullScreenWindowDisplayList");
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		const int hasDof = g_SlDisplay_isWidescreen != 1;
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->AddRenderList(m_renderList, 1000.0f, 1000.0f, false, hasDof == 1);
		const SePtr<SumoToolRenderNode> overlay(SeCreateNode<SumoToolRenderNode>());
		overlay->SetRenderList(m_renderList);
		m_renderScene->AddChildTail(SePtr<SeGraphNode>(overlay.Get()));
	}

	{
		const SePtr<SeWindowNode>& mainNode = SeWindowManager::GetDefaultWindow();
		const SePtr<SeWindowNode> main(mainNode.Get());
		SeWindowManager::RemoveActiveWindow(main);
		SeWindowManager::AddActiveWindow(main);
	}
	SeWindowManager::SetPreRenderClearBackBuffer(clearAll);
	m_secondScreen = 0;

	if (secondScreen != 0)
	{
		SeWindowNodeCreationParams params;
		params.m_rect.m_left = 0.0f;
		params.m_rect.m_top = 0.0f;
		params.m_rect.m_width = 1000.0f;
		params.m_rect.m_height = 1000.0f;
		params.m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLUE;
		params.m_clearAll = 0;
		params.m_shadowQuality = numViews == 1;
		params.m_shadowSize = numViews != 1 ? 512 : 1024;
		params.m_pCamera = m_pDefaultCamera;
		params.m_renderMask = 1 << (m_numViewsInUse + 1);
		params.m_extraRenderMask = 0x1000 << (m_numViewsInUse + 1);
		params.m_pName = "Private Viewport";
		params.m_clearDepth = 1;
		params.m_clearStencil = 1;
		params.m_renderSumoTool = 1;
		params.m_platform0C = 1;
		params.m_hasShadowQuality = 1;
		m_viewportWindows[m_numViewsInUse] = SeWindowNode::Create(params);
		m_viewportWindows[m_numViewsInUse]->SetWindowFlag(SeWindowNode::WindowFlag_Flip3DWinding, mirrored != 0);
		SeWindowManager::AddActiveWindowHead(m_viewportWindows[m_numViewsInUse]);
		WaterSceneTask::AddWindow(m_viewportWindows[m_numViewsInUse]);
		m_numViewsInUse += 1;
		m_secondScreen = 1;
	}
	RaceHandler::m_pWorld->m_pAudioManager->SetUpListeners(numViews, m_viewportWindows, secondScreen);
	CreatePostProcessNodes(m_numViewsInUse);
}

void CameraManager::RestoreDefaultWindow()
{
	if (m_renderScene.Get() == 0)
	{
		return;
	}
	const SePtr<SeWindowNode> mainNode(SeWindowManager::GetDefaultWindow().Get());
	const SePtr<SeNodeBase> rootNode(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	SeWindowNode* const window = mainNode.Get();
	SeInstanceSceneNode* const root = static_cast<SeInstanceSceneNode*>(rootNode.Get());
	const bool hasRenderScene = IsSceneMemberOfWindow(SePtr<SeWindowNode>(window), m_renderScene);
	const bool hasRoot = IsSceneMemberOfWindow(SePtr<SeWindowNode>(window), SePtr<SeInstanceSceneNode>(root));
	if (hasRenderScene)
	{
		window->m_scenes.remove(SePtr<SeInstanceSceneNode>(m_renderScene.Get()));
	}
	if (!hasRoot)
	{
		window->AddScene(SePtr<SeInstanceSceneNode>(root));
	}
	window->ModifyWindowFlags(kFullScreenFlagsSet, kFullScreenFlagsClear);
	SlRenderer::AddRenderTask(window, &SeWindowNode::SetUseSceneManagerTasks, reinterpret_cast<const void*>(1), 0);
	m_running = 0;
}

void CameraManager::SetupDefaultWindowAsOverlayScreen()
{
	m_running = 1;
	const SePtr<SeWindowNode> mainNode(SeWindowManager::GetDefaultWindow().Get());
	const SePtr<SeNodeBase> rootNode(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	SeWindowNode* const window = mainNode.Get();
	SeInstanceSceneNode* const root = static_cast<SeInstanceSceneNode*>(rootNode.Get());
	const bool hasRenderScene = IsSceneMemberOfWindow(SePtr<SeWindowNode>(window), m_renderScene);
	const bool hasRoot = IsSceneMemberOfWindow(SePtr<SeWindowNode>(window), SePtr<SeInstanceSceneNode>(root));
	if (hasRoot)
	{
		window->m_scenes.remove(SePtr<SeInstanceSceneNode>(root));
	}
	m_savedWindowFlags = window->m_flags;
	if (!hasRenderScene)
	{
		window->AddScene(m_renderScene);
	}
	window->ModifyWindowFlags(kViewportFlagsSet, kViewportFlagsClear);
	SlRenderer::AddRenderTask(window, &SeWindowNode::SetUseSceneManagerTasks, 0, 0);
}

void CameraManager::SetFullScreen()
{
	if (m_numViewsInUse != 1 && m_isFullScreen == 0)
	{
		RestoreDefaultWindow();
	}
	m_isFullScreen = 1;
	for (int view = 0; view < kNumViews; ++view)
	{
		DisableViewport(static_cast<unsigned int>(view));
	}
	SeWindowManager::GetDefaultWindow().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
}

void CameraManager::SetGameViewports()
{
	if (m_numViewsInUse == 1)
	{
		m_isFullScreen = 1;
	}
	else
	{
		SetupDefaultWindowAsOverlayScreen();
		m_isFullScreen = 0;
	}
	for (int view = 0; view < kNumViews; ++view)
	{
		if (m_viewportWindows[view].Get() != 0)
		{
			EnableViewport(static_cast<unsigned int>(view));
			ResetViewportToDefaultCamera(view);
		}
	}
	PopUpManager::ms_pSE_RTTI_SINGLETON->SwitchedToViewports();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->CreateVoiceScene();
}

CameraManager::~CameraManager()
{
	SiffScreenFit::SideBySide() = false;  // not in the original
	SetFullScreen();
	if (m_viewportWindows[kFullScreenView].Get() != 0)
	{
		m_viewportWindows[kFullScreenView]->SetWindowFlag(SeWindowNode::WindowFlag_Flip3DWinding, false);
	}
	for (int view = 0; view < kNumWindows; ++view)
	{
		if (view < kNumViews && m_viewportWindows[view].Get() != 0 && m_numViewsInUse != 1)
		{
			if (view != 0)
			{
				const SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(static_cast<SeAudio_Wwise_Listener_InstanceNode*>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(view).Get()));
				if (listener.Get() != 0)
				{
					listener->SetWindow(0);
				}
			}
			WaterSceneTask::RemoveWindow(m_viewportWindows[view]);
			SeWindowManager::RemoveActiveWindow(m_viewportWindows[view]);
		}
		m_gameCameras[view] = 0;
		SeNodeRelease::Release(m_viewportWindows[view]);
		if (m_mayaCameras[view] != 0)
		{
			delete m_mayaCameras[view];
		}
		m_mayaCameras[view] = 0;
	}
	const SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(static_cast<SeAudio_Wwise_Listener_InstanceNode*>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0).Get()));
	if (listener.Get() != 0)
	{
		const SePtr<SeWindowNode> main(SeWindowManager::GetDefaultWindow().Get());
		listener->SetWindow(main.Get());
	}
	if (m_renderScene.Get() != 0)
	{
		m_renderScene->RemoveFromGraph(1);
		SeNodeRelease::Release(m_renderScene);
	}
	m_pDefaultCamera = 0;
}

void CameraManager::ResetViewports()  // 0x006C9820
{
	SetFullScreen();
}
