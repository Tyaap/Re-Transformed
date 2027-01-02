
#include "SlSceneManager/Common/SlSceneCopyRenderTargetTask.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlSceneManager/Common/SlSceneFogTask.h"
#include "SlSceneManager/Common/SlSceneGBufferTask.h"
#include "SlSceneManager/Common/SlScenePSSMMaskTask.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlSceneManager/Common/SlScenePassThroughTask.h"
#include "SlSceneManager/Common/SlSceneSSAOFogTask.h"
#include "SlSceneManager/Common/SlSceneSSAOTask.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlSceneManager/Common/SlSceneUnlitModelsTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SeWindowNodePlatform.h"
#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlSceneDOFTask.h"
#include "SlSceneManager/Common/SlSceneForwardRenderTask.h"
#include "SlModel/Common/SlPvsData.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlModel/Common/SlPvsTypes.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlSceneManager/Common/SlSceneCamera.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRuntimePrim/Common/SlRuntimePrim.inl"
#include "SlRender/Common/SlRenderTarget.h"
#include "SeWindowCallbackData.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/PcDx9/SeApp_Platform.h"
#include "SeLight.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRuntimePrim/Common/SlRuntimePrim_RenderTasks.h"
#include "SeWindowLetterboxWindowTask.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRuntimePrim/Common/SlRuntimePrim.h"
#include "SeRender/PcDx9/SeWindow_Platform.h"
#include "SeWindow.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"

// The visibility volume the window's camera is in, handed to the render context (its viewport):
// the volume holding the position when there is one. Out of every volume, the last one is kept
// while the position stays near it: the volume's box (its inverse transform taken back to a frame,
// that frame squared up and inverted again) grown to twice its size plus 10 on each axis.
void SeWindowNode::UpdatePvsVolume(SlRenderContext& context, const SlSimdMath::SlVector4& position)
{
	using namespace SlSimdMath;
	const SlPvsData* const pvs = SlModelLibrary::m_pActivePvs;
	// (not in the original: a volume of the track before, kept by the main window, is dropped; the next track may have fewer)
	if (pvs == 0 || m_pvsVolume >= static_cast<int>(pvs->m_volumeCount))
	{
		m_pvsVolume = -1;
	}
	if (m_usePvs != 0 && pvs != 0)
	{
		const int volume = pvs->GetPvsVolume(position);
		if (volume != -1)
		{
			m_pvsVolume = volume;
		}
		else if (m_pvsVolume != -1)
		{
			const SlMatrix4& toBox = pvs->m_pVolumeTransforms[m_pvsVolume];
			const SlVec r0(toBox.row[0]);
			const SlVec r1(toBox.row[1]);
			const SlVec r2(toBox.row[2]);
			const SlVec sizeX = InvLength(Dot3(r0, r0));
			const SlVec sizeY = InvLength(Dot3(r1, r1));
			const SlVec sizeZ = InvLength(Dot3(r2, r2));
			SlMatrix4R box;
			// the inverse of the 3x3 part and position (the rows' cofactors over the determinant), the w lanes 0 and 1
			const SlVec box0 = Cross3(r1, r2);
			const SlVec box1 = Cross3(r2, r0);
			const SlVec box2 = Cross3(r0, r1);
			const SlVec boxPosition = SlVec(toBox.row[3]);
			const SlVec boxInv = Recip(SplatX(Dot3(box0, r0)));
			__m128 boxT0 = box0.m, boxT1 = box1.m, boxT2 = box2.m, boxT3 = boxPosition.m;
			_MM_TRANSPOSE4_PS(boxT0, boxT1, boxT2, boxT3);
			(boxInv * SlVec(boxT0)).Store(box.row[0]);
			box.row[0].w = 0.0f;
			(SlVec(boxT1) * boxInv).Store(box.row[1]);
			box.row[1].w = 0.0f;
			(SlVec(boxT2) * boxInv).Store(box.row[2]);
			box.row[2].w = 0.0f;
			Xor((SplatX(boxPosition) * SlVec(boxT0) + SplatY(boxPosition) * SlVec(boxT1) + SplatZ(boxPosition) * SlVec(boxT2)) * boxInv, SignMask()).Store(box.row[3]);
			box.row[3].w = 1.0f;
			const SlVec x = Normalise3(SlVec(box.row[0]));
			const SlVec y = Normalise3(SlVec(box.row[1]));
			const SlVec z = Cross3(x, y);
			const SlVec u = Cross3(z, x);
			SlMatrix4R toFrame;
			// the inverse of the 3x3 part and position (the rows' cofactors over the determinant), the w lanes 0 and 1
			const SlVec frame0 = Cross3(u, z);
			const SlVec frame1 = Cross3(z, x);
			const SlVec frame2 = Cross3(x, u);
			const SlVec framePosition = SlVec(box.row[3]);
			const SlVec frameInv = Recip(SplatX(Dot3(frame0, x)));
			__m128 frameT0 = frame0.m, frameT1 = frame1.m, frameT2 = frame2.m, frameT3 = framePosition.m;
			_MM_TRANSPOSE4_PS(frameT0, frameT1, frameT2, frameT3);
			(frameInv * SlVec(frameT0)).Store(toFrame.row[0]);
			toFrame.row[0].w = 0.0f;
			(SlVec(frameT1) * frameInv).Store(toFrame.row[1]);
			toFrame.row[1].w = 0.0f;
			(SlVec(frameT2) * frameInv).Store(toFrame.row[2]);
			toFrame.row[2].w = 0.0f;
			Xor((SplatX(framePosition) * SlVec(frameT0) + SplatY(framePosition) * SlVec(frameT1) + SplatZ(framePosition) * SlVec(frameT2)) *
				frameInv, SignMask()).Store(toFrame.row[3]);
			toFrame.row[3].w = 1.0f;
			const SlVec two(_mm_set_ss(2.0f));
			const SlVec ten(_mm_set_ss(10.0f));
			const SlVec limit = Make4(sizeX * two + ten, sizeY * two + ten, sizeZ * two + ten, SlVec(_mm_set_ss(0.0f)));
			const SlVec p(position);
			const SlVec local = SplatX(p) * SlVec(toFrame.row[0]) + SplatY(p) * SlVec(toFrame.row[1])
				+ (SplatZ(p) * SlVec(toFrame.row[2]) + SlVec(toFrame.row[3]));
			if ((_mm_movemask_ps(_mm_cmplt_ps(limit.m, Abs(local).m)) & 7) != 0)
			{
				m_pvsVolume = -1;
			}
		}
	}
	context.m_pvsVolume = m_pvsVolume;
}

