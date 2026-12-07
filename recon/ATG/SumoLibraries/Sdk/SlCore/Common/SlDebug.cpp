#include "SlCore/Common/SlDebug.h"

#include "SlMemory/Common/SlMemory.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include <intrin.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlDebug.h"

typedef void (*SlDebugOutputFn)(const char* text, const char* prefix, int channel, int flags, unsigned int level);

void SlDebug_DefaultOutput(const char* text, const char* prefix, int channel, int direct, unsigned int level);
SlDebugOutputFn g_SlDebugOutput = SlDebug_DefaultOutput;                                     // 0x00B11E74
SlMutex g_SlDebugLock;                                      // 0x00BC5910
SlThread::TweakCallback SlThread::ms_pTweakCallback[4];                         // 0x00BC592C
static int g_nOldNumberOfTweaks = -1;                                    // 0x00B11E78 (-1 before the first thread)

SlDebugListenerList* SlDebug_GetListeners();

SlDebugListenerList g_SlDebugListeners;                                   // 0x00BC5950 (constructed at start-up)

void SlDebug_DefaultOutput(const char* text, const char* prefix, int channel, int direct, unsigned int level)
{
	if (static_cast<char>(direct) != 0)
	{
		fputs(text, stdout);
	}
	else
	{
		printf("%s", text);
	}
	OutputDebugStringA(text);
	SlDebug_GetListeners()->Notify(level, prefix, text, channel);
}

// the CRT's invalid parameter handler while a message is formatted: the report goes to the
// console and the debugger (the handler of the CRT documentation's example)
void __cdecl SlDebug_InvalidParameter(const wchar_t* expression, const wchar_t* function, const wchar_t* file, unsigned int line, uintptr_t)
{
	wprintf(L"Invalid parameter detected in function %s. File: %s Line: %d\n", function, file, line);
	wprintf(L"Expression: %s\n", expression);
	OutputDebugStringW(L"Invalid parameter detected in function ");
	OutputDebugStringW(function);
	OutputDebugStringW(L".\r\n");
}

// the size the fallback allocator refuses (-1)
int SlIsInvalidSize(unsigned int size)
{
	return size == 0xFFFFFFFF;
}

int SlDebug_IsInfoSuppressed()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->m_suppressInfo;
}

int SlDebug_IsWarningSuppressed()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->m_suppressWarnings;
}

int SlDebug_IsErrorSuppressed()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->m_suppressErrors;
}

// formats after the prefix already in the buffer (prefixLength characters), into the buffer when it
// fits, else into a heap copy; adds the terminator character when there is one and normalises the
// line ends when asked to. Returns the text (the buffer or the copy) and its length.
char* SlDebug_Format(char* buffer, unsigned int bufferSize, unsigned int prefixLength, char terminator, const char* format, va_list args, int* length)
{
	char* text = buffer;
	int written = -1;
	if (buffer != 0 && prefixLength + 2 < bufferSize)
	{
		buffer[bufferSize - 1] = 0;
		written = _vsnprintf(buffer + prefixLength, (bufferSize - prefixLength) - 2, format, args);
	}
	if (written < 0)
	{
		const int needed = _vscprintf(format, args);
		text = static_cast<char*>(malloc(prefixLength + 2 + needed));
		if (prefixLength != 0)
		{
			memcpy(text, buffer, prefixLength);
		}
		written = _vsnprintf(text + prefixLength, needed, format, args);
	}
	int end = written + static_cast<int>(prefixLength);
	if (terminator != 0)
	{
		text[end] = terminator;
		++end;
		text[end] = 0;
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	if (!g_pGlobalAllocator->m_normaliseNewlines)
	{
		*length = end;
		return text;
	}
	// "\r", "\r\n" and "\n\r" all become "\n"
	int out = 0;
	for (int in = 0; text[in] != 0; ++in, ++out)
	{
		const char c = text[in];
		if ((c == '\n' && text[in + 1] == '\r') || (c == '\r' && text[in + 1] == '\n'))
		{
			++in;
			text[out] = '\n';
		}
		else if (c == '\r')
		{
			text[out] = '\n';
		}
		else
		{
			text[out] = c;
		}
	}
	text[out] = 0;
	*length = out;
	return text;
}

int SlDebug_VPrintfNoLevel(int channel, const char* format, va_list args)
{
	char buffer[0x2000];
	int length;
	char* const text = SlDebug_Format(buffer, sizeof(buffer), 0, 0, format, args, &length);
	g_SlDebugOutput(text, 0, channel, 1, SlDebugLevel_NoLevel);
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	if (g_pGlobalAllocator->m_pDebugEcho != 0)
	{
		g_pGlobalAllocator->m_pDebugEcho(text);
	}
	if (text != buffer)
	{
		free(text);
	}
	return length;
}

int SlDebugPrintfNoLevel(const char* format, ...)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	if (g_pGlobalAllocator->m_debugOutputOff == 0 && g_pGlobalAllocator->m_debugPrintfNoLevelOff == 0)
	{
		va_list args;
		va_start(args, format);
		return SlDebug_VPrintfNoLevel(-1, format, args);
	}
	return 0;
}

