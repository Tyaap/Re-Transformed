#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;
class SlMaterialBinding;
class SlSamplerWords;
class SlShader;
class SlTexture;

void SlRenderContext_SetupSamplerTables(SlRenderContext* context);  // 0x004494A0

// Not in the original: <graphics><texturefilter>, the anisotropic filtering a detail texture (SlTexture_IsDetailImage) gets
// when its sampler filters linearly (0, the original: as each material asks; else at least this level). Set before the
// device is made; SlRenderContext_SetupSamplerTables limits it to what the device can do.
extern unsigned int g_SlMaterialRegistration_Platform_anisotropySetting;
void __stdcall SlMaterialBinding_PlatformRegister(SlMaterialBinding* binding, SlRenderContext* context);  // 0x00447040
void SlMaterialBinding_PlatformUnregister(SlMaterialBinding* binding);  // 0x00446FE0
void SlShader_PlatformRegister(SlRenderContext* context, SlShader* shader);  // 0x00449F20
void SlShader_PlatformUnregister(SlShader* shader);  // 0x00449FF0
void SlRenderContext_ApplySampler(SlRenderContext& context, int stage, const SlSamplerWords* words, const SlResPtr<SlTexture>& texture);  // 0x004496E0