// The window's colour and depth copies (targets 3 to 9) emptied, then the tasks' targets: the
// screen pass's last task is an unlit models task and its flare-before task a pass-through task;
// the PSSM mask task is optional.
void SeWindowNode::ReleaseDeferredTaskTargets(SlRenderContext&)
{
	m_targets[3] = SlResPtr<SlTexture>();
	m_targets[5] = SlResPtr<SlTexture>();
	m_targets[6] = SlResPtr<SlTexture>();
	m_targets[7] = SlResPtr<SlTexture>();
	m_targets[9] = SlResPtr<SlTexture>();
	m_targets[8] = SlResPtr<SlTexture>();
	m_targets[4] = SlResPtr<SlTexture>();
	m_gBufferTask->ReleaseRenderTargetsForResize();
	m_deferredShadingTask->ReleaseRenderTargetsForResize();
	m_deferredGiTask->ReleaseRenderTargetsForResize();
	m_copyToColourTask->ReleaseRenderTargetsForResize();
	m_unlitModelsTask->ReleaseRenderTargetsForResize();
	m_fogTask->ReleaseRenderTargetsForResize();
	static_cast<SlSceneForwardRenderTask*>(m_screenLastTask.Get())->ReleaseRenderTargetsForResize();
	if (m_pssmMaskTask.Get() != 0)
	{
		m_pssmMaskTask->ReleaseRenderTargetsForResize();
	}
	static_cast<SlScenePassThroughTask*>(m_screenFlareBeforeTask.Get())->ReleaseRenderTargetsForResize();
	m_screenToneMappingTask->ReleaseRenderTargetsForResize();
	m_colourToCopyTask->ReleaseRenderTargetsForResize();
	m_ssaoTask->ReleaseRenderTargetsForResize();
	m_ssaoFogTask->ReleaseRenderTargetsForResize();
}

void SeWindowNode::SetDeferredTaskTargets(SlRenderContext& context, SlResPtr<SlTexture> colour,
	SlResPtr<SlTexture> gBuffer0, SlResPtr<SlTexture> gBuffer1,
	SlResPtr<SlTexture> gBuffer2, SlResPtr<SlTexture> gBuffer3,
	SlResPtr<SlTexture> shadowMask, SlResPtr<SlTexture> copy,
	SlResPtr<SlTexture> gi, SlResPtr<SlTexture> depth,
	SlResPtr<SlTexture> output)
{
	m_gBufferTask->SetTargets(context, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth);
	m_deferredShadingTask->SetTargets(context, SeWindowManager::ms_pSceneManager, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth, colour, shadowMask);
	m_deferredGiTask->SetTargets(context, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth, colour, shadowMask, gi);
	m_copyToColourTask->SetTargets(context, copy, colour);
	m_unlitModelsTask->SetTargets(context, copy, depth);
	m_fogTask->SetTargets(context, gBuffer0, depth, colour, copy);
	if (m_bHasDOF && m_dofTask.Get() != 0)
	{
		static_cast<SlSceneDOFTask*>(m_dofTask.Get())->SetTargets(context, colour, depth, colour);
	}
	SlSceneForwardRenderTask* const last = static_cast<SlSceneForwardRenderTask*>(m_screenLastTask.Get());
	last->m_sampler6Texture = copy;
	last->SetTargets(context, colour, depth);
	if (m_pssmMaskTask.Get() != 0)
	{
		m_pssmMaskTask->SetTargets(context, shadowMask, depth, gBuffer3);
		m_pssmMaskTask->m_normals = gBuffer2;  // not in the original
	}
	static_cast<SlScenePassThroughTask*>(m_screenFlareBeforeTask.Get())->SetTargets(context, colour, output);
	m_screenToneMappingTask->SetTargets(context, colour, depth, SlResPtr<SlTexture>(), output, gBuffer2);
	m_colourToCopyTask->SetTargets(context, colour, copy);
	m_ssaoTask->SetTargets(context, colour, SlRenderer_IsDeferredShading() != 0 ? depth : gBuffer3, gBuffer2, gBuffer0, copy);
	m_ssaoFogTask->SetTargets(context, gBuffer0, gBuffer2);
}

