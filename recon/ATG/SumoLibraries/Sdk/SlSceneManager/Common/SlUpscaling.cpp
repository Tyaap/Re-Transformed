#include "SlUpscaling.h"
#include "SlMotionVectors.h"
#include "ExternalLibraries/dxvk/SlFsr.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include <windows.h>
#include <d3d9.h>
#include <math.h>
#include <string.h>

unsigned int SlUpscaling::s_mode = kSlUpscaling_Off;
bool SlUpscaling::s_active = false;
float SlUpscaling::s_jitterX = 0.0f;
float SlUpscaling::s_jitterY = 0.0f;
unsigned int SlUpscaling::s_mipBias = 0;
unsigned int SlUpscaling::s_statWidth = 0;
unsigned int SlUpscaling::s_statHeight = 0;
unsigned int SlUpscaling::s_statOutputWidth = 0;
unsigned int SlUpscaling::s_statOutputHeight = 0;
unsigned int SlUpscaling::s_statPhases = 0;
unsigned int SlUpscaling::s_statFsr = 0;
unsigned int SlUpscaling::s_statCuts = 0;

namespace
{
	// by SlMotionVectors' number of the view
	struct View
	{
		SlFsrContext* m_pFsr;  // its earlier frames
		long long m_time;      // when the last one was drawn
	};
	View g_views[SlMotionVectors::kMostViews];

	// the index's digits in the base, mirrored behind the point: evenly spread over 0 to 1 however many are taken
	float Halton(unsigned int index, unsigned int base)
	{
		float result = 0.0f;
		float part = 1.0f;
		for (; index != 0; index /= base)
		{
			part /= static_cast<float>(base);
			result += part * static_cast<float>(index % base);
		}
		return result;
	}
}

bool SlUpscaling::GetSceneSize(unsigned int& width, unsigned int& height)
{
	static const float s_ratios[kSlUpscaling_Count] = { 1.0f, 1.0f, 1.5f, 1.7f, 2.0f, 3.0f };
	if (s_mode == kSlUpscaling_Off || s_mode >= kSlUpscaling_Count || width < 64 || height < 64)
	{
		return false;
	}
	width = static_cast<unsigned int>(static_cast<float>(width) / s_ratios[s_mode]);
	height = static_cast<unsigned int>(static_cast<float>(height) / s_ratios[s_mode]);
	return true;
}

void SlUpscaling::BeginView(unsigned int width, unsigned int height, unsigned int outputWidth, unsigned int outputHeight)
{
	if (outputWidth == 0 || width == 0 || height == 0)
	{
		EndView();
		return;
	}
	const float ratio = static_cast<float>(outputWidth) / static_cast<float>(width);
	// (as many places in a pixel as give each of the screen's pixels about eight)
	const unsigned int phases = static_cast<unsigned int>(8.0f * ratio * ratio + 0.5f);
	const unsigned int index = SlDisplay::ms_uDisplayFrameID % phases + 1;
	s_active = true;
	s_jitterX = 2.0f * (Halton(index, 2) - 0.5f) / static_cast<float>(width);
	s_jitterY = -2.0f * (Halton(index, 3) - 0.5f) / static_cast<float>(height);
	const float bias = -logf(ratio) / logf(2.0f) - 1.0f;
	memcpy(&s_mipBias, &bias, sizeof(bias));
	s_statWidth = width;
	s_statHeight = height;
	s_statOutputWidth = outputWidth;
	s_statOutputHeight = outputHeight;
	s_statPhases = phases;
}

void SlUpscaling::EndView()
{
	s_active = false;
	s_jitterX = 0.0f;
	s_jitterY = 0.0f;
	s_mipBias = 0;
}

void SlUpscaling::Jitter(SlSimdMath::SlMatrix4& projection)
{
	float values[16];
	memcpy(values, &projection, sizeof(values));
	// (an orthographic one's w is not from the position: shadows, the HUD, whole-screen passes)
	if (!s_active || values[11] == 0.0f)
	{
		return;
	}
	for (int row = 0; row < 16; row += 4)
	{
		values[row] += s_jitterX * values[row + 3];
		values[row + 1] += s_jitterY * values[row + 3];
	}
	memcpy(&projection, values, sizeof(values));
}

bool SlUpscaling::NeedsMotion()
{
	return s_active && g_SlDisplay_VulkanUsed != 0 && SlFsr_IsAvailable();
}

void SlUpscaling::Upscale(SlRenderContext& context, const SlResPtr<SlTexture>& scene, const SlMotionPicture* motion, const SlResPtr<SlTexture>& output)
{
	if (motion != 0 && NeedsMotion())
	{
		View& view = g_views[motion->m_view];
		LARGE_INTEGER now;
		LARGE_INTEGER second;
		QueryPerformanceCounter(&now);
		QueryPerformanceFrequency(&second);
		const double passed = static_cast<double>(now.QuadPart - view.m_time) * 1000.0 / static_cast<double>(second.QuadPart);
		view.m_time = now.QuadPart;
		SlFsrFrame frame;
		frame.m_pColour = scene.Get()->m_platform.m_p2D;
		frame.m_pDepth = motion->m_pDepth;
		frame.m_pMotion = motion->m_pMotion;
		frame.m_pOutput = output.Get()->m_platform.m_p2D;
		frame.m_width = scene.Get()->m_width;
		frame.m_height = scene.Get()->m_height;
		frame.m_outputWidth = output.Get()->m_width;
		frame.m_outputHeight = output.Get()->m_height;
		frame.m_jitterX = s_jitterX * static_cast<float>(frame.m_width) * 0.5f;
		frame.m_jitterY = s_jitterY * static_cast<float>(frame.m_height) * -0.5f;
		frame.m_milliseconds = passed > 0.0 && passed < 100.0 ? static_cast<float>(passed) : 100.0f;
		frame.m_near = motion->m_pCamera->m_near;
		frame.m_far = motion->m_pCamera->m_far;
		frame.m_fovY = motion->m_pCamera->m_fovY;  // (GetFovY gives the width's)
		frame.m_reset = !motion->m_continued;
		if (SlFsr_Upscale(context.m_pDevice, view.m_pFsr, frame))
		{
			++s_statFsr;
			s_statCuts += frame.m_reset ? 1 : 0;
			return;
		}
	}
	IDirect3DSurface9* const from = scene.Get()->m_platform.GetSurfaceLevel(context, 0, 0);
	IDirect3DSurface9* const to = output.Get()->m_platform.GetSurfaceLevel(context, 0, 0);
	if (from != 0 && to != 0)
	{
		context.m_pDevice->StretchRect(from, 0, to, 0, D3DTEXF_LINEAR);
	}
	if (from != 0)
	{
		from->Release();
	}
	if (to != 0)
	{
		to->Release();
	}
}

void SlUpscaling::ReleaseTargets()
{
	for (unsigned int i = 0; i < SlMotionVectors::kMostViews; ++i)
	{
		SlFsr_Release(g_views[i].m_pFsr);
	}
}
