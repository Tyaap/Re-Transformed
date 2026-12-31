#pragma once
// SumoPlatform::GetInstance: the platform layer is a singleton made on first use. Files that reach the platform include
// this.
#include "SumoPlatform.h"
#include "SlMemory/Common/SlMemory.h"

inline SumoPlatform* SumoPlatform::GetInstance()
{
	if (ms_pSingletonObj == 0)
	{
		ms_pSingletonObj = new SumoPlatform();
	}
	return ms_pSingletonObj;
}