// The deferred renderer's per-frame target upkeep (windows with flag 0x2000): the tasks are made
// on first use. The window rectangle scaled to the window target gives the flare-before and tone
// mapping tasks' viewport; the targets get the rectangle's size at that scale (times the window's
// target scale, rounded up to 32, when it scales its targets). When the G-buffer task's viewport no
// longer has that size the deferred targets are remade: the colour (3) and its copy (4), the four
// G-buffer targets (5 to 7 and 9; 9 stays empty when the renderer flag is set), the shadow mask (8)
// and the depth (1: the default depth target when it has the size, else a new one in its format),
// and handed to the tasks. Then target 2 is the window target, the G-buffer task clears (colour
// and depth for flag 1 or 0x40000, stencil bits from flags 2 and 4) to the background colour
// (each channel c / (c + 0.5), alpha kept), every scene task draws at the origin in the target
// size, the flare-before task blends when the background is translucent, the two screen tasks
// render to the window's first target face and the shadow task gathers the screen layers.
void SeWindowNode::UpdateDeferredRenderTasks(SlRenderContext& context)
{
	if (!m_bRenderDeferred)
	{
		return;
	}
	if (m_pTaskList == 0)
	{
		CreateDeferredRenderTasks(context);
	}

	const SlResPtr<SlTexture> target = GetTargetTexture(context);
	float scaleX = static_cast<float>(target->m_width) / SeWindowManager::ms_vcDimensions[0];
	float scaleY = static_cast<float>(target->m_height) / SeWindowManager::ms_vcDimensions[1];
	const unsigned int screenX = static_cast<unsigned int>(m_rect.m_left * scaleX);
	const unsigned int screenY = static_cast<unsigned int>(m_rect.m_top * scaleY);
	const unsigned int screenW = static_cast<unsigned int>(m_rect.m_width * scaleX);
	const unsigned int screenH = static_cast<unsigned int>(m_rect.m_height * scaleY);
	if (m_settings.m_scaleTargets != 0)
	{
		scaleX *= m_settings.m_targetScaleX;
		scaleY *= m_settings.m_targetScaleY;
	}
	unsigned int width = static_cast<unsigned int>(m_rect.m_width * scaleX);
	unsigned int height = static_cast<unsigned int>(m_rect.m_height * scaleY);
	if (m_settings.m_scaleTargets != 0)
	{
		width = (width + 0x1F) & ~0x1Fu;
		height = (height + 0x1F) & ~0x1Fu;
	}
	const unsigned int viewWidth = width;  // not in the original, to the test
	const unsigned int viewHeight = height;
	const SlSceneSize sceneSize = GetSceneSize(context, target, width, height);
	m_gBufferTask->m_outputWidth = sceneSize == kSlSceneSize_Upscaled ? viewWidth : 0;
	m_gBufferTask->m_outputHeight = sceneSize == kSlSceneSize_Upscaled ? viewHeight : 0;

	if (m_gBufferTask->m_viewport.m_width != width || m_gBufferTask->m_viewport.m_height != height ||
		m_screenToneMappingTask->m_sceneSize != sceneSize ||
		m_screenToneMappingTask->m_screenWidth != viewWidth || m_screenToneMappingTask->m_screenHeight != viewHeight)
	{
		ReleaseDeferredTaskTargets(context);
		const SeWindowRenderTextureDesc descs[7] = {
			{ width, height, 13 },{ width, height, 13 },{ width, height, 1 },{ width, height, 1 },
			{ width, height, 1 },{ width, height, 1 },{ width, height, 1 } };
		const SlResPtr<SlTexture> defaultDepth = GetDepthTexture(context);
		if (defaultDepth->m_width == width && defaultDepth->m_height == height)
		{
			m_targets[1] = defaultDepth;
		}
		else
		{
			m_targets[1] = m_platform.CreateRenderTarget(context, width, height, defaultDepth->m_format, 0);
		}
		const SlResPtr<SlTexture> depth = m_targets[1];
		m_platform.CreateRenderTargets(context, 1, &descs[0], &m_targets[3], 0);
		m_platform.CreateRenderTargets(context, 1, &descs[1], &m_targets[4], 0);
		if (SlRenderer_IsDeferredShading() != 0)
		{
			m_platform.CreateRenderTargets(context, 4, &descs[2], &m_targets[5], 0);
			m_targets[9] = SlResPtr<SlTexture>();
		}
		else
		{
			m_platform.CreateRenderTargets(context, 5, &descs[2], &m_targets[5], 0);
		}
		const SlResPtr<SlTexture> colour = m_targets[3];
		const SlResPtr<SlTexture> gBuffer0 = m_targets[5];
		const SlResPtr<SlTexture> gBuffer1 = m_targets[6];
		const SlResPtr<SlTexture> gBuffer2 = m_targets[7];
		const SlResPtr<SlTexture> gBuffer3 = m_targets[9];
		const SlResPtr<SlTexture> shadowMask = m_targets[8];
		const SlResPtr<SlTexture> copy = m_targets[4];
		m_screenToneMappingTask->m_sceneSize = sceneSize;
		m_screenToneMappingTask->m_screenWidth = viewWidth;
		m_screenToneMappingTask->m_screenHeight = viewHeight;
		m_screenToneMappingTask->m_solidScene = copy;
		SetDeferredTaskTargets(context, colour, gBuffer0, gBuffer1, gBuffer2, gBuffer3, shadowMask, copy,
			SlResPtr<SlTexture>(), depth, target);
	}
	m_targets[2] = GetTargetTexture(context);

	m_gBufferTask->m_clear.m_flags = (m_bClearColourRGBA || m_bForceRenderWireFrame ? kClear_ColourMask : 0) |
		(m_flags & kWindowFlags_ClearDepthStencil) * (kClear_Depth / kWindowFlag_ClearDepth);
	const SlColourfRGBA clearColour(static_cast<float>(m_backgroundColour[0] / (m_backgroundColour[0] + 0.5)),
		static_cast<float>(m_backgroundColour[1] / (m_backgroundColour[1] + 0.5)),
		m_backgroundColour[2] / (m_backgroundColour[2] + 0.5f), m_backgroundColour[3]);
	m_gBufferTask->m_clear.m_colour = clearColour;

	SlViewport& gBufferViewport = m_gBufferTask->m_viewport;
	gBufferViewport.m_x = 0;
	gBufferViewport.m_y = 0;
	gBufferViewport.m_width = static_cast<unsigned short>(width);
	gBufferViewport.m_height = static_cast<unsigned short>(height);
	gBufferViewport.m_scissorX = 0;
	gBufferViewport.m_scissorY = 0;
	gBufferViewport.m_scissorWidth = static_cast<unsigned short>(width);
	gBufferViewport.m_scissorHeight = static_cast<unsigned short>(height);
	SlViewport& deferredShadingViewport = m_deferredShadingTask->m_viewport;
	deferredShadingViewport.m_x = 0;
	deferredShadingViewport.m_y = 0;
	deferredShadingViewport.m_width = static_cast<unsigned short>(width);
	deferredShadingViewport.m_height = static_cast<unsigned short>(height);
	deferredShadingViewport.m_scissorX = 0;
	deferredShadingViewport.m_scissorY = 0;
	deferredShadingViewport.m_scissorWidth = static_cast<unsigned short>(width);
	deferredShadingViewport.m_scissorHeight = static_cast<unsigned short>(height);
	SlViewport& deferredGiViewport = m_deferredGiTask->m_viewport;
	deferredGiViewport.m_x = 0;
	deferredGiViewport.m_y = 0;
	deferredGiViewport.m_width = static_cast<unsigned short>(width);
	deferredGiViewport.m_height = static_cast<unsigned short>(height);
	deferredGiViewport.m_scissorX = 0;
	deferredGiViewport.m_scissorY = 0;
	deferredGiViewport.m_scissorWidth = static_cast<unsigned short>(width);
	deferredGiViewport.m_scissorHeight = static_cast<unsigned short>(height);
	SlViewport& unlitModelsViewport = m_unlitModelsTask->m_viewport;
	unlitModelsViewport.m_x = 0;
	unlitModelsViewport.m_y = 0;
	unlitModelsViewport.m_width = static_cast<unsigned short>(width);
	unlitModelsViewport.m_height = static_cast<unsigned short>(height);
	unlitModelsViewport.m_scissorX = 0;
	unlitModelsViewport.m_scissorY = 0;
	unlitModelsViewport.m_scissorWidth = static_cast<unsigned short>(width);
	unlitModelsViewport.m_scissorHeight = static_cast<unsigned short>(height);
	SlViewport& copyToColourViewport = m_copyToColourTask->m_viewport;
	copyToColourViewport.m_x = 0;
	copyToColourViewport.m_y = 0;
	copyToColourViewport.m_width = static_cast<unsigned short>(width);
	copyToColourViewport.m_height = static_cast<unsigned short>(height);
	copyToColourViewport.m_scissorX = 0;
	copyToColourViewport.m_scissorY = 0;
	copyToColourViewport.m_scissorWidth = static_cast<unsigned short>(width);
	copyToColourViewport.m_scissorHeight = static_cast<unsigned short>(height);
	SlViewport& screenLastViewport = m_screenLastTask->m_viewport;
	screenLastViewport.m_x = 0;
	screenLastViewport.m_y = 0;
	screenLastViewport.m_width = static_cast<unsigned short>(width);
	screenLastViewport.m_height = static_cast<unsigned short>(height);
	screenLastViewport.m_scissorX = 0;
	screenLastViewport.m_scissorY = 0;
	screenLastViewport.m_scissorWidth = static_cast<unsigned short>(width);
	screenLastViewport.m_scissorHeight = static_cast<unsigned short>(height);
	if (m_pssmTask.Get() != 0)
	{
		SlViewport& pssmViewport = m_pssmTask->m_viewport;
		pssmViewport.m_x = 0;
		pssmViewport.m_y = 0;
		pssmViewport.m_width = static_cast<unsigned short>(width);
		pssmViewport.m_height = static_cast<unsigned short>(height);
		pssmViewport.m_scissorX = 0;
		pssmViewport.m_scissorY = 0;
		pssmViewport.m_scissorWidth = static_cast<unsigned short>(width);
		pssmViewport.m_scissorHeight = static_cast<unsigned short>(height);
	}
	if (m_pssmMaskTask.Get() != 0)
	{
		SlViewport& pssmMaskViewport = m_pssmMaskTask->m_viewport;
		pssmMaskViewport.m_x = 0;
		pssmMaskViewport.m_y = 0;
		pssmMaskViewport.m_width = static_cast<unsigned short>(width);
		pssmMaskViewport.m_height = static_cast<unsigned short>(height);
		pssmMaskViewport.m_scissorX = 0;
		pssmMaskViewport.m_scissorY = 0;
		pssmMaskViewport.m_scissorWidth = static_cast<unsigned short>(width);
		pssmMaskViewport.m_scissorHeight = static_cast<unsigned short>(height);
	}
	SlViewport& fogViewport = m_fogTask->m_viewport;
	fogViewport.m_x = 0;
	fogViewport.m_y = 0;
	fogViewport.m_width = static_cast<unsigned short>(width);
	fogViewport.m_height = static_cast<unsigned short>(height);
	fogViewport.m_scissorX = 0;
	fogViewport.m_scissorY = 0;
	fogViewport.m_scissorWidth = static_cast<unsigned short>(width);
	fogViewport.m_scissorHeight = static_cast<unsigned short>(height);

	static_cast<SlScenePassThroughTask*>(m_screenFlareBeforeTask.Get())->SetAlphaBlend(m_backgroundColour[3] < 1.0f);
	SlViewport& screenFlareBeforeViewport = m_screenFlareBeforeTask->m_viewport;
	screenFlareBeforeViewport.m_x = static_cast<unsigned short>(screenX);
	screenFlareBeforeViewport.m_y = static_cast<unsigned short>(screenY);
	screenFlareBeforeViewport.m_width = static_cast<unsigned short>(screenW);
	screenFlareBeforeViewport.m_height = static_cast<unsigned short>(screenH);
	screenFlareBeforeViewport.m_scissorX = static_cast<unsigned short>(screenX);
	screenFlareBeforeViewport.m_scissorY = static_cast<unsigned short>(screenY);
	screenFlareBeforeViewport.m_scissorWidth = static_cast<unsigned short>(screenW);
	screenFlareBeforeViewport.m_scissorHeight = static_cast<unsigned short>(screenH);
	SlViewport& screenToneMappingViewport = m_screenToneMappingTask->m_viewport;
	screenToneMappingViewport.m_x = static_cast<unsigned short>(screenX);
	screenToneMappingViewport.m_y = static_cast<unsigned short>(screenY);
	screenToneMappingViewport.m_width = static_cast<unsigned short>(screenW);
	screenToneMappingViewport.m_height = static_cast<unsigned short>(screenH);
	screenToneMappingViewport.m_scissorX = static_cast<unsigned short>(screenX);
	screenToneMappingViewport.m_scissorY = static_cast<unsigned short>(screenY);
	screenToneMappingViewport.m_scissorWidth = static_cast<unsigned short>(screenW);
	screenToneMappingViewport.m_scissorHeight = static_cast<unsigned short>(screenH);
	m_screenFlareBeforeTask->m_renderTarget.m_colour[0].m_face = m_renderTargetFaces[0];
	m_screenToneMappingTask->m_renderTarget.m_colour[0].m_face = m_renderTargetFaces[0];
	if (m_pssmTask.Get() != 0)
	{
		m_pssmTask->m_lightLayerMask = m_renderMask & (SlSceneLayer_AllLights | SlSceneLayer_LightsExtra);
	}
}

