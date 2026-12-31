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
	static void CreateRenderTargets(SlRenderContext& context, unsigned int count, SlSceneTaskHelper::TextureCreationParams* requests,
		SlResPtr<SlTexture>* textures, unsigned int);  // 0x0064E110
	// a render target texture of that size and format
	static SlResPtr<SlTexture> CreateRenderTarget(SlRenderContext& context, unsigned int width, unsigned int height,
		SlTextureFormat format, unsigned int unknown, unsigned int shared)  // 0x0062B750
	{
		return SlTexture_CreateRenderTarget(context, width, height, format, unknown, shared);
	}
	static SlResPtr<SlPrimitive> CreateQuadPrim(SlRenderContext& context);  // 0x0064E2D0
};

// A full-screen quad for a scene task. Placement guessed.
inline SlResPtr<SlPrimitive> CreateScreenQuad(SlRenderContext& context)
{
	return SlSceneTaskHelper_Platform::CreateQuadPrim(context);
}
