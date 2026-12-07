#pragma once
// Hand-written. The Wwise SDK v2012.2 build 4419 headers (toolchains/sdk/wwise_v2012.2_4419/include,
// docs/ExternalSDKs.md): the game links Audiokinetic's Win32_vc100 Release libraries, so the types
// and functions it uses from Wwise come from the SDK's own headers. The generated headers of Wwise
// types (docs/WwiseSdkTypes.txt) include this file instead of declaring them.
// AK_OPTIMIZED: the Release libraries are the optimised (no communication / monitoring) build.
// WIN32: the platform define Wwise's AkPlatforms.h selects the Windows headers by (a project define
// in Audiokinetic's builds; this build does not set it globally).
#ifndef AK_OPTIMIZED
#define AK_OPTIMIZED
#endif
#ifndef WIN32
#define WIN32
#endif
// The Windows part of the SDK includes <windows.h>. Unless a file has included it already, it gets
// the lean version without the USER, GDI and service APIs, whose function-name macros (GetClassName,
// CreateService, ...) would rename engine members in every header included after this one.
#ifndef _WINDOWS_
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define NOUSER
#define NOGDI
#define NOSERVICE
#define NOMINMAX
#endif
#include <AK/SoundEngine/Common/AkTypes.h>
#include <AK/SoundEngine/Common/AkCommonDefs.h>
#include <AK/SoundEngine/Common/AkMemoryMgr.h>
#include <AK/SoundEngine/Common/AkModule.h>
#include <AK/SoundEngine/Common/IAkStreamMgr.h>
#include <AK/SoundEngine/Common/AkStreamMgrModule.h>
#include <AK/SoundEngine/Common/AkSoundEngine.h>
#include <AK/SoundEngine/Common/AkDynamicSequence.h>
#include <AK/SoundEngine/Common/AkDynamicDialogue.h>
#include <AK/SoundEngine/Common/AkQueryParameters.h>
#include <AK/SoundEngine/Common/IAkPlugin.h>
#include <AK/MusicEngine/Common/AkMusicEngine.h>