void SeWindowNode::UpdateForwardRenderTasks(SlRenderContext& context)
{
	if (m_bRenderDeferred)
	{
		return;
	}
	if (m_pBaseTaskList == 0)
	{
		CreateForwardRenderTasks(context);
	}

	SlResPtr<SlTexture> target = GetTargetTexture(context);
	const SlResPtr<SlTexture> previousColour = m_targets[3];
	const SlResPtr<SlTexture> depth = m_targets[1];
	unsigned int width;
	unsigned int height;
	m_platform.GetForwardRenderTargetDimensions(context, &width, &height);
	const float sizeScaleX = static_cast<float>(width) / SeWindowManager::ms_vcDimensions[0];
	const float sizeScaleY = static_cast<float>(height) / SeWindowManager::ms_vcDimensions[1];
	const unsigned int colourW = static_cast<unsigned int>(m_rect.m_width * sizeScaleX);
	const unsigned int colourH = static_cast<unsigned int>(m_rect.m_height * sizeScaleY);
	if (m_lastTask->m_viewport.m_width != colourW || m_lastTask->m_viewport.m_height != colourH)
	{
		const SlResPtr<SlTexture> colour = m_platform.CreateRenderTarget(context, colourW, colourH, 13, 1);
		m_targets[3] = colour;
		const SlResPtr<SlTexture> colourCopy = m_platform.CreateRenderTarget(context, colourW, colourH, 13, 0);
		m_targets[4] = colourCopy;
		m_lastTask->SetTargets(context, colour, depth);
		m_toneMappingTask->SetTargets(context, colour, depth, SlResPtr<SlTexture>(), previousColour, SlResPtr<SlTexture>());
		static_cast<SlScenePassThroughTask*>(m_flareBeforeTask.Get())->SetTargets(context, colour, previousColour);
	}
	m_targets[2] = target;
	static_cast<SlScenePassThroughTask*>(m_flareBeforeTask.Get())->SetTargets(context, m_targets[3], target);

	m_lastTask->m_viewport.m_x = 0;
	m_lastTask->m_viewport.m_y = 0;
	m_lastTask->m_viewport.m_width = static_cast<unsigned short>(colourW);
	m_lastTask->m_viewport.m_height = static_cast<unsigned short>(colourH);
	m_lastTask->m_viewport.m_scissorX = 0;
	m_lastTask->m_viewport.m_scissorY = 0;
	m_lastTask->m_viewport.m_scissorWidth = static_cast<unsigned short>(colourW);
	m_lastTask->m_viewport.m_scissorHeight = static_cast<unsigned short>(colourH);

	const float targetScaleX = static_cast<float>(target->m_width) / SeWindowManager::ms_vcDimensions[0];
	const float targetScaleY = static_cast<float>(target->m_height) / SeWindowManager::ms_vcDimensions[1];
	const unsigned int targetX = static_cast<unsigned int>(m_rect.m_left * targetScaleX);
	const unsigned int targetY = static_cast<unsigned int>(m_rect.m_top * targetScaleY);
	const unsigned int targetW = static_cast<unsigned int>(m_rect.m_width * targetScaleX);
	const unsigned int targetH = static_cast<unsigned int>(m_rect.m_height * targetScaleY);
	static_cast<SlScenePassThroughTask*>(m_flareBeforeTask.Get())->SetAlphaBlend(m_backgroundColour[3] < 1.0f);
	m_flareBeforeTask->m_viewport.m_x = static_cast<unsigned short>(targetX);
	m_flareBeforeTask->m_viewport.m_y = static_cast<unsigned short>(targetY);
	m_flareBeforeTask->m_viewport.m_width = static_cast<unsigned short>(targetW);
	m_flareBeforeTask->m_viewport.m_height = static_cast<unsigned short>(targetH);
	m_flareBeforeTask->m_viewport.m_scissorX = static_cast<unsigned short>(targetX);
	m_flareBeforeTask->m_viewport.m_scissorY = static_cast<unsigned short>(targetY);
	m_flareBeforeTask->m_viewport.m_scissorWidth = static_cast<unsigned short>(targetW);
	m_flareBeforeTask->m_viewport.m_scissorHeight = static_cast<unsigned short>(targetH);

	m_flareBeforeTask->m_renderTarget.m_colour[0].m_face = m_renderTargetFaces[0];
	m_lastTask->m_renderTarget.m_colour[0].m_face = m_renderTargetFaces[0];
	m_toneMappingTask->m_renderTarget.m_colour[0].m_face = m_renderTargetFaces[0];
}

