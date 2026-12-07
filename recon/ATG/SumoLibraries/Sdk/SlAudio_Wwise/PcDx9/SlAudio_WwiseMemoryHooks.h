#pragma once
// Hand-written: the memory hooks the game's audio init parameters carry (SlAudio_WwiseInitParams
// +0x14 .. +0x20). SlAudio_Wwise_SetMemoryHooks_Platform copies them to the globals the Wwise
// AK::AllocHook / FreeHook / VirtualAllocHook / VirtualFreeHook entry points call; the signatures
// are those entry points'. The names are assumed.
#include <stddef.h>

typedef void* (*SlAudio_WwiseAllocHookFn)(size_t size);
typedef void (*SlAudio_WwiseFreeHookFn)(void* memory);
typedef void* (*SlAudio_WwiseVirtualAllocHookFn)(void* address, size_t size, unsigned long type, unsigned long protect);
typedef void (*SlAudio_WwiseVirtualFreeHookFn)(void* address, size_t size, unsigned long freeType);
