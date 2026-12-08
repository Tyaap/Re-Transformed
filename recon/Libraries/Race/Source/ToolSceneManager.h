#pragma once
// The SumoTool scene manager every front end and HUD screen draws through: the tool manager's GetSceneManager.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"

inline SceneManager* ToolSceneManager()
{
	return EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
}