void SeWindowNode::OnUpdateWindowTask(SlRenderContext& context, void*)
{
	using namespace SlSimdMath;
	if (m_camera.Get() != 0)
	{
		SlMatrix4 world;
		InverseN(SlMatN(SlVec(m_viewMatrix.row[0]), SlVec(m_viewMatrix.row[1]), SlVec(m_viewMatrix.row[2]), SlVec(m_viewMatrix.row[3]))).Store(world);
		const unsigned int renderMask = m_renderMask;
		const unsigned int cameraMask = (renderMask & (SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra)) | SlSceneLayer_Camera;
		const unsigned int shadowMask = m_bRenderTaskShadowMaps ? ((renderMask & (SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra)) | SlSceneLayer_ShadowCaster) : 0;
		m_camera->SetGatherMask(cameraMask);
		m_screenCamera->SetGatherMask(renderMask & (SlSceneLayer_AllLights | SlSceneLayer_LightsExtra));
		m_shadowCamera->SetGatherMask(shadowMask);
		m_sceneCamera->SetGatherMask(cameraMask);
		m_camera->SetWorldMatrix(context, world);
		m_screenCamera->SetWorldMatrix(context, world);
		m_shadowCamera->SetWorldMatrix(context, world);
		m_sceneCamera->SetWorldMatrix(context, world);

		m_slCamera->m_projectionType = m_cameraProjection;
		m_slCamera->CalcAABB();
		m_slCamera->m_aspect = m_cameraAspect;
		m_slCamera->CalcAABB();
		m_slCamera->m_fovY = m_cameraFovY;
		m_slCamera->CalcAABB();
		m_slCamera->m_far = m_cameraFar;
		m_slCamera->CalcAABB();
		m_slCamera->m_near = m_cameraNear;
		m_slCamera->CalcAABB();
	}

	if (m_gBufferTask.Get() != 0)
	{
		m_gBufferTask->m_enabled = m_bRenderTaskDeferred;
		m_gBufferTask->m_renderState.m_bits.m_fillMode = m_bForceRenderWireFrame ? SlFillMode_Wireframe : SlFillMode_Solid;
		m_gBufferTask->m_renderState.m_masks[1] |= SlRenderStateMask1_FillMode;
		m_gBufferTask->m_renderState.m_bits2.m_fillMode = 3;
		if (!m_bRenderTaskDeferred || m_bForceRenderWireFrame)
		{
			SlDisplay::BeginScene(context, 0);
			SlRenderer::SetRenderTarget(context, m_gBufferTask->m_renderTarget, 0, 0);
			SlRenderer::PushViewport(context, m_gBufferTask->m_viewport);
			SlRenderStateManager::PushState(context, m_gBufferTask->m_renderState, 1);
			SlRenderer_Platform::ClearRenderTarget(context, m_gBufferTask->m_clear);
			SlRenderStateManager::PopState(context, 1);
			SlRenderer::PopViewport(context);
			SlDisplay::EndScene(context, 0);
		}
	}

	if (m_screenFlareBeforeTask.Get() != 0)
	{
		m_screenFlareBeforeTask->m_enabled = !m_bRenderTaskPostProcessing;
	}
	if (m_screenToneMappingTask.Get() != 0)
	{
		m_screenToneMappingTask->m_enabled = m_bRenderTaskPostProcessing;
	}
	if (m_flareBeforeTask.Get() != 0)
	{
		m_flareBeforeTask->m_enabled = !m_bRenderTaskPostProcessing;
	}
	if (m_toneMappingTask.Get() != 0)
	{
		m_toneMappingTask->m_enabled = m_bRenderTaskPostProcessing;
	}
	if (m_shadowMapsTask.Get() != 0)
	{
		m_shadowMapsTask->m_enabled = m_bRenderTaskShadowMaps;
	}
	if (m_pssmTask.Get() != 0)
	{
		m_pssmTask->m_enabled = m_bRenderTaskShadowMaps;
		if (m_pssmMaskTask.Get() != 0)  // not in the original: the test
		{
			m_pssmMaskTask->m_enabled = m_bRenderTaskShadowMaps;
		}
		const SlResPtr<SlTexture> colour = m_targets[3];
		const SlResPtr<SlTexture> gBuffer0 = m_targets[5];
		const SlResPtr<SlTexture> gBuffer1 = m_targets[6];
		const SlResPtr<SlTexture> gBuffer2 = m_targets[7];
		const SlResPtr<SlTexture> gBuffer3 = m_targets[9];
		const SlResPtr<SlTexture> shadowMask = m_targets[8];
		const SlResPtr<SlTexture> copy = m_targets[4];
		const SlResPtr<SlTexture> target = GetTargetTexture(context);
		const SlResPtr<SlTexture> depth = m_targets[1];
		m_deferredShadingTask->SetTargets(context, SeWindowManager::ms_pSceneManager, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth, colour,
			m_bRenderTaskShadowMaps ? shadowMask : m_whiteTexture);
		m_deferredGiTask->SetTargets(context, gBuffer0, gBuffer1, gBuffer2, gBuffer3, depth, colour, shadowMask, SlResPtr<SlTexture>());
	}
	if (m_screenLastTask.Get() != 0)
	{
		m_screenLastTask->m_renderState.m_bits.m_fillMode = m_bForceRenderWireFrame ? SlFillMode_Wireframe : SlFillMode_Solid;
		m_screenLastTask->m_renderState.m_masks[1] |= SlRenderStateMask1_FillMode;
		m_screenLastTask->m_renderState.m_bits2.m_fillMode = 3;
		m_screenLastTask->m_enabled = m_bRenderTaskForward;
	}
	UpdateDeferredRenderTasks(context);
	UpdateForwardRenderTasks(context);
}

