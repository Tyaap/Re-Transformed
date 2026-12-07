#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlMemory/Common/SlMemory.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "SlCore/Common/SlDebug.h"

// The network log (sub_007F0000) collects text in a 2 MB buffer (its used-byte count) while it is
// open and has a file. A message that would not fit closes the log with
// "!!!" written instead; with streaming on each piece is also written to the file at
// once. When the file's write job reports the end (operation 2, result 4) the log is closed: the
// file goes, the buffer is freed and the log is off.
// The names are descriptive.
// A formatted network debug line: printed and added to the network log.

int g_NetworkLog_Streaming;                                                  // 0x00C4DE68
int g_NetworkLog_Open;                                                       // 0x00C4DE6C
SlFileHandle* g_NetworkLog_File;                                   // 0x00C4DE70
NetworkLogFileEvent g_NetworkLog_FileEvent;                        // 0x00B94E84 (the file's event handler)
char* g_NetworkLog_Buffer;                                                  // 0x00C4DE74
unsigned int g_NetworkLog_Used;                                              // 0x00C4DE78

namespace
{
	const unsigned int kBufferLimit = 0x1FFFFD;
}

void RaceNetDebugPrintf(const char* format, ...)
{
	char text[0x400];
	va_list arguments;
	va_start(arguments, format);
	vsprintf(text, format, arguments);
	SlDebugPrintfNoLevel(text);
	NetworkLog_Write(text);
}

void NetworkLog_Write(const char* text)
{
	if (g_NetworkLog_Open == 0 || g_NetworkLog_File == 0)
	{
		return;
	}
	unsigned int length = static_cast<unsigned int>(strlen(text));
	if (g_NetworkLog_Used + length > kBufferLimit)
	{
		g_NetworkLog_Open = 0;
		text = "!!!";
		length = 3;
	}
	char* const at = g_NetworkLog_Buffer + g_NetworkLog_Used;
	memcpy(at, text, length);
	g_NetworkLog_Used += length;
	if (g_NetworkLog_Streaming != 0)
	{
		g_NetworkLog_File->Write(at, length, 0, 0, 0);
	}
}

void NetworkLog_Close()
{
	if (g_NetworkLog_File != 0)
	{
		g_NetworkLog_File->Close(0, 0);
		g_NetworkLog_File = 0;
	}
	void* const buffer = g_NetworkLog_Buffer;
	if (buffer != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(buffer, 0);
		g_NetworkLog_Buffer = 0;
	}
	g_NetworkLog_Used = 0;
	g_NetworkLog_Open = 0;
}

void NetworkLogFileEvent::OnEvent(SlAsyncFileJob* job)
{
	if (job->GetOp() == SlAsyncFileJob::Op_Close && job->GetState() == SlAsyncFileJob::State_Done)
	{
		NetworkLog_Close();
	}
}
