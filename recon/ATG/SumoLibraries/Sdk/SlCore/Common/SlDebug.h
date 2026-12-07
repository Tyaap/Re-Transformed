#pragma once
#include <stddef.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlDebugListener.h"
#include "vector"

// Guessed: the names (the old file-local consts of SlDebug.cpp). The level of a debug line, the first argument of SlDebugPrintf; SlDebug_VPrintf prints the prefix of its low four bits.
enum SlDebugLevel
{
    SlDebugLevel_Info = 0,
    SlDebugLevel_Warning = 1,
    SlDebugLevel_Error = 2,
    SlDebugLevel_Fatal = 3,
    SlDebugLevel_NoLevel = 4,
};

// SlDebug.cpp: its free functions
void __cdecl SlDebug_InvalidParameter(const wchar_t* expression, const wchar_t* function, const wchar_t* file, unsigned int line, uintptr_t);  // 0x00605550
int SlIsInvalidSize(unsigned int size);                  // 0x006055A0
int SlDebugPrintfNoLevel(const char* format, ...);       // 0x00605820
void SlDebugPrintf(int level, const char* format, ...);  // 0x00605A10

class SlDebugListenerList
{
public:
    void Notify(unsigned int, const char*, const char*, int);  // 0x00606110
    ~SlDebugListenerList();  // 0x006061A0

    std::vector<SlDebugListener *> m_listeners; // +0x0
    SlMutex m_lock; // +0x10
};

class SlThreadCreationParams;

class SlThread
{
public:
    typedef void (*TweakCallback)(SlThreadCreationParams &params, const char *name);
    static TweakCallback ms_pTweakCallback[4]; // 0x00BC592C
    static void TweakParams(SlThreadCreationParams&);  // 0x00605A30
};
