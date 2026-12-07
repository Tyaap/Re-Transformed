#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneTaskHelper.h"
#include "SlTextureFormat.h"
#include "SlRender/Common/SlPrimitive.h"

class SlRenderContext;
class SlTexture;

// SlSceneTaskHelper_Platform.cpp
SlResPtr<SlTexture> SlTexture_CreateRenderTarget(SlRenderContext& context, unsigned int width, unsigned int height, SlTextureFormat format,
    unsigned int, unsigned int shared);

class SlSceneTaskHelper_Platform
{
public:
    static void CreateRenderTargets(SlRenderContext &, unsigned int, SlSceneTaskHelper::TextureCreationParams *, SlResPtr<SlTexture> *, unsigned int);
    // a render target texture of that size and format
    static SlResPtr<SlTexture> CreateRenderTarget(SlRenderContext& context, unsigned int width, unsigned int height,
        SlTextureFormat format, unsigned int unknown, unsigned int shared)  // 0x0062B750 [scored]
    {
        return SlTexture_CreateRenderTarget(context, width, height, format, unknown, shared);
    }
    // CreateRenderTargets(SlRenderContext&, unsigned int, SlSceneTaskHelper::TextureCreationParams*, SlResPtr<SlTexture>*, unsigned int) static;  // 0x0064E110
    static SlResPtr<SlPrimitive> CreateQuadPrim(SlRenderContext&);  // 0x0064E2D0
};

// A full-screen quad for a scene task. Header inline: one out-of-line copy (0x0063CBA0) emitted with
// SlSceneGBufferTask; the Wii U inlines it. Placement Guessed.
inline SlResPtr<SlPrimitive > CreateScreenQuad(SlRenderContext& context)
{
	return SlSceneTaskHelper_Platform::CreateQuadPrim(context);
}
