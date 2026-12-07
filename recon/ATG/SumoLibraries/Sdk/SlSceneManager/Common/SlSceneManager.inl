#pragma once
// Hand-written. The scene manager's light counts: header functions; out of line on
// the PC at 0x004615B0 (with its first user WaterSceneTaskHD.cpp) and 0x00637240 (with
// SlSceneForwardRenderTask.cpp).
#include "SlSceneManager.h"

// the lights the scene passes use, none while global illumination takes over
inline unsigned int SlSceneManager::GetLightCount() const
{
	if (g_SlScene_GiState != 0)
	{
		return 0;
	}
	return m_lightCount;
}

// the type 1 lights (+0x50), none while global illumination takes over
inline unsigned int SlSceneManager::GetType1LightCount() const
{
	if (g_SlScene_GiState != 0)
	{
		return 0;
	}
	return m_type1LightCount;
}