void SeWindowManager::RenderTaskRenderDisplayLists(SlRenderContext& context, void* data)
{
	SlRuntimePrim::SetReadBuffer(context, *static_cast<SlRuntimePrimRenderBuffer* const*>(data));
	ms_pSE_RTTI_SINGLETON->m_pFrameTarget = g_SlDefaultColourTarget;
	ms_pSE_RTTI_SINGLETON->m_pFrameTarget2 = g_SlDefaultDepthTarget;
	SeApp::ms_pSingleton->m_platform.HandleOsMessages();
	SeWindow_BeginFrame(context);
	SeEventListeners_NotifyPreRender(context);
	if (m_bPreClearBackBuffer != 0)
	{
		SlRenderTarget target;
		target.m_colour[0].m_texture = ms_pSE_RTTI_SINGLETON->m_pFrameTarget;
		target.m_depth = ms_pSE_RTTI_SINGLETON->m_pFrameTarget2;
		SlRenderer::SetRenderTarget(context, target, 0, 0);
		SlRenderTargetClear clear;
		clear.m_colour = SlColourf<0, 1, 2, 3>(0.0f, 0.0f, 0.0f, 1.0f);
		const unsigned int width = ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get()->m_width;
		const unsigned int height = ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get()->m_height;
		const SlViewport viewport(0, 0, static_cast<unsigned short>(width), static_cast<unsigned short>(height), 0.0f, 1.0f, 0, 0,
			static_cast<unsigned short>(width), static_cast<unsigned short>(height));
		SlRenderer::PushViewport(context, viewport);
		SlRenderer_Platform::ClearRenderTarget(context, clear);
		SlRenderer::PopViewport(context);
	}
	// not in the original: the test (the list goes when the game closes)
	static const std::list<SePtr<SeWindowNode> > s_none;
	const std::list<SePtr<SeWindowNode> >& windows = ms_pActiveRenderTaskWindows != 0 ? *ms_pActiveRenderTaskWindows : s_none;
	for (std::list<SePtr<SeWindowNode> >::const_iterator it = windows.begin(); it != windows.end(); ++it)
	{
		SeWindowNode* const window = it->Get();
		const unsigned int flags = window->m_nodeFlags;
		if ((flags & SeNodeBaseFlag_Enabled) != 0 && window->m_pCamera.Get() != 0 && (flags & SeNodeBaseFlag_EnableRender) != 0 && (flags & SeNodeBaseFlag_DisableThisRender) == 0)
		{
			context.m_pWindow = window;
			const unsigned int before = m_callbackObjects[0].GetSize();
			for (unsigned int i = 0; i < before; ++i)
			{
				SeWindowCallbackData* const entry = &m_callbackEntries[0].m_entries.m_pData[i];
				entry->m_pWindow = window;
				entry->m_pContext = &context;
				SeBaseClass* const object = i < m_callbackObjects[0].GetSize() ? m_callbackObjects[0][i] : 0;
				object->OnSeCallback(SeCallback_PreRender, entry);
			}
			window->OnRenderDisplayList(context, data);
			const unsigned int after = m_callbackObjects[1].GetSize();
			for (unsigned int i = 0; i < after; ++i)
			{
				SeWindowCallbackData* const entry = &m_callbackEntries[1].m_entries.m_pData[i];
				entry->m_pWindow = window;
				entry->m_pContext = &context;
				SeBaseClass* const object = i < m_callbackObjects[1].GetSize() ? m_callbackObjects[1][i] : 0;
				object->OnSeCallback(SeCallback_PostRender, entry);
			}
		}
	}
	SeEventListeners_NotifyPostRender(context);
	context.m_pWindow = 0;
	SlRuntimePrim::ms_pReadBuffer = 0;
	SeWindowManager_Platform_EndRenderTask(context);
}

