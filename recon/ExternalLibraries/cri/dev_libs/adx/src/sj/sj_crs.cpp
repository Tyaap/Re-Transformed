// Parameter lists are descriptive guesses.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <windows.h>
extern "C"
{
	CRITICAL_SECTION* g_sjcrs_Lock;                                             // 0x00DFD3B8
}

extern "C"
{
	void SJCRS_Lock()
	{
		if (CRICRS_Enter(g_sjcrs_Lock) < 0)
		{
			CRIERR_CallErr("E2006022403 : The function has been executed before initialization (or after finalization).");
		}
	}

	void SJCRS_Unlock()
	{
		if (CRICRS_Leave(g_sjcrs_Lock) < 0)
		{
			CRIERR_CallErr("E2006022404 : The function has been executed before initialization (or after finalization).");
		}
	}

	// a chunk split at the length given (the rest empty when it is shorter)
	void SJ_SplitChunk(const SJCK* chunk, int len, SJCK* first, SJCK* rest)
	{
		first->data = chunk->data;
		first->len = chunk->len;
		rest->len = first->len;
		if (len < first->len)
		{
			first->len = len;
		}
		rest->len -= first->len;
		if (rest->len == 0)
		{
			rest->data = 0;
			return;
		}
		rest->data = first->data + first->len;
	}
}  // extern "C"

extern "C"
{
	int g_sjcrs_InitCount;                                          // 0x00DFD3C4
	unsigned int g_sjcrs_Owner;                                     // 0x00DFD3BC
	unsigned char g_sjcrs_LockWork[0x1C];                           // 0x00DFD39C
}

extern "C"
{
	// the stream joints' lock: the first init creates it
	void SJCRS_Init()
	{
		++g_sjcrs_InitCount;
		if (g_sjcrs_InitCount == 1)
		{
			g_sjcrs_Owner = 0;
			g_sjcrs_Lock = CRICRS_Create(g_sjcrs_LockWork, 0x1C);
			if (g_sjcrs_Lock == 0)
			{
				CRIERR_CallErr("E2006101804 : Failed to create critical section.");
			}
		}
	}

	// the last finish destroys it
	void SJCRS_Finish()
	{
		--g_sjcrs_InitCount;
		if (g_sjcrs_InitCount == 0)
		{
			g_sjcrs_Owner = 0;
			if (g_sjcrs_Lock != 0)
			{
				CRICRS_Destroy(g_sjcrs_Lock);
				g_sjcrs_Lock = 0;
			}
		}
	}
}
