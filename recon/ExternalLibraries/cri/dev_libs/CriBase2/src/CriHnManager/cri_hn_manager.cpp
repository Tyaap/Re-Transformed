// CRI: the handle manager (fixed-size handles allocated from a pool).
//
// Every name is a descriptive guess, as are the
// parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>

// the version banner, kept as data (no code reads it). Name Guessed
extern "C" const char g_criHn_BuildString[] = "\nCRI Handle Manager/PCx86 Ver.0.91.00 Build:Mar 12 2009 21:35:33\n\0Append: MSC1400\n"; // 0x00A5D410

extern "C"
{
	CriHnManager* g_criHn_Manager;                                  // 0x00CDC420
}

extern "C"
{
	// a free handle of the manager, cleared and counted
	void* crihnmanager_AllocHandle(CriHnManager* manager)
	{
		criCs_Enter(manager->m_cs);
		int index = 0;
		for (; index < manager->m_numHandles; ++index)
		{
			char* const used = &manager->m_used[index];
			if (*used == 0)
			{
				*used = 1;
				break;
			}
		}
		void* handle;
		if (index == manager->m_numHandles)
		{
			handle = 0;
		}
		else
		{
			handle = manager->m_handles + manager->m_handleSize * index;
			memset(handle, 0, manager->m_handleSize);
			++manager->m_numUsed;
			if (manager->m_peakUsed < manager->m_numUsed)
			{
				manager->m_peakUsed = manager->m_numUsed;
			}
		}
		criCs_Leave(manager->m_cs);
		return handle;
	}

	// a handle of the manager freed (cleared, its slot marked free)
	void crihnmanager_FreeHandle(CriHnManager* manager, void* handle)
	{
		criCs_Enter(manager->m_cs);
		const int index = static_cast<int>(static_cast<unsigned char*>(handle) - manager->m_handles) / static_cast<int>(manager->m_handleSize);
		char* const used = &manager->m_used[index];
		if (*used == 0)
		{
			criErr_Notify(0, "E2008081920:Handle has been freed twice.");
		}
		else
		{
			memset(handle, 0, manager->m_handleSize);
			*used = 0;
			--manager->m_numUsed;
		}
		criCs_Leave(manager->m_cs);
	}

	void* criHn_Alloc()
	{
		if (g_criHn_Manager == 0)
		{
			return 0;
		}
		return crihnmanager_AllocHandle(g_criHn_Manager);
	}

	void criHn_Free(void* handle)
	{
		if (g_criHn_Manager != 0)
		{
			crihnmanager_FreeHandle(g_criHn_Manager, handle);
		}
	}
}  // extern "C"
