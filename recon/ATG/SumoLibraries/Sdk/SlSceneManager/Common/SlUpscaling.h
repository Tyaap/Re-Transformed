#pragma once
// Not in the original game: the size the scene is drawn at, and an upscaler making the screen's size from several smaller
// frames, each drawn with the camera moved by a part of a pixel.
#include "ExternalLibraries/dxvk/SlUpscaler.h"
#include "SlResPtr.h"
#include "SlRender/Common/SlTexture.h"

class SlRenderContext;
struct SlMotionPicture;
namespace SlSimdMath { class SlMatrix4; }

class SlUpscaling
{
public:
	enum { kLeastScale = 33, kFullScale = 100, kMostScale = 200 };
	static unsigned int s_upscaler;    // SlUpscaler
	static unsigned int s_scale;       // the scene's width and height in percent of the view's (the renderscale setting)
	// the view being drawn, between BeginView and EndView:
	static bool s_active;
	static float s_jitterX;            // how far its picture is moved, in half pictures to the right and up
	static float s_jitterY;
	static unsigned int s_mipBias;     // a float's bits: sharper textures than its size alone would take
	// the last screen view, for the test log
	static unsigned int s_statWidth;
	static unsigned int s_statHeight;
	static unsigned int s_statOutputWidth;
	static unsigned int s_statOutputHeight;
	static unsigned int s_statPhases;  // the frames until the jitter repeats, 0 without an upscaler
	static unsigned int s_statUpscaled;  // the views the upscaler made, since the start
	static unsigned int s_statCuts;    // and those made from nothing earlier

	// whether the upscaler asked for can be used: it then takes the anti-aliasing's place
	static bool IsUsed();
	// a screen view's size made the scene's. With an upscaler, 33 percent is a full third (none of them takes less) and 100
	// the most. The target's size is the whole screen's, shared by the views of a split screen: above 100 percent the scale
	// is reduced to what the device and its memory can hold of it
	static void GetSceneSize(SlRenderContext& context, unsigned int targetWidth, unsigned int targetHeight, unsigned int& width, unsigned int& height);
	// outputWidth: the size the view ends up, 0 for one not upscaled
	static void BeginView(unsigned int width, unsigned int height, unsigned int outputWidth, unsigned int outputHeight);
	static void EndView();
	// a perspective projection moved by the view's jitter
	static void Jitter(SlSimdMath::SlMatrix4& projection);
	// the view being drawn is made from several frames, so where its pixels were is needed
	static bool NeedsMotion();
	// the scene made the output's size: by the upscaler when it can be used and there is a motion (0 without), else stretched
	static void Upscale(SlRenderContext& context, const SlResPtr<SlTexture>& scene, const SlMotionPicture* motion, const SlResPtr<SlTexture>& output);
	static void OnDeviceLost();
	static void ReleaseRenderTargetsForResize();
};
