#pragma once
// SumoPlatform::GetInstance: the platform layer is a singleton made on first use. Files that reach the platform include
// this.
#include "SumoPlatform.h"
#include "SlMemory/Common/SlMemory.h"

extern SumoPlatform* g_SumoPlatform_Instance;  // 0x00E9A968  (SumoPlatform's instance)

inline SumoPlatform* SumoPlatform::GetInstance()
{
	if (g_SumoPlatform_Instance == 0)
	{
		g_SumoPlatform_Instance = new SumoPlatform();
	}
	return g_SumoPlatform_Instance;
}
