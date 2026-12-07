#pragma once
struct AkDeviceSettings;

class SlAudio_WwiseInitParams;

void SlAudio_Wwise_GetDeviceSettings_Platform(const SlAudio_WwiseInitParams* params, AkDeviceSettings* settings);  // 0x0059E490
bool SlAudio_Wwise_SetMemoryHooks_Platform(const SlAudio_WwiseInitParams* params);   // 0x0059E460
bool SlAudio_Wwise_InitSoundEngine_Platform(const SlAudio_WwiseInitParams* params);  // 0x0059E4B0
