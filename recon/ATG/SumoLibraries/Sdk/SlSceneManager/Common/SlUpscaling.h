#pragma once
// Not in the original game: the scene drawn smaller than the screen (or its size) and made the screen's size from
// several frames, each drawn with the camera moved by a part of a pixel.
#include "SlResPtr.h"
#include "SlRender/Common/SlTexture.h"

class SlRenderContext;
struct SlMotionPicture;
namespace SlSimdMath { class SlMatrix4; }

// how much smaller the scene is drawn, each way
enum SlUpscalingMode
{
	kSlUpscaling_Off,
	kSlUpscaling_Native,            // the screen's size: only the anti-aliasing
	kSlUpscaling_Quality,           // 1.5 times smaller
	kSlUpscaling_Balanced,          // 1.7
	kSlUpscaling_Performance,       // 2
	kSlUpscaling_UltraPerformance,  // 3
	kSlUpscaling_Count
};

class SlUpscaling
{
public:
	static unsigned int s_mode;        // SlUpscalingMode
	// the view being drawn, between BeginView and EndView:
	static bool s_active;
	static float s_jitterX;            // how far its picture is moved, in half pictures to the right and up
	static float s_jitterY;
	static unsigned int s_mipBias;     // a float's bits: sharper textures than its size alone would take
	// the last view drawn, for the test log
	static unsigned int s_statWidth;
	static unsigned int s_statHeight;
	static unsigned int s_statOutputWidth;
	static unsigned int s_statOutputHeight;
	static unsigned int s_statPhases;  // the frames until the jitter repeats
	static unsigned int s_statFsr;     // the views FSR made, since the start
	static unsigned int s_statCuts;    // and those made from nothing earlier

	// a screen view's size made the scene's; false (and left alone) without upscaling
	static bool GetSceneSize(unsigned int& width, unsigned int& height);
	// outputWidth: the size the view ends up, 0 for one not upscaled
	static void BeginView(unsigned int width, unsigned int height, unsigned int outputWidth, unsigned int outputHeight);
	static void EndView();
	// a perspective projection moved by the view's jitter
	static void Jitter(SlSimdMath::SlMatrix4& projection);
	// the view being drawn is made from several frames, so where its pixels were is needed
	static bool NeedsMotion();
	// the scene made the output's size: by FSR when it can be used and there is a motion (0 without), else stretched
	static void Upscale(SlRenderContext& context, const SlResPtr<SlTexture>& scene, const SlMotionPicture* motion, const SlResPtr<SlTexture>& output);
	static void ReleaseTargets();
};
