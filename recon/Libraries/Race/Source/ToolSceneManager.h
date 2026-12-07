#pragma once
// Hand-written. The SumoTool scene manager every front end and HUD screen draws through.
// Known:
// - SceneManager's methods are __thiscall: callers pass the scene manager as this (the stack cleanup of
// IsObjectAnimFinished is 4 bytes for its one argument);
// - the usual way to get it is the tool manager's virtual GetSceneManager (on EmSumoToolManager::ms_pSE_RTTI_SINGLETON);
// some functions call GetSceneManager instead, which makes the same virtual call.
// ToolSceneManager() makes a virtual call before the call's arguments are read. Where the arguments are read first, the fetch is spelled out at the call instead.
// Both orders occur in the code.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"

inline SceneManager* ToolSceneManager()
{
	return EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
}
