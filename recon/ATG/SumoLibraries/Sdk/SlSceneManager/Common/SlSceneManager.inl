#pragma once
// The scene manager's light counts: header functions.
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

// the type 1 lights, none while global illumination takes over
inline unsigned int SlSceneManager::GetType1LightCount() const
{
	if (g_SlScene_GiState != 0)
	{
		return 0;
	}
	return m_type1LightCount;
}