// Not in the original: the window's clock for this frame (SeWindow.cpp)
float SeWindow_ShownTime(const SeWindowNode* window, float time);

void SeWindowNode::OnRenderDisplayList(SlRenderContext& context, void* data)
{
	if (m_bHidden)
	{
		return;
	}
	SlModelLibrary::SetTime(context, SeWindow_ShownTime(this, m_time));
	if (!m_bUserTasks)
	{
		OnUpdateWindowTask(context, data);
	}
	if (m_bUseSceneManagerTasks)
	{
		SeLightManager::ms_pSE_RTTI_SINGLETON->SetViewportsLights(context, this);
		SeWindowManager::ms_pSceneManager->CountRender(context, data);
		if (m_screenToneMappingTask.Get() != 0)
		{
			m_screenToneMappingTask->SetInverseToneMappingValue(context);
		}
		if (m_camera.Get() != 0)
		{
			UpdatePvsVolume(context, m_camera->m_worldMatrix.row[3]);
		}
		if (m_bFlip3DWindingEnabled)
		{
			SlRenderer::ms_bRequestFlipH = 1;
		}
		if (!m_bUserTasks)
		{
			SeWindowManager::ms_pSceneManager->Process(context, m_bRenderDeferred ? m_pTaskList : m_pBaseTaskList);
		}
		else if (m_pUserTaskList != 0)
		{
			SeWindowManager::ms_pSceneManager->Process(context, m_pUserTaskList);
		}
		SlRenderer::ms_bRequestFlipH = 0;
	}
	if (m_bNoPresent)
	{
		return;
	}

	SlDisplay::BeginScene(context, 0);
	m_platform.BeginWindowTask(context);
	SlRenderTarget target;
	target.m_colour[0].m_texture = GetTargetTexture(context);
	target.m_colour[0].m_face = m_renderTargetFaces[0];
	target.m_colour[0].m_flags = 0;
	target.m_depth = GetDepthTexture(context);
	target.m_depthFlags = 0;
	SlRenderer::SetRenderTarget(context, target, 0, 0);

	const SlTexture* const texture = target.m_colour[0].m_texture.Get();
	const float scaleX = static_cast<float>(texture->m_width) / SeWindowManager::ms_vcDimensions[0];
	const float scaleY = static_cast<float>(texture->m_height) / SeWindowManager::ms_vcDimensions[1];
	const unsigned short x = static_cast<unsigned short>(static_cast<int>(scaleX * m_rect.m_left));
	const unsigned short y = static_cast<unsigned short>(static_cast<int>(scaleY * m_rect.m_top));
	const unsigned short width = static_cast<unsigned short>(static_cast<int>(m_rect.m_width * scaleX));
	const unsigned short height = static_cast<unsigned short>(static_cast<int>(scaleY * m_rect.m_height));
	const SlViewport viewport(x, y, width, height, 0.0f, 1.0f, x, y, width, height);
	SlRenderer::SetViewport(context, viewport);
	SlModelLibrary::SetWorldMatrix(context, sSlMatrix4Identity);
	SlSceneCamera* const camera = m_camera.Get();
	SlModelLibrary::SetViewMatrix(context, camera->m_viewMatrix);
	camera->m_pCamera->Set(context);

	SlRenderState state;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_depthFunc = SlCompareFunc_LessEqual;
	state.m_masks[1] = SlRenderStateMask1_DepthFunc;
	SlRenderStateManager::PushState(context, state, 1);
	const int unkeyed = m_bEnableRenderDebug != 0 && m_bRenderUnkeyedPrims != 0;
	const unsigned int view = m_uid;
	SlRuntimePrimRenderBuffer* const buffer = SlRuntimePrim::ms_pReadBuffer;
	if (buffer != 0)
	{
		buffer->BeginRead(context);
		buffer->m_pools[0].Render(context, view, unkeyed);
	}
	SlRenderStateManager::PopState(context, 1);

	Begin2DScene(context);
	const unsigned int view2D = m_uid;
	const int unkeyed2D = m_bEnableRenderDebug != 0;
	SlRuntimePrimRenderBuffer* const buffer2D = SlRuntimePrim::ms_pReadBuffer;
	if (buffer2D != 0)
	{
		buffer2D->BeginRead(context);
		buffer2D->m_pools[1].Render(context, view2D, unkeyed2D);
	}
	End2DScene(context);
	if (m_pLetterbox != 0)
	{
		m_pLetterbox->Render(context);
	}
	SlDisplay::EndScene(context, 0);
	m_platform.EndWindowTask(context);
}
