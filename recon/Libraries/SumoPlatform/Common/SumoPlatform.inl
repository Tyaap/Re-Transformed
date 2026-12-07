#pragma once
// Hand-written. SumoPlatform::GetInstance (the original's copy at 022C7C20; PC
// out-of-line copy 0x004173C0): the platform layer is a singleton made on first use (0x32C bytes
// from the global allocator). Callers in other files inline it, so it is defined in the header;
// files that reach the platform include this.
#include "SumoPlatform.h"
#include "SlMemory/Common/SlMemory.h"

extern SumoPlatform* g_SumoPlatform_Instance;                             // 0x00E9A968  (SumoPlatform's instance)

inline SumoPlatform* SumoPlatform::GetInstance()
{
	if (g_SumoPlatform_Instance == 0)
	{
		g_SumoPlatform_Instance = new SumoPlatform();
	}
	return g_SumoPlatform_Instance;
}
