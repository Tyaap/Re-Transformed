#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "World.h"
#include "HUDOverlayScene.h"
#include "HUDOverlay_Text.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"

namespace HUD
{
	void HUDOverlayScene::Create()
	{
		const unsigned int sceneArgument = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
		const unsigned int sceneHash = Hash("HUD_OVERLAY_SCENE");
		ToolSceneManager()->CreateScene(sceneHash, true, sceneArgument);
	}

	void HUDOverlayScene::Destroy()
	{
		const unsigned int sceneHash = Hash("HUD_OVERLAY_SCENE");
		ToolSceneManager()->KillScene(sceneHash);
	}

	void HUDOverlayScene::HandleMessage(MsgID message, const MsgParam* params, unsigned int paramCount)
	{
		if (message == HUD_MSG_OVERLAY_QUEUE_STRING && paramCount >= 2)
		{
			m_text.QueueString(params[0].m_string, params[1].m_float);
		}
	}

	void HUDOverlayScene::Reset()
	{
		m_text.Reset();
	}

	void HUDOverlayScene::Update(float deltaTime)
	{
		m_text.Update(deltaTime);
	}

	void HUDOverlayScene::Show()
	{
		m_text.Show();
	}

	void HUDOverlayScene::Hide()
	{
		m_text.Hide();
	}

	// m_text is destroyed with the object
	HUDOverlayScene::~HUDOverlayScene()
	{
	}

	// the scene overlay and its text overlay
	HUDOverlayScene::HUDOverlayScene()
	{
	}
}