// the length written, 0 when nothing is (0x006058A2, 0x006059E1)
int SlDebug_VPrintf(unsigned int level, int channel, const char* format, va_list args)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	if (g_pGlobalAllocator->m_debugOutputOff != 0)
	{
		return 0;
	}
	const unsigned int kind = level & 0xF;
	if (((g_pGlobalAllocator->m_debugLevelMask >> kind) & 1) == 0)
	{
		return 0;
	}
	const char* prefix = 0;
	switch (kind)
	{
	case SlDebugLevel_Info:
		if (SlDebug_IsInfoSuppressed() != 0)
		{
			return 0;
		}
		prefix = "-AI: ";
		break;
	case SlDebugLevel_Warning:
		if (SlDebug_IsWarningSuppressed() != 0)
		{
			return 0;
		}
		prefix = "-AW: ";
		break;
	case SlDebugLevel_Error:
		if (SlDebug_IsErrorSuppressed() != 0)
		{
			return 0;
		}
		prefix = "-AE: ";
		break;
	case SlDebugLevel_Fatal:
		prefix = "-AF: ";
		break;
	}
	g_SlDebugLock.Lock();
	const _invalid_parameter_handler previous = _set_invalid_parameter_handler(SlDebug_InvalidParameter);
	char buffer[0x10000];
	buffer[0] = '\0';
	if (prefix != 0)
	{
		strcpy(buffer, prefix);
	}
	int length;
	char* const text = SlDebug_Format(buffer, sizeof(buffer), static_cast<unsigned int>(strlen(buffer)), '\n', format, args, &length);
	g_SlDebugOutput(text, prefix, channel, 1, kind);
	if (text != buffer)
	{
		free(text);
	}
	_set_invalid_parameter_handler(previous);
	g_SlDebugLock.Unlock();
	return length;
}

void SlDebugPrintf(int level, const char* format, ...)
{
	va_list args;
	va_start(args, format);
	SlDebug_VPrintf(static_cast<unsigned int>(level), -1, format, args);
	va_end(args);
}

void SlThread::TweakParams(SlThreadCreationParams& params)
{
	const char* name = params.m_pName;
	if (name == 0)
	{
		name = "????";
		params.m_pName = name;
	}
	char shortName[64];
	int length = 0;
	for (char c = *name; c != 0 && c != '#' && length < 0x3F; c = *++name)
	{
		shortName[length++] = c;
	}
	shortName[length] = 0;
	int count = 0;
	for (int i = 0; i < 4; ++i)
	{
		if (ms_pTweakCallback[i] != 0)
		{
			++count;
			ms_pTweakCallback[i](params, shortName);
		}
	}
	if (count == 0)
	{
		g_nOldNumberOfTweaks = 0;
		return;
	}
	if (count != g_nOldNumberOfTweaks && g_nOldNumberOfTweaks != -1)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "Number of tweak functions has changed since last thread was created. Was a tweak function added too late to catch the first thread?");
	}
	g_nOldNumberOfTweaks = count;
}

SlDebugListenerList* SlDebug_GetListeners()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	GameAllocatorFunctions* const globals = g_pGlobalAllocator;
	SlDebugListenerList*& listeners = globals->m_pDebugListeners;
	if (listeners == 0)
	{
		listeners = &g_SlDebugListeners;
	}
	return listeners;
}

void SlDebugListenerList::Notify(unsigned int level, const char* prefix, const char* text, int channel)
{
	const SlMutexLock lock(m_lock);
	const std::vector<SlDebugListener*>::iterator end = m_listeners.end();
	for (std::vector<SlDebugListener*>::iterator listener = m_listeners.begin(); listener != end; ++listener)
	{
		(*listener)->Output(level, prefix, text, channel);
	}
}

// the list cleared under its lock; the lock and then the vector (+0) are destroyed as members
SlDebugListenerList::~SlDebugListenerList()
{
	const SlMutexLock lock(m_lock);
	m_listeners.clear();
}
