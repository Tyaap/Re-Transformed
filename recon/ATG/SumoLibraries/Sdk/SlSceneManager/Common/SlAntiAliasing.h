#pragma once
// Not in the original game: the anti-aliasing modes past its FXAA (the antialias setting), drawn over the tone mapped
// picture in place of the FXAA pass (SlSceneTonalBloomColourGradingTask::Process).
#include "SlResPtr.h"
#include "SlRender/Common/SlTexture.h"

class SlRenderContext;
class SlViewport;

// the values of the antialias setting, roughly from the worst picture to the best
enum SlAntiAliasingMode
{
	kSlAntiAliasing_Off,
	kSlAntiAliasing_FXAA,         // the original's, as its levels set it
	kSlAntiAliasing_FXAASharp,    // the same program with its narrowest samples and sharpest edges
	kSlAntiAliasing_CMAA,         // conservative morphological anti-aliasing
	kSlAntiAliasing_SMAA,         // subpixel morphological anti-aliasing (SMAA 1x), its edges guided by the depth and normals
	kSlAntiAliasing_Supersample,  // the scene drawn at twice the width and height (SeWindowNode), averaged down
	kSlAntiAliasing_Count
};

class SlAntiAliasing
{
public:
	static unsigned int s_mode;          // SlAntiAliasingMode
	static unsigned int s_statUsed;      // the mode the last picture was drawn with (what a failure fell back to)
	static unsigned int s_statWidth;     // that picture's size before it
	static unsigned int s_statHeight;

	// how many times wider and higher than the screen the scene is drawn: 1, or 2 supersampled. The target's size is the
	// whole screen's, shared by the views of a split screen. 1 as well when the device or its memory can't hold it
	static unsigned int GetSceneScale(SlRenderContext& context, unsigned int targetWidth, unsigned int targetHeight);
	// the picture stretched or averaged into the output's viewport; false when it can't be
	static bool Copy(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& output, const SlViewport& viewport);
	// the supersampled picture averaged down likewise
	static bool Downsample(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& output, const SlViewport& viewport);
	// CMAA or SMAA over the picture into the output's viewport; false when the mode is neither, or can't be made
	static bool Apply(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& depth,
		const SlResPtr<SlTexture>& normals, const SlResPtr<SlTexture>& output, const SlViewport& viewport);
	// the mode a picture was drawn with, for the test log
	static void SetUsed(const SlResPtr<SlTexture>& picture, unsigned int mode);
	// the work targets go (the device lost, or the targets' sizes changing)
	static void ReleaseTargets();
};
