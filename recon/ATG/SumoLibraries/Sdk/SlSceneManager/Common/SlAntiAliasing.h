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
	kSlAntiAliasing_Count
};

class SlAntiAliasing
{
public:
	static unsigned int s_mode;          // SlAntiAliasingMode
	static unsigned int s_statUsed;      // the mode the last picture was drawn with (what a failure fell back to)
	static unsigned int s_statWidth;     // that picture's size before it
	static unsigned int s_statHeight;

	// the picture stretched or averaged into the output's viewport; false when it can't be (hdr: a floating point
	// picture, SlHdr.h, its colours averaged as they are)
	static bool Copy(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& output, const SlViewport& viewport,
		bool hdr = false);
	// CMAA or SMAA (or for an HDR screen FXAA) over the picture into the output's viewport; false when the mode is neither, or can't be made
	// (hdr: the edges of the picture, which has no more than white, blended in this one)
	static bool Apply(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& depth,
		const SlResPtr<SlTexture>& normals, const SlResPtr<SlTexture>& output, const SlViewport& viewport, const SlResPtr<SlTexture>* hdr = 0);
	// the mode a picture was drawn with, for the test log
	static void SetUsed(const SlResPtr<SlTexture>& picture, unsigned int mode);
	// the work targets go (the device lost, or the targets' sizes changing)
	static void ReleaseRenderTargetsForResize();
};
