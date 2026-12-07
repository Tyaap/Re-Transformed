#include "SlAudio_Wwise/PcDx9/SlAudio_Wwise_Platform.h"
#include "SlMemory/Common/SlMemory.h"

#include "SlAudio_WwiseInitParams_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

typedef void* (*AkAllocHookFn)(size_t size);
typedef void (*AkFreeHookFn)(void* memory);
typedef void* (*AkVirtualAllocHookFn)(void* address, size_t size, DWORD type, DWORD protect);
typedef void (*AkVirtualFreeHookFn)(void* address, size_t size, DWORD freeType);
AkAllocHookFn g_SlAudio_Wwise_AllocHook;                                         // 0x00BC4C14
AkFreeHookFn g_SlAudio_Wwise_FreeHook;                                           // 0x00BC4C18
AkVirtualAllocHookFn g_SlAudio_Wwise_VirtualAllocHook;                           // 0x00BC4C1C
AkVirtualFreeHookFn g_SlAudio_Wwise_VirtualFreeHook;                             // 0x00BC4C20

void* AK::AllocHook(size_t size)
{
	return g_SlAudio_Wwise_AllocHook(size);
}

void AK::FreeHook(void* memory)
{
	g_SlAudio_Wwise_FreeHook(memory);
}

void* AK::VirtualAllocHook(void* address, size_t size, DWORD type, DWORD protect)
{
	return g_SlAudio_Wwise_VirtualAllocHook(address, size, type, protect);
}

void AK::VirtualFreeHook(void* address, size_t size, DWORD freeType)
{
	g_SlAudio_Wwise_VirtualFreeHook(address, size, freeType);
}

SlAudio_WwiseInitParams_Platform::SlAudio_WwiseInitParams_Platform()
{
	AkDeviceSettings device;
	AK::StreamMgr::GetDefaultDeviceSettings(device);
	m_ioThreadPriority = device.threadProperties.nPriority;
	m_ioThreadAffinityMask = device.threadProperties.dwAffinityMask;
	m_ioThreadStackSize = device.threadProperties.uStackSize;
	AkPlatformInitSettings platform;
	AK::SoundEngine::GetDefaultPlatformInitSettings(platform);
	m_lEngineDefaultPoolRatioThreshold = platform.fLEngineDefaultPoolRatioThreshold;
	m_numRefillsInVoice = platform.uNumRefillsInVoice;
	m_lEngineDefaultPoolSize = platform.uLEngineDefaultPoolSize;
	m_audioQuality = platform.eAudioQuality;
	m_pAllocHook = 0;
	m_pFreeHook = 0;
	m_pVirtualAllocHook = 0;
	m_pVirtualFreeHook = 0;
	m_globalFocus = platform.bGlobalFocus;
}

bool SlAudio_Wwise_SetMemoryHooks_Platform(const SlAudio_WwiseInitParams* params)
{
	g_SlAudio_Wwise_AllocHook = params->m_pAllocHook;
	g_SlAudio_Wwise_FreeHook = params->m_pFreeHook;
	g_SlAudio_Wwise_VirtualAllocHook = params->m_pVirtualAllocHook;
	g_SlAudio_Wwise_VirtualFreeHook = params->m_pVirtualFreeHook;
	return true;
}

void SlAudio_Wwise_GetDeviceSettings_Platform(const SlAudio_WwiseInitParams* params, AkDeviceSettings* settings)
{
	settings->threadProperties.nPriority = params->m_ioThreadPriority;
	settings->threadProperties.dwAffinityMask = params->m_ioThreadAffinityMask;
	settings->threadProperties.uStackSize = params->m_ioThreadStackSize;
}

bool SlAudio_Wwise_InitSoundEngine_Platform(const SlAudio_WwiseInitParams* params)
{
	AkInitSettings init;
	SlAudio_Wwise_InitAkSettings(params, &init);
	AkPlatformInitSettings platform;
	AK::SoundEngine::GetDefaultPlatformInitSettings(platform);
	platform.fLEngineDefaultPoolRatioThreshold = params->m_lEngineDefaultPoolRatioThreshold;
	platform.uNumRefillsInVoice = params->m_numRefillsInVoice;
	platform.eAudioQuality = static_cast<AkSoundQuality>(params->m_audioQuality);
	platform.uLEngineDefaultPoolSize = params->m_lEngineDefaultPoolSize;
	platform.bGlobalFocus = params->m_globalFocus;
	return AK::SoundEngine::Init(&init, &platform) == AK_Success;
}
