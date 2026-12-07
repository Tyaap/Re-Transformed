// The name is descriptive.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

void criHeap_InitializeUserA(int* error);   // 0x008F8FE0
void criHeap_InitializeUserB(int* error);   // 0x008F8FFC
void criHeap_InitializeUserC(int* error);   // 0x008F9018

int g_criHeap_UsersInitCount;               // 0x00C57C28
int g_criHeap_UsersError;                  // 0x00C57C2C the error of the movie player's criHeap_InitializeUsers call (0, or -1)
int g_criHeap_UserCountA;                   // 0x00C57EBC
int g_criHeap_UserCountB;                   // 0x00C57EC0
int g_criHeap_UserCountC;                   // 0x00C57EC4

// the first call initializes the three CRI heap users (C, B, then A), stopping at the first that
// fails; the error is cleared, or -1 when a user failed
void criHeap_InitializeUsers(int* error)
{
	*error = 0;
	if (++g_criHeap_UsersInitCount == 1)
	{
		int userError;
		criHeap_InitializeUserC(&userError);
		if (userError == 0)
		{
			criHeap_InitializeUserB(&userError);
			if (userError == 0)
			{
				criHeap_InitializeUserA(&userError);
				if (userError == 0)
				{
					return;
				}
			}
		}
		*error = -1;
	}
}

// three users of the CRI heap: the first of each initializes it (the error cleared)
void criHeap_InitializeUserA(int* error)
{
	*error = 0;
	if (++g_criHeap_UserCountA == 1)
	{
		criheap_initialize();
	}
}

void criHeap_InitializeUserB(int* error)
{
	*error = 0;
	if (++g_criHeap_UserCountB == 1)
	{
		criheap_initialize();
	}
}

void criHeap_InitializeUserC(int* error)
{
	*error = 0;
	if (++g_criHeap_UserCountC == 1)
	{
		criheap_initialize();
	}
}
