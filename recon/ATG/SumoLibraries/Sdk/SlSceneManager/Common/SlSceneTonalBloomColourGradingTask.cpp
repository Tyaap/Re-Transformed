#include "SlRender/PcDx9/SlFrameProfile.h"
#include "SlRender/PcDx9/SlDisplayWatch.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlRender/PcDx9/SlHdr.h"
#include "SlRender/PcDx9/SlHdrCurve.h"
#include <d3dcompiler.h>
#include "SlRender/Common/SlConstantBuffer.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlResPtr.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneTonalBloomColourGradingTask.h"
#include "SlAntiAliasing.h"
#include "SlMotionVectors.h"
#include "SlRayTracedLighting.h"
#include "SlScreenShine.h"
#include "SlUpscaling.h"
#include "SlScenePSSMTask.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlRenderDevice.h"
#include "SlSceneTask.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSceneDeferredShadingTask.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <windows.h>
#include <d3d9.h>
#include <math.h>
#include <map>
#include <new>

// The tone mapping, bloom and colour grading task's targets. Handed in: the scene colour (its size, rounded down to a
// multiple of 8, kept in two words), three more inputs, and the output (the output field and the task target). Made
// here: a quarter size target (format 0xD), two quarter size ones of format 1, two eighth size ones of format 0xD,
// three full size ones of format 1, and four 1x1 lockable R32F surfaces for reading the luminance back (from the
// Direct3D device's CreateRenderTarget), and one field cleared. Before a resize all of them are dropped (the textures
// each taking the next, all ending empty; the surfaces released). The passes (the DirectX SDK's HDRLighting sample in
// shape): the scene is filtered down to the quarter size target, its log luminance
// sampled into 64x64, then 16x16, 4x4 and 1x1; the adapted luminance (a ring of three 1x1 targets and an index) moves
// towards it; a bright pass of the quarter scene is blurred, halved, blurred and bloomed both ways; and the final
// composite (the Uncharted 2 filmic curve, A..F, white point) writes the full size target, with motion blur (its
// history the pair, swapped each frame) when a flag is set. FXAA (a flag turns it on, the version: 0 "fxaa3", 1 "fxaa",
// above that none) or a plain copy then writes the output. The luminance is read back a few frames late through the
// four lockable surfaces to set the context's inverse tone mapping scale. Guessed: the member names (m_depth /
// m_gBuffer2 / m_composite[1] / m_texture220..22C by offset, m_colourBalance / m_colourOffset / m_toe, m_bloomSettingA
// / m_bloomSettingB).

class SlSceneManager;

namespace
{
	const unsigned int kNumSurfaces = 4;

	typedef SlResPtr<SlTexture> TexturePtr;

	typedef SlResPtr<SlMaterial2> MaterialPtr;
}

int SlSceneTonalBloomColourGradingTask::s_bMultiViewportLowQualityEnabled;  // 0x00BC6A3C (s_bMultiViewportLowQualityEnabled)
extern const float g_SlSceneTonalBloomColourGradingTask_FXAASharpness[4][4] = { { 0.125f, 4.0f, 0.0f, 0.0f },{ 0.25f, 4.0f, 0.0f, 0.0f },{ 0.125f, 8.0f, 0.0f, 0.0f },{ 0.25f, 8.0f, 0.0f, 0.0f } }; // 0x009F3C40 (ms_vFXAASharpness)

int SlSceneTonalBloomColourGradingTask::s_dither = 1;
float SlSceneTonalBloomColourGradingTask::s_motionBlurLength = 1.0f;

// the whole of a texture, scissor included
void SlSceneTonalBloomColourGradingTask::SetupViewport(const TexturePtr& texture, SlViewport& viewport)
{
	viewport.m_x = 0;
	viewport.m_y = 0;
	const unsigned int width = texture.Get()->m_width;
	const unsigned int height = texture.Get()->m_height;
	viewport.m_width = width;
	viewport.m_height = height;
	viewport.m_minZ = 0.0f;
	viewport.m_maxZ = 1.0f;
	viewport.m_scissorX = 0;
	viewport.m_scissorY = 0;
	viewport.m_scissorWidth = width;
	viewport.m_scissorHeight = height;
}

namespace
{
	// Not from the original game. On the PC a lock of a render target (or a copy of one to system memory)
	// makes the driver finish all the GPU work queued so far: the render thread waited there each frame for
	// the GPU to catch up (a third to a half of its time), and the CPU and GPU never worked at once. The
	// luminance comes back instead as the answer of an occlusion query, which the GPU gives when it gets to
	// it without anyone waiting: a 256 x 256 quad whose pixel shader keeps sqrt(luminance / 10) of its
	// 65536 pixels (finer steps for small values), so luminance = 10 (count / 65536)^2, to a few parts in
	// ten thousand. The quad reads the same texture the original copied, at the same point of the frame,
	// and the newest answer is used (the original's was three frames old; the GPU is at most a frame or
	// two behind). It draws to a target of its own, with a sampler stage the engine never uses (15), and
	// puts back the targets, viewport, programs and render states the engine's cache says it had set. Each
	// task (one a window: a split screen has one a view) has queries of its own.
	enum { kLumSide = 256, kLumPixels = kLumSide * kLumSide, kLumQueries = 4, kLumStage = 15, kLumTasks = 4 };
	struct SlToneMappingTrack
	{
		const SlSceneTonalBloomColourGradingTask* m_pOwner;  // the task the answers are of (0: free)
		IDirect3DQuery9* m_queries[kLumQueries];
		unsigned int m_issuedAs[kLumQueries];  // the order each was issued in (0: not waiting)
		unsigned int m_readAs;                 // the order of the answer read last
		float m_read;
		int m_readValid;
		int m_lit;  // the exposure has left a black screen's (SlToneMapping_FromBlack)
		unsigned int m_used;                   // g_SlToneMapping_issues when last measured
	};
	SlToneMappingTrack g_SlToneMapping_tracks[kLumTasks];
	IDirect3DSurface9* g_SlToneMapping_target = 0;
	IDirect3DPixelShader9* g_SlToneMapping_shader = 0;
	unsigned int g_SlToneMapping_issues = 0;
	int g_SlToneMapping_broken = 0;  // the pass cannot be made: the original's read-back stays

	// a track emptied, its queries released
	void SlToneMapping_ReleaseTrack(SlToneMappingTrack& track)
	{
		for (int i = 0; i < kLumQueries; ++i)
		{
			if (track.m_queries[i] != 0)
			{
				track.m_queries[i]->Release();
				track.m_queries[i] = 0;
			}
			track.m_issuedAs[i] = 0;
		}
		track.m_pOwner = 0;
		track.m_readAs = 0;
		track.m_readValid = 0;
		track.m_lit = 0;
	}

	void SlToneMapping_Release()
	{
		for (int t = 0; t < kLumTasks; ++t)
		{
			SlToneMapping_ReleaseTrack(g_SlToneMapping_tracks[t]);
		}
		if (g_SlToneMapping_target != 0)
		{
			g_SlToneMapping_target->Release();
			g_SlToneMapping_target = 0;
		}
	}

	// the task gone: its track's queries go, nothing of it is read (the other tasks' tracks stay; the shared target
	// goes with the last)
	void SlToneMapping_Forget(const SlSceneTonalBloomColourGradingTask* task)
	{
		unsigned int left = 0;
		for (int t = 0; t < kLumTasks; ++t)
		{
			if (g_SlToneMapping_tracks[t].m_pOwner == task)
			{
				SlToneMapping_ReleaseTrack(g_SlToneMapping_tracks[t]);
			}
			else if (g_SlToneMapping_tracks[t].m_pOwner != 0)
			{
				++left;
			}
		}
		if (left == 0)
		{
			SlToneMapping_Release();
		}
	}

	// the task's track, or 0
	SlToneMappingTrack* SlToneMapping_Find(const SlSceneTonalBloomColourGradingTask* task)
	{
		for (int t = 0; t < kLumTasks; ++t)
		{
			if (g_SlToneMapping_tracks[t].m_pOwner == task)
			{
				return &g_SlToneMapping_tracks[t];
			}
		}
		return 0;
	}

	bool SlToneMapping_Create(IDirect3DDevice9* device)
	{
		if (g_SlToneMapping_broken != 0)
		{
			return false;
		}
		if (g_SlToneMapping_shader == 0)
		{
			static const char kSource[] =
				"sampler2D lum : register(s15);\n"
				"float4 main(float2 uv : TEXCOORD0) : COLOR\n"
				"{\n"
				"	float v = sqrt(saturate(tex2D(lum, float2(0.5, 0.5)).r * 0.1));\n"
				"	float t = (floor(uv.y * 256.0) + uv.x) * (1.0 / 256.0);\n"
				"	clip(v - t);\n"
				"	return float4(0, 0, 0, 1);\n"
				"}\n";
			ID3DBlob* code = 0;
			if (D3DCompile(kSource, sizeof(kSource) - 1, 0, 0, 0, "main", "ps_2_0", 0, 0, &code, 0) != S_OK || code == 0 ||
				device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_SlToneMapping_shader) != D3D_OK)
			{
				g_SlToneMapping_shader = 0;
				g_SlToneMapping_broken = 1;
			}
			if (code != 0)
			{
				code->Release();
			}
			if (g_SlToneMapping_broken != 0)
			{
				g_SlSceneShaders_statBroken |= 2;
				return false;
			}
			g_SlSceneShaders_statMade |= 2;
		}
		if (g_SlToneMapping_target == 0 &&
			device->CreateRenderTarget(kLumSide, kLumSide, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &g_SlToneMapping_target, 0) != D3D_OK)
		{
			g_SlToneMapping_target = 0;
			return false;
		}
		return true;
	}

	// the task's track, made if it has none (a free one, or else the one measured longest ago), with its queries
	SlToneMappingTrack* SlToneMapping_Take(IDirect3DDevice9* device, const SlSceneTonalBloomColourGradingTask* task)
	{
		SlToneMappingTrack* track = SlToneMapping_Find(task);
		if (track == 0)
		{
			track = &g_SlToneMapping_tracks[0];
			for (int t = 0; t < kLumTasks; ++t)
			{
				SlToneMappingTrack& other = g_SlToneMapping_tracks[t];
				if (other.m_pOwner == 0 || (track->m_pOwner != 0 && other.m_used < track->m_used))
				{
					track = &other;
				}
			}
			for (int i = 0; i < kLumQueries; ++i)
			{
				track->m_issuedAs[i] = 0;
			}
			track->m_readValid = 0;
			track->m_lit = 0;
			track->m_pOwner = task;
		}
		for (int i = 0; i < kLumQueries; ++i)
		{
			if (track->m_queries[i] == 0 && device->CreateQuery(D3DQUERYTYPE_OCCLUSION, &track->m_queries[i]) != D3D_OK)
			{
				track->m_queries[i] = 0;
				g_SlToneMapping_broken = 1;
				SlToneMapping_Release();
				return 0;
			}
		}
		return track;
	}

	// the answers come in: the newest is kept (no flush, no wait)
	void SlToneMapping_Poll(SlToneMappingTrack& track)
	{
		for (int i = 0; i < kLumQueries; ++i)
		{
			if (track.m_issuedAs[i] == 0)
			{
				continue;
			}
			DWORD count = 0;
			if (track.m_queries[i]->GetData(&count, sizeof(count), 0) == S_OK)
			{
				if (track.m_issuedAs[i] > track.m_readAs)
				{
					const float fraction = static_cast<float>(count) / static_cast<float>(kLumPixels);
					track.m_read = 10.0f * fraction * fraction;
					track.m_readAs = track.m_issuedAs[i];
					track.m_readValid = 1;
				}
				track.m_issuedAs[i] = 0;
			}
		}
	}

	// The exposure is still that of the black screen the view started with (the game loading). The original moves it to
	// the scene's at the usual rate, so the first scene was overexposed to white for its first half second where the
	// title picture doesn't cover it (the bottom of a 16:10 screen); until it is lit it takes the scene's brightness at
	// once. Once only: the darkest tracks come near this level (0.02), and must adapt at the usual rate.
	bool SlToneMapping_FromBlack(const SlSceneTonalBloomColourGradingTask* task)
	{
		const float kBlack = 0.01f;
		SlToneMappingTrack* const track = SlToneMapping_Find(task);
		if (track == 0 || track->m_readValid == 0 || track->m_lit != 0)
		{
			return false;
		}
		track->m_lit = track->m_read >= kBlack ? 1 : 0;
		return track->m_lit == 0;
	}

	void SlToneMapping_SetState(SlRenderContext& context, D3DRENDERSTATETYPE state, DWORD value)
	{
		if (context.m_renderStates[state] != value)
		{
			context.m_pDevice->SetRenderState(state, value);
		}
	}

	void SlToneMapping_RestoreState(SlRenderContext& context, D3DRENDERSTATETYPE state, DWORD value)
	{
		if (context.m_renderStates[state] != value)
		{
			context.m_pDevice->SetRenderState(state, context.m_renderStates[state]);
		}
	}

	// the pass: inside a scene, before the texture is written again this frame
	void SlToneMapping_Measure(SlRenderContext& context, const SlSceneTonalBloomColourGradingTask* task, SlTexture* adapted)
	{
		if (adapted == 0 || adapted->m_platform.m_pTexture == 0 || context.m_deviceLost != 0)
		{
			return;
		}
		IDirect3DDevice9* const device = context.m_pDevice;
		if (!SlToneMapping_Create(device))
		{
			return;
		}
		SlToneMappingTrack* const track = SlToneMapping_Take(device, task);
		if (track == 0)
		{
			return;
		}
		// a query not waiting, or else the oldest (its answer is given up)
		int slot = 0;
		for (int i = 0; i < kLumQueries; ++i)
		{
			if (track->m_issuedAs[i] < track->m_issuedAs[slot])
			{
				slot = i;
			}
		}
		IDirect3DSurface9* targets[4] = { 0, 0, 0, 0 };
		for (DWORD i = 0; i < 4; ++i)
		{
			if (device->GetRenderTarget(i, &targets[i]) != D3D_OK)
			{
				targets[i] = 0;
			}
		}
		IDirect3DSurface9* depth = 0;
		if (device->GetDepthStencilSurface(&depth) != D3D_OK)
		{
			depth = 0;
		}
		D3DVIEWPORT9 viewport;
		device->GetViewport(&viewport);
		RECT scissor;
		device->GetScissorRect(&scissor);

		device->SetRenderTarget(0, g_SlToneMapping_target);
		for (DWORD i = 1; i < 4; ++i)
		{
			if (targets[i] != 0)
			{
				device->SetRenderTarget(i, 0);
			}
		}
		device->SetDepthStencilSurface(0);
		const RECT whole = { 0, 0, kLumSide, kLumSide };
		device->SetScissorRect(&whole);
		SlToneMapping_SetState(context, D3DRS_ZENABLE, D3DZB_FALSE);
		SlToneMapping_SetState(context, D3DRS_STENCILENABLE, FALSE);
		SlToneMapping_SetState(context, D3DRS_ALPHATESTENABLE, FALSE);
		SlToneMapping_SetState(context, D3DRS_CULLMODE, D3DCULL_NONE);
		SlToneMapping_SetState(context, D3DRS_FILLMODE, D3DFILL_SOLID);
		device->SetVertexShader(0);
		device->SetPixelShader(g_SlToneMapping_shader);
		device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
		device->SetTexture(kLumStage, adapted->m_platform.m_pTexture);
		device->SetSamplerState(kLumStage, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		device->SetSamplerState(kLumStage, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		device->SetSamplerState(kLumStage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(kLumStage, D3DSAMP_SRGBTEXTURE, 0);
		struct Vertex
		{
			float x, y, z, w, u, v;
		};
		const float side = static_cast<float>(kLumSide);
		const Vertex quad[4] = {
			{ -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f },
			{ side - 0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f },
			{ -0.5f, side - 0.5f, 0.0f, 1.0f, 0.0f, 1.0f },
			{ side - 0.5f, side - 0.5f, 0.0f, 1.0f, 1.0f, 1.0f } };
		IDirect3DQuery9* const query = track->m_queries[slot];
		query->Issue(D3DISSUE_BEGIN);
		device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
		query->Issue(D3DISSUE_END);
		track->m_issuedAs[slot] = ++g_SlToneMapping_issues;
		track->m_used = g_SlToneMapping_issues;

		// what the engine had (its later draws set their declaration and streams themselves)
		device->SetTexture(kLumStage, 0);
		device->SetVertexShader(context.m_pVertexShader);
		device->SetPixelShader(context.m_pPixelShader);
		SlToneMapping_RestoreState(context, D3DRS_ZENABLE, D3DZB_FALSE);
		SlToneMapping_RestoreState(context, D3DRS_STENCILENABLE, FALSE);
		SlToneMapping_RestoreState(context, D3DRS_ALPHATESTENABLE, FALSE);
		SlToneMapping_RestoreState(context, D3DRS_CULLMODE, D3DCULL_NONE);
		SlToneMapping_RestoreState(context, D3DRS_FILLMODE, D3DFILL_SOLID);
		for (DWORD i = 0; i < 4; ++i)
		{
			if (i == 0 || targets[i] != 0)
			{
				device->SetRenderTarget(i, targets[i]);
			}
			if (targets[i] != 0)
			{
				targets[i]->Release();
			}
		}
		device->SetDepthStencilSurface(depth);
		if (depth != 0)
		{
			depth->Release();
		}
		device->SetViewport(&viewport);
		device->SetScissorRect(&scissor);
	}

	// Not from the original game. The final picture has 8 bits a colour, and the original rounds to them: a smooth sky or
	// a dark wall shows steps. These are the post material's passes 6 and 7 (7: with motion blur) as they are, from the
	// same constants and textures, with the rounding up or down spread over the pixels in a fixed pattern (interleaved
	// gradient noise) so that their average is the exact colour. Pure black and white stay as they are.
	// The motion blur mixes in the last frame, itself blurred, read a little towards the edges (three samples). The original
	// did so by a fixed share (75% at full strength) and distance at each frame, so its trail got shorter the higher the
	// frame rate. Here both follow the frame's time (blur.z, in 1/60 s): the distance in proportion, and a share that keeps
	// the trail's mean age, share / (1 - share) frames, the same time. At 60 frames a second they are the original's. blur.w
	// multiplies that age (the motionblur setting's level; 0 when the last frame was not blurred and left no history). The history is not dithered: the noise would build up in it.
	// The two after them are for an HDR screen (SlHdr.h). The picture is then a second, floating point target (with motion blur
	// it is the history itself), and the 8 bit one, with what is above white cut off, only shows the anti-aliasing the edges.
	// The brightness (that of the brightest colour) goes on as a straight line where the film curve flattens, and eases to the
	// screen's peak (SlHdrCurve.h). What it is more than the original's is multiplied into the original's colour, after the
	// grading table, so below the line's start the picture is the original's, and a flame has its yellow and white core.
	IDirect3DPixelShader9* g_SlComposite_programs[4] = { 0, 0, 0, 0 };
	int g_SlComposite_broken = 0;

	// the program of pass 6 (0) or 7 (1), for an HDR screen 2 more, or 0 when it can't be made (the material's own is left)
	IDirect3DPixelShader9* SlComposite_Get(IDirect3DDevice9* device, unsigned int program)
	{
		static const char kSource[] =
			"float4 grey : register(c37);\n"
			"float4 bloomScale : register(c38);\n"
			"float4 gradingMul : register(c42);\n"
			"float4 filmicA : register(c43);\n"
			"float4 filmicB : register(c44);\n"
			"float4 control : register(c45);\n"
			"float4 exposure : register(c48);\n"
			"float4 blur : register(c49);\n"
			"sampler2D scene : register(s0);\n"
			"sampler2D bloom : register(s1);\n"
			"sampler3D grading : register(s3);\n"
			"sampler2D last : register(s4);\n"
			"#ifdef HDR\n"
			"float4 knee : register(c220);\n"   // the line's start, its value and slope; the scale of the picture's units
			"float4 ease : register(c221);\n"   // where the easing begins, its room
			"float Most(float3 c) { return max(max(c.r, c.g), c.b); }\n"
			"float3 Film(float3 c)\n"
			"{\n"
			"	return ((c * (filmicA.x * c + grey.x) + grey.y) / (c * (filmicA.x * c + filmicA.y) + grey.z) - grey.w) / (filmicB.z + 0.001);\n"
			"}\n"
			"float4 Tone(float2 uv)\n"
			"{\n"
			"	float3 c = min(max(tex2D(scene, uv).rgb, 0), 65504);\n"
			"	float4 b = tex2D(bloom, uv);\n"
			"	c *= b.a;\n"
			"	float3 from = Most(c);\n"
			"	float more = max(knee.y + knee.z * (from.x - knee.x) - Film(from).x, 0) * step(knee.x, from.x);\n"
			"	float kept = 1 - exposure.z;\n"
			"	c = abs(Film(c) * kept + bloomScale.rgb * b.rgb);\n"
			"	float most = Most(c);\n"
			"	float gain = most > 0.0001 ? max((most + more * kept) / min(most, 1), 1) : 1;\n"
			"	c = exp2(log2(c) / control.w);\n"
			"	c = saturate(lerp(c, tex3D(grading, c).rgb, gradingMul.w));\n"
			"	float light = pow(Most(c), control.w) * gain;\n"
			"	gain *= light > ease.x ? (ease.x + ease.y * (1 - exp((ease.x - light) / ease.y))) / light : 1;\n"
			"	return float4(c * pow(gain, 1 / control.w) * knee.w, 1);\n"
			"}\n"
			"float4 Edges(float4 c)\n"
			"{\n"
			"	c.rgb = saturate(c.rgb / knee.w);\n"
			"	return float4(c.rgb, sqrt(dot(c.rgb, float3(0.299, 0.587, 0.114))));\n"
			"}\n"
			"#else\n"
			"float4 Tone(float2 uv)\n"
			"{\n"
			"	float3 c = min(max(tex2D(scene, uv).rgb, 0), 65504);\n"
			"	float4 b = tex2D(bloom, uv);\n"
			"	c *= b.a;\n"
			"	c = (c * (filmicA.x * c + grey.x) + grey.y) / (c * (filmicA.x * c + filmicA.y) + grey.z) - grey.w;\n"
			"	c /= filmicB.z + 0.001;\n"
			"	c -= exposure.z * c;\n"
			"	c += bloomScale.rgb * b.rgb;\n"
			"	c = exp2(log2(abs(c)) / control.w);\n"
			"	c = lerp(c, tex3D(grading, c).rgb, gradingMul.w);\n"
			"	return saturate(float4(c, sqrt(dot(c, float3(0.299, 0.587, 0.114)))));\n"
			"}\n"
			"#endif\n"
			"float4 Dither(float4 c, float2 pixel)\n"
			"{\n"
			"	float noise = frac(52.9829189 * frac(dot(floor(pixel), float2(0.06711056, 0.00583715))));\n"
			"	return float4(c.rgb + (noise - 0.5) * (0.998 / 255), c.a);\n"
			"}\n"
			"#ifdef MOTION_BLUR\n"
			"void main(float2 uv : TEXCOORD0, float2 at : TEXCOORD1, float2 pixel : VPOS, out float4 o0 : COLOR0, out float4 o1 : COLOR1)\n"
			"{\n"
			"	float4 c = Tone(uv);\n"
			"	float2 to = 0.5 - at;\n"
			"	float amount = saturate(length(to) * blur.x);\n"
			"	to *= blur.y * blur.z;\n"
			"	float4 past = (tex2D(last, at - 0.01 * to) + tex2D(last, at - 0.02 * to) + tex2D(last, at - 0.03 * to)) / 3;\n"
			"	float share = 0.75 * amount;\n"
			"	share *= blur.w;\n"
			"	share /= share + blur.z * (1 - 0.75 * amount);\n"
			"#ifdef HDR\n"
			"	o1 = share > 0 ? lerp(c, past, share) : c;\n"
			"	o0 = Edges(o1);\n"
			"#else\n"
			"	o1 = share > 0 ? lerp(c, saturate(past), share) : c;\n"
			"	o0 = Dither(o1, pixel);\n"
			"#endif\n"
			"}\n"
			"#elif defined(HDR)\n"
			"void main(float2 uv : TEXCOORD0, out float4 o0 : COLOR0, out float4 o1 : COLOR1)\n"
			"{\n"
			"	o1 = Tone(uv);\n"
			"	o0 = Edges(o1);\n"
			"}\n"
			"#else\n"
			"float4 main(float2 uv : TEXCOORD0, float2 pixel : VPOS) : COLOR0\n"
			"{\n"
			"	return Dither(Tone(uv), pixel);\n"
			"}\n"
			"#endif\n";
		if (g_SlComposite_broken != 0 || (SlSceneTonalBloomColourGradingTask::s_dither == 0 && program < 2))
		{
			return 0;
		}
		if (g_SlComposite_programs[program] == 0)
		{
			const D3D_SHADER_MACRO macros[] = { { "HDR", "1" }, { "MOTION_BLUR", "1" }, { 0, 0 }, { "HDR", "1" }, { 0, 0 } };
			const D3D_SHADER_MACRO* const chosen = program == 3 ? macros : program == 2 ? macros + 3 : program == 1 ? macros + 1 : 0;
			ID3DBlob* code = 0;
			ID3DBlob* errors = 0;
			if (D3DCompile(kSource, sizeof(kSource) - 1, 0, chosen, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
				device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_SlComposite_programs[program]) != D3D_OK)
			{
				g_SlComposite_programs[program] = 0;
				g_SlComposite_broken = 1;
			}
			if (errors != 0)
			{
				OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
				errors->Release();
			}
			if (code != 0)
			{
				code->Release();
			}
			(g_SlComposite_broken != 0 ? g_SlSceneShaders_statBroken : g_SlSceneShaders_statMade) |= 8;
		}
		return g_SlComposite_programs[program];
	}
}

// After a device reset: the read-back surfaces that are gone are made again
void SlSceneTonalBloomColourGradingTask::CreateReadbackSurfaces(SlRenderContext& context)
{
	for (unsigned int i = 0; i < kNumSurfaces; ++i)
	{
		if (m_surfaces[i] == 0)
		{
			context.m_pDevice->CreateRenderTarget(1, 1, D3DFMT_R32F, D3DMULTISAMPLE_NONE, 0, TRUE, &m_surfaces[i], 0);
		}
	}
}

// When the device is lost: the read-back surfaces are released
void SlSceneTonalBloomColourGradingTask::ReleaseReadbackSurfaces(SlRenderContext&)
{
	SlToneMapping_Release();  // not from the original game: its target and queries go before a reset
	for (unsigned int i = 0; i < kNumSurfaces; ++i)
	{
		if (m_surfaces[i] != 0)
		{
			m_surfaces[i]->Release();
			m_surfaces[i] = 0;
		}
	}
}

void SlSceneTonalBloomColourGradingTask::GetSampleOffsetsDownScale4x4(unsigned int width, unsigned int height, float* offsets)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	for (int y = 0; y < 4; ++y)
	{
		for (int x = 0; x < 4; ++x)
		{
			offsets[(y * 4 + x) * 4] = (static_cast<float>(x) - 1.5f) * tu;
			offsets[(y * 4 + x) * 4 + 1] = (static_cast<float>(y) - 1.5f) * tv;
		}
	}
}

void SlSceneTonalBloomColourGradingTask::GetSampleOffsetsDownScale3x3(unsigned int width, unsigned int height, float* offsets)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	for (int y = 0; y < 3; ++y)
	{
		for (int x = 0; x < 3; ++x)
		{
			offsets[(y * 3 + x) * 4] = (static_cast<float>(x) - 1.0f) * tu;
			offsets[(y * 3 + x) * 4 + 1] = (static_cast<float>(y) - 1.0f) * tv;
		}
	}
}

// the two dimensional normal distribution's density at (x, y)
float SlSceneTonalBloomColourGradingTask::GaussianDistribution(float x, float y, float rho)
{
	const float g = expf(-(x * x + y * y) / (rho * (rho + rho)));
	const float scale = 1.0f / sqrtf(static_cast<float>(kTwoPi * rho * rho));
	return scale * g;
}

void SlSceneTonalBloomColourGradingTask::GetSampleOffsetsDownScale2x2(unsigned int width, unsigned int height, float* offsets)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	for (int y = 0; y < 2; ++y)
	{
		for (int x = 0; x < 2; ++x)
		{
			offsets[(y * 2 + x) * 4] = (static_cast<float>(x) - 0.5f) * tu;
			offsets[(y * 2 + x) * 4 + 1] = (static_cast<float>(y) - 0.5f) * tv;
		}
	}
}

// Fifteen taps along `angle`: the centre and seven each way, weighted by the normal
// distribution (times `multiplier`). In the low quality mode neighbouring taps are paired (eight
// taps, each the sum of two weights at 0.8 of the further offset).
void SlSceneTonalBloomColourGradingTask::GetSampleOffsetsBloom(unsigned int width, unsigned int height, float angle, float* offsets, float* weights,
	float deviation, float multiplier)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	const float dx = cosf(angle);
	const float dy = sinf(angle);
	const float centre = GaussianDistribution(0.0f, 0.0f, deviation) * multiplier;
	weights[0] = centre;
	weights[1] = centre;
	weights[2] = centre;
	weights[3] = 1.0f;
	offsets[0] = 0.0f;
	offsets[1] = 0.0f;
	offsets[2] = 0.0f;
	offsets[3] = 0.0f;
	for (unsigned int i = 1; i < 8; ++i)
	{
		const float distance = static_cast<float>(i);
		const float weight = GaussianDistribution(distance, 0.0f, deviation) * multiplier;
		weights[i * 4] = weight;
		weights[i * 4 + 1] = weight;
		weights[i * 4 + 2] = weight;
		weights[i * 4 + 3] = 1.0f;
		offsets[i * 4] = distance * dx * tu;
		offsets[i * 4 + 1] = distance * dy * tv;
		offsets[i * 4 + 2] = 0.0f;
		offsets[i * 4 + 3] = 0.0f;
	}
	for (unsigned int i = 8; i < 15; ++i)
	{
		weights[i * 4] = weights[(i - 7) * 4];
		weights[i * 4 + 1] = weights[(i - 7) * 4 + 1];
		weights[i * 4 + 2] = weights[(i - 7) * 4 + 2];
		weights[i * 4 + 3] = weights[(i - 7) * 4 + 3];
		offsets[i * 4] = -offsets[(i - 7) * 4];
		offsets[i * 4 + 1] = -offsets[(i - 7) * 4 + 1];
		offsets[i * 4 + 2] = -offsets[(i - 7) * 4 + 2];
		offsets[i * 4 + 3] = -offsets[(i - 7) * 4 + 3];
	}
	if (s_bMultiViewportLowQualityEnabled != 0)
	{
		// neighbouring taps are paired: the weights added, the offset of one of the two pulled in
		weights[4] = weights[4] + weights[8];
		weights[5] = weights[5] + weights[9];
		weights[6] = weights[6] + weights[10];
		weights[7] = weights[7] + weights[11];
		offsets[4] = offsets[4] * 0.8f;
		offsets[5] = offsets[5] * 0.8f;
		offsets[6] = offsets[6] * 0.8f;
		offsets[7] = offsets[7] * 0.8f;
		weights[8] = weights[12] + weights[16];
		weights[9] = weights[13] + weights[17];
		weights[10] = weights[14] + weights[18];
		weights[11] = weights[15] + weights[19];
		offsets[8] = offsets[16] * 0.8f;
		offsets[9] = offsets[17] * 0.8f;
		offsets[10] = offsets[18] * 0.8f;
		offsets[11] = offsets[19] * 0.8f;
		weights[12] = weights[20] + weights[24];
		weights[13] = weights[21] + weights[25];
		weights[14] = weights[22] + weights[26];
		weights[15] = weights[23] + weights[27];
		offsets[12] = offsets[20] * 0.8f;
		offsets[13] = offsets[21] * 0.8f;
		offsets[14] = offsets[22] * 0.8f;
		offsets[15] = offsets[23] * 0.8f;
		weights[16] = weights[28] + weights[32];
		weights[17] = weights[29] + weights[33];
		weights[18] = weights[30] + weights[34];
		weights[19] = weights[31] + weights[35];
		offsets[16] = offsets[32] * 0.8f;
		offsets[17] = offsets[33] * 0.8f;
		offsets[18] = offsets[34] * 0.8f;
		offsets[19] = offsets[35] * 0.8f;
		weights[20] = weights[36] + weights[40];
		weights[21] = weights[37] + weights[41];
		weights[22] = weights[38] + weights[42];
		weights[23] = weights[39] + weights[43];
		offsets[20] = offsets[36] * 0.8f;
		offsets[21] = offsets[37] * 0.8f;
		offsets[22] = offsets[38] * 0.8f;
		offsets[23] = offsets[39] * 0.8f;
		weights[24] = weights[44] + weights[48];
		weights[25] = weights[45] + weights[49];
		weights[26] = weights[46] + weights[50];
		weights[27] = weights[47] + weights[51];
		offsets[24] = offsets[48] * 0.8f;
		offsets[25] = offsets[49] * 0.8f;
		offsets[26] = offsets[50] * 0.8f;
		offsets[27] = offsets[51] * 0.8f;
		weights[28] = weights[52] + weights[56];
		weights[29] = weights[53] + weights[57];
		weights[30] = weights[54] + weights[58];
		weights[31] = weights[55] + weights[59];
		offsets[28] = offsets[52] * 0.8f;
		offsets[29] = offsets[53] * 0.8f;
		offsets[30] = offsets[54] * 0.8f;
		offsets[31] = offsets[55] * 0.8f;
	}
}

// The scale for un-tone-mapping (key / luminance, inverted, times 2.5): the adapted luminance is
// copied into the next of the four lockable surfaces and the one copied three frames ago read
// back (clamped to +-10); if the copy fails the texture is read directly.
void SlSceneTonalBloomColourGradingTask::SetInverseToneMappingValue(SlRenderContext& context)
{
	float luminance = 1.0f;
	IDirect3DSurface9* const surface = m_adapted[m_adaptIndex]->m_platform.GetSurfaceLevel(context, 0, 0);
	bool readBack = true;
	if (surface != 0)
	{
		IDirect3DDevice9* const device = context.m_pDevice;
		const long result = device->StretchRect(surface, 0, m_surfaces[m_204], 0, D3DTEXF_NONE);
		m_204 = (m_204 + 1) & 3;
		surface->Release();
		if (result != 0)
		{
			SlTextureLock lock;
			const __int64 lockStart = SlFrameProfile_Active() != 0 ? SlFrameProfile_Now() : 0;
			m_adapted[m_adaptIndex]->m_platform.Lock(context, &lock, 0, 0, 2);
			if (lockStart != 0)
			{
				SlFrameProfile_AddRenderStall(SlFrameProfile_Now() - lockStart);
			}
			if (lock.m_pBits != 0)
			{
				luminance = *reinterpret_cast<const float*>(lock.m_pBits);
			}
			m_adapted[m_adaptIndex]->m_platform.Unlock(context, &lock, 0, 0);
			readBack = false;
		}
	}
	// (with no surface read back yet the starting value is used as it is)
	bool measured = true;
	if (readBack)
	{
		IDirect3DSurface9*& oldest = m_surfaces[m_204];
		if (oldest == 0)
		{
			measured = false;
		}
		else
		{
			// Not from the original game: the occlusion query's answer (SlToneMapping_Measure); until there is
			// one, the lock waits as in the original
			SlToneMappingTrack* const track = SlToneMapping_Find(this);
			if (track != 0)
			{
				SlToneMapping_Poll(*track);
			}
			if (track != 0 && track->m_readValid != 0)
			{
				luminance = track->m_read;
			}
			else
			{
				const __int64 lockStart = SlFrameProfile_Active() != 0 ? SlFrameProfile_Now() : 0;
				D3DLOCKED_RECT locked = { 0, 0 };
				if (oldest->LockRect(&locked, 0, 0) == 0 && locked.pBits != 0)
				{
					luminance = *static_cast<float*>(locked.pBits);
				}
				m_surfaces[m_204]->UnlockRect();
				if (lockStart != 0)
				{
					SlFrameProfile_AddRenderStall(SlFrameProfile_Now() - lockStart);
				}
			}
		}
	}
	if (measured)
	{
		if (!(luminance < 10.0f))
		{
			luminance = 10.0f;
		}
		else if (luminance <= -10.0f)
		{
			luminance = -10.0f;
		}
	}
	const float scale = m_key / (luminance + 0.01f);
	const float inverse = 1.0f / scale;
	SlModelLibrary::SetInverseToneMappingMul(context, inverse * 2.5f);
	SlDisplayWatch_Exposure(scale);
}

// The texture coordinates {u0, v0, u1, v1} of a source rectangle (left, top, right, bottom in
// texels), widened by a destination rectangle's margins.
void SlSceneTonalBloomColourGradingTask::GetTextureCoords(const TexturePtr& source, const IntRect* sourceRectangle, const TexturePtr& destination,
	const IntRect* destinationRectangle, float* coords)
{
	coords[0] = 0.0f;
	coords[1] = 0.0f;
	coords[2] = 1.0f;
	coords[3] = 1.0f;
	if (sourceRectangle != 0)
	{
		const float tu = 1.0f / static_cast<float>(source.Get()->m_width);
		const float tv = 1.0f / static_cast<float>(source.Get()->m_height);
		coords[0] = tu * static_cast<float>(sourceRectangle->m_left) + 0.0f;
		coords[1] = tv * static_cast<float>(sourceRectangle->m_top) + 0.0f;
		coords[2] = 1.0f - static_cast<float>(source.Get()->m_width - sourceRectangle->m_right) * tu;
		coords[3] = 1.0f - static_cast<float>(source.Get()->m_height - sourceRectangle->m_bottom) * tv;
	}
	if (destinationRectangle != 0)
	{
		const float tu = 1.0f / static_cast<float>(destination.Get()->m_width);
		const float tv = 1.0f / static_cast<float>(destination.Get()->m_height);
		coords[0] -= tu * static_cast<float>(destinationRectangle->m_left);
		coords[1] -= tv * static_cast<float>(destinationRectangle->m_top);
		coords[2] += static_cast<float>(destination.Get()->m_width - destinationRectangle->m_right) * tu;
		coords[3] += static_cast<float>(destination.Get()->m_height - destinationRectangle->m_bottom) * tv;
	}
}

// the Uncharted 2 filmic curve {A, B, C, D} at x, with the toe numerator E and denominator F
float SlSceneTonalBloomColourGradingTask::FilmicToneMap(float x, const SlColourf<0, 1, 2, 3>& curve, SlColourf<0, 1, 2, 3> toe)
{
	const float shoulder = curve[0];
	const float linear = curve[1];
	const float toeStrength = curve[3];
	return (x * (shoulder * x + curve[2] * linear) + toeStrength * toe[0]) / (x * (shoulder * x + linear) + toeStrength * toe[1]) - toe[0] / toe[1];
}

// The 13 taps within two steps (city block) of the centre, weighted by the normal distribution
// and normalised to `multiplier`. In the low quality mode only the centre and its four
// neighbours, the offsets turned and stretched for bilinear sampling.
void SlSceneTonalBloomColourGradingTask::GetSampleOffsetsGaussBlur5x5(unsigned int width, unsigned int height, float* offsets, float* weights,
	float multiplier)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	float total = 0.0f;
	unsigned int index = 0;
	for (int x = -2; x <= 2; ++x)
	{
		for (int y = -2; y <= 2; ++y)
		{
			const float fx = static_cast<float>(x);
			const float fy = static_cast<float>(y);
			if (fabsf(fy) + fabsf(fx) > 2.0f)
			{
				continue;
			}
			offsets[index * 4] = fx * tu;
			offsets[index * 4 + 1] = fy * tv;
			offsets[index * 4 + 2] = 0.0f;
			offsets[index * 4 + 3] = 0.0f;
			if (s_bMultiViewportLowQualityEnabled != 0)
			{
				if (1.0f < fabsf(fy) + fabsf(fx))
				{
					continue;
				}
				offsets[index * 4] = (fy * 0.35f + fx * 1.35f) * tu;
				offsets[index * 4 + 1] = (fy * 1.35f + fx * 0.35f) * tv;
			}
			const float weight = GaussianDistribution(fx, fy, 1.0f);
			weights[index * 4] = weight;
			weights[index * 4 + 1] = weight;
			weights[index * 4 + 2] = weight;
			weights[index * 4 + 3] = weight;
			total += weight;
			++index;
		}
	}
	for (unsigned int i = 0; i < index; ++i)
	{
		for (unsigned int c = 0; c < 4; ++c)
		{
			weights[i * 4 + c] *= multiplier / total;
		}
	}
}

void SlSceneTonalBloomColourGradingTaskDeviceListener::OnDeviceReset(SlRenderContext& context)
{
	if (m_pOwner != 0)
	{
		m_pOwner->CreateReadbackSurfaces(context);
	}
}

void SlSceneTonalBloomColourGradingTaskDeviceListener::OnDeviceLost(SlRenderContext& context)
{
	if (m_pOwner != 0)
	{
		m_pOwner->ReleaseReadbackSurfaces(context);
		SlAntiAliasing::ReleaseRenderTargetsForResize();  // not from the original game
		SlMotionVectors::ReleaseRenderTargetsForResize();
		SlRayTracedLighting::ReleaseRenderTargetsForResize();
		SlScreenShine::ReleaseRenderTargetsForResize();
		SlUpscaling::OnDeviceLost();
	}
}

// the colour grading texture replaced
void SlSceneTonalBloomColourGradingTask::SetColourGradeTexture(SlRenderContext&, const TexturePtr& texture)
{
	m_colourGrading = texture;
}

SlResPtr<SlTexture> SlSceneTonalBloomColourGradingTask::GetColourGradeTexture(SlRenderContext&) const
{
	return m_colourGrading;
}

void SlSceneTonalBloomColourGradingTask::ReleaseRenderTargetsForResize()
{
	SlToneMapping_Release();  // not from the original game
	SlAntiAliasing::ReleaseRenderTargetsForResize();  // not from the original game
	SlMotionVectors::ReleaseRenderTargetsForResize();
	SlRayTracedLighting::ReleaseRenderTargetsForResize();
	SlScreenShine::ReleaseRenderTargetsForResize();
	SlUpscaling::ReleaseRenderTargetsForResize();
	m_screenScene.Reset();
	m_solidScene.Reset();
	m_picture.Reset();
	m_brightBlur.Reset();
	m_composite[0] = m_brightBlur;
	m_history[1] = m_composite[0];
	m_history[0] = m_history[1];
	m_bloom[1] = m_history[0];
	m_bloom[0] = m_bloom[1];
	m_brightPass = m_bloom[0];
	m_quarter = m_brightPass;
	m_gBuffer2 = m_quarter;
	m_depth = m_gBuffer2;
	m_scene = m_depth;
	m_colourGrading = m_scene;
	for (unsigned int i = 0; i < kNumSurfaces; ++i)
	{
		IDirect3DSurface9*& surface = m_surfaces[i];
		if (surface != 0)
		{
			surface->Release();
			surface = 0;
		}
	}
	m_renderTarget.m_colour[0].m_texture.Reset();
}

void SlSceneTonalBloomColourGradingTask::SetTargets(SlRenderContext& context, const TexturePtr& scene, const TexturePtr& second, const TexturePtr& first,
	const TexturePtr& output, const TexturePtr& fourth)
{
	m_colourGrading = first;
	m_scene = scene;
	m_depth = second;
	m_gBuffer2 = fourth;
	// not in the original: the luminance and the bloom of a larger scene from it at the screen's size, so that they stay the same
	m_screenScene.Reset();
	if (m_sceneSize != kSlSceneSize_Screen)
	{
		m_screenScene = SlSceneTaskHelper_Platform::CreateRenderTarget(context, m_screenWidth, m_screenHeight,
			SlTextureFormat_A16B16G16R16F, 1, 0);
	}
	m_picture.Reset();
	if (m_sceneSize != kSlSceneSize_Upscaled && m_screenWidth != 0 && (m_scene.Get()->m_width != m_screenWidth || m_scene.Get()->m_height != m_screenHeight))
	{
		m_picture = SlSceneTaskHelper_Platform::CreateRenderTarget(context, m_scene.Get()->m_width, m_scene.Get()->m_height,
			SlHdr::IsChosen() ? SlTextureFormat_A16B16G16R16F : SlTextureFormat_A8R8G8B8, 1, 0);
	}
	const TexturePtr measured = m_sceneSize != kSlSceneSize_Screen ? m_screenScene : m_scene;
	unsigned int width = measured.Get()->m_width;
	width -= width & 7;
	m_width = width;
	unsigned int height = measured.Get()->m_height;
	height -= height & 7;
	m_height = height;
	m_quarter = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width >> 2, height >> 2, SlTextureFormat_A16B16G16R16F, 1, 0);
	SlSceneTaskHelper::TextureCreationParams creation[3];
	creation[0].m_width = m_width >> 2;
	creation[0].m_height = m_height >> 2;
	// not in the original (8 bits a colour): the bright parts' faint ends come through the blurs without steps
	creation[0].m_format = s_dither != 0 ? 13 : 1;
	creation[1].m_width = creation[0].m_width;
	creation[1].m_height = creation[0].m_height;
	creation[1].m_format = creation[0].m_format;
	TexturePtr made[3];
	SlSceneTaskHelper_Platform::CreateRenderTargets(context, 2, creation, made, 0);
	m_brightPass = made[0];
	m_brightBlur = made[1];
	creation[0].m_width = m_width >> 3;
	creation[0].m_height = m_height >> 3;
	creation[0].m_format = 13;
	creation[1].m_width = creation[0].m_width;
	creation[1].m_height = creation[0].m_height;
	creation[1].m_format = 13;
	SlSceneTaskHelper_Platform::CreateRenderTargets(context, 2, creation, m_bloom, 0);
	const SlTexture* const source = (m_sceneSize == kSlSceneSize_Upscaled ? m_screenScene : m_scene).Get();  // (upscaled: from here on the screen's size)
	for (unsigned int i = 0; i < 3; ++i)
	{
		creation[i].m_width = source->m_width;
		creation[i].m_height = source->m_height;
		creation[i].m_format = 1;
	}
	// not in the original (8 bits a colour): the small steps to the new picture at a high frame rate are not rounded away
	creation[0].m_format = s_dither != 0 || SlHdr::IsChosen() ? SlTextureFormat_A16B16G16R16F : 1;
	creation[1].m_format = creation[0].m_format;
	SlSceneTaskHelper_Platform::CreateRenderTargets(context, 2, creation, made, 0);
	m_history[0] = made[0];
	m_history[1] = made[1];
	m_historyDrawn = 0;
	SlSceneTaskHelper_Platform::CreateRenderTargets(context, 1, &creation[2], made, 0);
	m_composite[0] = made[0];
	m_output = output;
	m_renderTarget.m_colour[0].m_texture = output;
	m_204 = 0;
	for (unsigned int i = 0; i < kNumSurfaces; ++i)
	{
		context.m_pDevice->CreateRenderTarget(1, 1, D3DFMT_R32F, D3DMULTISAMPLE_NONE, 0, TRUE, &m_surfaces[i], 0);
	}
}

// A quad over the target (half a texel over, for Direct3D 9) as a strip of eight columns, with
// the texture coordinates of `rectangle` ({u0, v0, u1, v1}; the whole texture when null).
void SlSceneTonalBloomColourGradingTask::DrawFullScreenQuad(SlRenderContext& context, const TexturePtr& target, const float* rectangle)
{
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 18;
	params.m_indexCount = 48;
	params.m_declaration = m_declaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	float u0 = 0.0f;
	float v0 = 0.0f;
	float u1 = 1.0f;
	float v1 = 1.0f;
	if (rectangle != 0)
	{
		u0 = rectangle[0];
		v0 = rectangle[1];
		u1 = rectangle[2];
		v1 = rectangle[3];
	}
	float* vertices;
	unsigned short* indices;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	const float left = -1.0f - 1.0f / static_cast<float>(target.Get()->m_width);
	const float right = 1.0f - 1.0f / static_cast<float>(target.Get()->m_width);
	const float bottom = 1.0f / static_cast<float>(target.Get()->m_height) - 1.0f;
	const float top = 1.0f / static_cast<float>(target.Get()->m_height) + 1.0f;
	for (unsigned int row = 0; row <= 1; ++row)
	{
		const float y = (top - bottom) * static_cast<float>(row) + bottom;
		const float v = static_cast<float>(row) * (v0 - v1) + v1;
		for (unsigned int column = 0; column <= 8; ++column)
		{
			const float c = static_cast<float>(column);
			vertices[0] = c * (right - left) * 0.125f + left;
			vertices[1] = y;
			vertices[2] = c * (u1 - u0) * 0.125f + u0;
			vertices[3] = v;
			vertices += 4;
		}
	}
	for (unsigned short column = 1; column <= 8; ++column)
	{
		*indices++ = column;
		*indices++ = column - 1;
		*indices++ = column + 8;
		*indices++ = column;
		*indices++ = column + 8;
		*indices++ = column + 9;
	}
	platform->End(context);
}

// The scene tone mapped into the task's target: the scene, bloom, adapted luminance and the
// colour grading texture read, the filmic curve's constants, and the post material's
// pass `pass` (6, or 7 with motion blur). Mirrored windows flip the quad left to right.
void SlSceneTonalBloomColourGradingTask::FinalComposite(SlRenderContext& context, unsigned int pass, const SlViewport& viewport, const TexturePtr& scene,
	const TexturePtr& bloom, const TexturePtr& luminance, float)
{
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState point;
	point.SetMinFilter(SlTextureFilter_Point);
	point.SetMagFilter(SlTextureFilter_Point);
	point.SetMipFilter(SlTextureFilter_Point);
	point.SetAddressU(SlTextureAddress_Clamp);
	point.SetAddressV(SlTextureAddress_Clamp);
	SlSamplerState linear;
	linear.SetMinFilter(SlTextureFilter_Linear);
	linear.SetMagFilter(SlTextureFilter_Linear);
	linear.SetMipFilter(SlTextureFilter_Point);
	linear.SetAddressU(SlTextureAddress_Clamp);
	linear.SetAddressV(SlTextureAddress_Clamp);
	SlSamplerState grade;
	grade.SetMinFilter(SlTextureFilter_Linear);
	grade.SetMagFilter(SlTextureFilter_Linear);
	grade.SetMipFilter(SlTextureFilter_Point);
	grade.SetAddressU(SlTextureAddress_Clamp);
	grade.SetAddressV(SlTextureAddress_Clamp);
	grade.SetAddressW(SlTextureAddress_Clamp);
	m_post->SetTexture(context, 0, &scene);
	m_post->SetSamplerState(context, 0, point);
	m_post->SetTexture(context, 1, &bloom);
	m_post->SetSamplerState(context, 1, linear);
	m_post->SetTexture(context, 2, &luminance);
	m_post->SetSamplerState(context, 2, point);
	m_post->SetTexture(context, 3, &m_colourGrading);
	m_post->SetSamplerState(context, 3, grade);
	float* constants = m_post.Get()->LockConstants(context, 0);
	constants[16] = 0.0f;
	constants[17] = 0.0f;
	constants[20] = 0.0f;
	constants[21] = 0.0f;
	constants[148] = m_curve[1] * m_curve[2];    // B * C
	constants[149] = m_curve[3] * m_toe[0];      // D * E
	constants[150] = m_toe[1] * m_curve[3];      // F * D
	constants[151] = m_toe[0] / m_toe[1];        // E / F
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[152 + i] = m_exposure;
	}
	constants[168] = m_lum[0];
	constants[169] = m_lum[1];
	constants[170] = m_lum[2];
	constants[171] = m_lum[3];
	constants[172] = m_curve[0];
	constants[173] = m_curve[1];
	constants[174] = m_curve[2];
	constants[175] = m_curve[3];
	const float whiteScale = FilmicToneMap(m_toe[2], m_curve, m_toe);
	constants[176] = m_toe[0];
	constants[177] = m_toe[1];
	constants[178] = whiteScale;
	constants[179] = m_toe[3];
	constants[180] = m_grade[0];
	constants[192] = m_filter[0];
	constants[181] = m_grade[1];
	constants[193] = m_filter[1];
	constants[182] = m_grade[2];
	constants[194] = m_filter[2];
	constants[183] = m_grade[3];
	constants[195] = m_filter[3];
	m_post.Get()->UnlockConstants(0);
	m_post->Set(context, pass, 0);
	// not in the original: the same pass with its picture dithered
	IDirect3DPixelShader9* const dithered = SlComposite_Get(context.m_pDevice, (pass == 7 ? 1 : 0) + (m_hdr ? 2 : 0));
	if (dithered != 0)
	{
		context.m_pDevice->SetPixelShader(dithered);
	}
	if (m_hdr)
	{
		const SlHdrCurve::Film film = { m_curve[0], m_curve[1], m_curve[1] * m_curve[2], m_curve[3] * m_toe[0], m_toe[1] * m_curve[3], m_toe[0] / m_toe[1],
			whiteScale + 0.001f };
		const SlHdrCurve::Knee knee = SlHdrCurve::FindKnee(film);
		const float peak = SlHdr::GetPeak();
		const float from = SlHdrCurve::EaseFrom(peak);
		const float hdr[8] = { knee.m_from, knee.m_value, knee.m_slope, SlHdr::GetSceneScale(), from, peak - from, 0.0f, 0.0f };
		context.m_pDevice->SetPixelShaderConstantF(220, hdr, 2);
	}
	float coords[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
	if (SlRenderer::ms_bRequestFlipH != 0)
	{
		coords[0] = 1.0f;
		coords[2] = 0.0f;
	}
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		if (m_hdr)
		{
			state.m_bits.m_colourWriteMask1 = 0xF;
			state.m_bits2.m_colourWriteMask1 = 0;
			state.m_masks[1] |= SlRenderStateMask1_ColourWriteMask1;
		}
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, m_renderTarget.m_colour[0].m_texture, coords);
	if (dithered != 0)
	{
		context.m_pDevice->SetPixelShader(context.m_pPixelShader);
	}
	SlRenderStateManager::PopState(context, 1);
	m_post->Unset(context);
	SlRenderer::PopViewport(context);
}

// the scene filtered to a quarter of its size: four bilinear taps (pass 5 of the downscale
// material), the scene's centre only
void SlSceneTonalBloomColourGradingTask::Downsample4x4TextureFilter(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	float coords[4];
	const float* rectangle = 0;
	if (source.Get() == (m_sceneSize != kSlSceneSize_Screen ? m_screenScene : m_scene).Get())
	{
		IntRect sourceRectangle;
		sourceRectangle.m_left = (source.Get()->m_width - m_width) >> 1;
		sourceRectangle.m_top = (source.Get()->m_height - m_height) >> 1;
		sourceRectangle.m_right = m_width + sourceRectangle.m_left;
		sourceRectangle.m_bottom = m_height + sourceRectangle.m_top;
		GetTextureCoords(source, &sourceRectangle, destination, 0, coords);
		rectangle = coords;
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Linear);
		sampler.SetMagFilter(SlTextureFilter_Linear);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_downscale.Get()->SetTexture(context, 0, &source);
		m_downscale.Get()->SetSamplerState(context, 0, sampler);
	}
	float* constants = m_downscale.Get()->LockConstants(context, 0);
	GetSampleOffsetsDownScale2x2(source.Get()->m_width, source.Get()->m_height, constants);
	constants[64] = 1.0f / static_cast<float>(source.Get()->m_width);
	constants[65] = 1.0f / static_cast<float>(source.Get()->m_height);
	m_downscale.Get()->UnlockConstants(0);
	m_downscale.Get()->Set(context, 5, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, rectangle);
	SlRenderStateManager::PopState(context, 1);
	m_downscale.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// a quarter of the size: sixteen point taps (pass 1 of the downscale material)
void SlSceneTonalBloomColourGradingTask::Downsample4x4Texture(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	float coords[4];
	const float* rectangle = 0;
	if (source.Get() == m_scene.Get())
	{
		IntRect sourceRectangle;
		sourceRectangle.m_left = (source.Get()->m_width - m_width) >> 1;
		sourceRectangle.m_top = (source.Get()->m_height - m_height) >> 1;
		sourceRectangle.m_right = m_width + sourceRectangle.m_left;
		sourceRectangle.m_bottom = m_height + sourceRectangle.m_top;
		GetTextureCoords(source, &sourceRectangle, destination, 0, coords);
		rectangle = coords;
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_downscale.Get()->SetTexture(context, 0, &source);
		m_downscale.Get()->SetSamplerState(context, 0, sampler);
	}
	float* constants = m_downscale.Get()->LockConstants(context, 0);
	GetSampleOffsetsDownScale4x4(source.Get()->m_width, source.Get()->m_height, constants);
	m_downscale.Get()->UnlockConstants(0);
	m_downscale.Get()->Set(context, 1, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, rectangle);
	SlRenderStateManager::PopState(context, 1);
	m_downscale.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// the log luminance of a 3x3 neighbourhood (pass 2 of the downscale material)
void SlSceneTonalBloomColourGradingTask::SampleLuminanceInitial(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_downscale.Get()->SetTexture(context, 0, &source);
		m_downscale.Get()->SetSamplerState(context, 0, sampler);
	}
	float* constants = m_downscale.Get()->LockConstants(context, 0);
	GetSampleOffsetsDownScale3x3(source.Get()->m_width, source.Get()->m_height, constants);
	m_downscale.Get()->UnlockConstants(0);
	m_downscale.Get()->Set(context, 2, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_downscale.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// the average luminance from sixteen taps (pass 0 of the post material, with the filter values)
void SlSceneTonalBloomColourGradingTask::SampleLuminanceFinal(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_post.Get()->SetTexture(context, 0, &source);
		m_post.Get()->SetSamplerState(context, 0, sampler);
	}
	const TexturePtr none;          // slot 1 is emptied
	m_post.Get()->SetTexture(context, 1, &none);
	float* constants = m_post.Get()->LockConstants(context, 0);
	GetSampleOffsetsDownScale4x4(source.Get()->m_width, source.Get()->m_height, constants + 16);
	constants[192] = m_filter[0];
	constants[193] = m_filter[1];
	constants[194] = m_filter[2];
	constants[195] = m_filter[3];
	m_post.Get()->UnlockConstants(0);
	m_post.Get()->Set(context, 0, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_post.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// The adapted luminance moved from the last one towards the current at `rate` (pass 1 of the
// post material), written to `adapted` and, as the second target, `luminance`.
void SlSceneTonalBloomColourGradingTask::AdaptLuminance(SlRenderContext& context, const TexturePtr& lastAdapted, const TexturePtr& current, float rate,
	const TexturePtr& adapted, const TexturePtr& luminance)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = adapted;
	target.m_colour[1].m_texture = luminance;
	target.m_colour[1].m_flags = 2;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(adapted, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState point;
	point.SetMinFilter(SlTextureFilter_Point);
	point.SetMagFilter(SlTextureFilter_Point);
	point.SetMipFilter(SlTextureFilter_Point);
	point.SetAddressU(SlTextureAddress_Clamp);
	point.SetAddressV(SlTextureAddress_Clamp);
	m_post->SetTexture(context, 0, &lastAdapted);
	m_post->SetSamplerState(context, 0, point);
	m_post->SetTexture(context, 1, &current);
	m_post->SetSamplerState(context, 1, point);
	m_post->ClearTexture(context, adapted);
	m_post->ClearTexture(context, luminance);
	float* constants = m_post.Get()->LockConstants(context, 0);
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[144 + i] = rate;
	}
	const float whiteScale = FilmicToneMap(m_toe[2], m_curve, m_toe);
	constants[176] = m_toe[0];
	constants[177] = m_toe[1];
	constants[178] = whiteScale;
	constants[179] = m_toe[3];
	constants[180] = m_grade[0];
	constants[181] = m_grade[1];
	constants[182] = m_grade[2];
	constants[183] = m_grade[3];
	m_post.Get()->UnlockConstants(0);
	m_post->Set(context, 1, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	state.m_bits.m_colourWriteMask1 = 0xF;
	state.m_bits2.m_colourWriteMask1 = 0;
	state.m_masks[1] |= SlRenderStateMask1_ColourWriteMask1;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, adapted, 0);
	SlRenderStateManager::PopState(context, 1);
	m_post->Unset(context);
	SlRenderer::PopViewport(context);
}

// the parts above the threshold (pass 2 of the post material)
void SlSceneTonalBloomColourGradingTask::BrightPassFilter(SlRenderContext& context, const TexturePtr& source, const TexturePtr& luminance, float,
	const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState point;
	point.SetMinFilter(SlTextureFilter_Point);
	point.SetMagFilter(SlTextureFilter_Point);
	point.SetMipFilter(SlTextureFilter_Point);
	point.SetAddressU(SlTextureAddress_Clamp);
	point.SetAddressV(SlTextureAddress_Clamp);
	m_post->SetTexture(context, 0, &source);
	m_post->SetSamplerState(context, 0, point);
	m_post->SetTexture(context, 1, &luminance);
	m_post->SetSamplerState(context, 1, point);
	float* constants = m_post.Get()->LockConstants(context, 0);
	constants[156] = m_brightOffset;
	constants[157] = m_brightThreshold;
	constants[176] = m_toe[0];
	constants[192] = m_filter[0];
	constants[177] = m_toe[1];
	constants[193] = m_filter[1];
	constants[178] = m_toe[2];
	constants[194] = m_filter[2];
	constants[179] = m_toe[3];
	constants[195] = m_filter[3];
	m_post.Get()->UnlockConstants(0);
	m_post->Set(context, 2, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_post->Unset(context);
	SlRenderer::PopViewport(context);
}

// a 5x5 gaussian blur (pass 3 of the post material, 14 in the low quality mode)
void SlSceneTonalBloomColourGradingTask::GaussBlur5x5Texture(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	{
		const unsigned int filter = s_bMultiViewportLowQualityEnabled != 0 ? 2 : 1;
		SlSamplerState sampler;
		sampler.SetMinFilter(filter);
		sampler.SetMagFilter(filter);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_post.Get()->SetTexture(context, 0, &source);
		m_post.Get()->SetSamplerState(context, 0, sampler);
	}
	float* constants = m_post.Get()->LockConstants(context, 0);
	GetSampleOffsetsGaussBlur5x5(source.Get()->m_width, source.Get()->m_height, constants + 16, constants + 80, 1.0f);
	m_post.Get()->UnlockConstants(0);
	m_post.Get()->Set(context, s_bMultiViewportLowQualityEnabled != 0 ? 14 : 3, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_post.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// half the size, one bilinear tap (pass 4 of the downscale material)
void SlSceneTonalBloomColourGradingTask::Downsample2x2Texture(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Linear);
		sampler.SetMagFilter(SlTextureFilter_Linear);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_downscale.Get()->SetTexture(context, 0, &source);
		m_downscale.Get()->SetSamplerState(context, 0, sampler);
	}
	m_downscale.Get()->Set(context, 4, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_downscale.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// the bloom one way (`horizontal`, else up the screen): pass 4 of the post material, 15 in the
// low quality mode
void SlSceneTonalBloomColourGradingTask::BloomTexture(SlRenderContext& context, const TexturePtr& source, unsigned int horizontal,
	const TexturePtr& destination, float deviation, float multiplier)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	{
		const unsigned int filter = s_bMultiViewportLowQualityEnabled != 0 ? 2 : 1;
		SlSamplerState sampler;
		sampler.SetMinFilter(filter);
		sampler.SetMagFilter(filter);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_post.Get()->SetTexture(context, 0, &source);
		m_post.Get()->SetSamplerState(context, 0, sampler);
	}
	float* constants = m_post.Get()->LockConstants(context, 0);
	GetSampleOffsetsBloom(source.Get()->m_width, source.Get()->m_height, horizontal == 0 ? kHalfPi : 0.0f,
		constants + 16, constants + 80, deviation, multiplier);
	m_post.Get()->UnlockConstants(0);
	m_post.Get()->Set(context, s_bMultiViewportLowQualityEnabled != 0 ? 15 : 4, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_post.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// the other bloom direction, also reading the luminance (pass 16 of the post material, 17 in
// the low quality mode)
void SlSceneTonalBloomColourGradingTask::BloomTextureWithLuminance(SlRenderContext& context, const TexturePtr& source, const TexturePtr& luminance,
	unsigned int horizontal, const TexturePtr& destination, float deviation, float multiplier)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	{
		const unsigned int filter = s_bMultiViewportLowQualityEnabled != 0 ? 2 : 1;
		SlSamplerState sampler;
		sampler.SetMinFilter(filter);
		sampler.SetMagFilter(filter);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_post.Get()->SetTexture(context, 0, &source);
		m_post.Get()->SetSamplerState(context, 0, sampler);
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_post.Get()->SetTexture(context, 1, &luminance);
		m_post.Get()->SetSamplerState(context, 1, sampler);
	}
	float* constants = m_post.Get()->LockConstants(context, 0);
	GetSampleOffsetsBloom(source.Get()->m_width, source.Get()->m_height, horizontal == 0 ? kHalfPi : 0.0f,
		constants + 16, constants + 80, deviation, multiplier);
	m_post.Get()->UnlockConstants(0);
	m_post.Get()->Set(context, s_bMultiViewportLowQualityEnabled != 0 ? 17 : 16, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, destination, 0);
	SlRenderStateManager::PopState(context, 1);
	m_post.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

void SlSceneTonalBloomColourGradingTask::FinalCompositeWithMotionBlur(SlRenderContext& context, const TexturePtr& scene, const TexturePtr& bloom,
	const TexturePtr& luminance, float key)
{
	SlViewport viewport;
	SetupViewport(m_composite[0], viewport);
	SlRenderState state;
	state.m_bits.m_colourWriteMask1 = 0xF;
	state.m_bits2.m_colourWriteMask1 = 0;
	state.m_masks[1] |= SlRenderStateMask1_ColourWriteMask1;
	SlRenderStateManager::PushState(context, state, 1);
	float* constants = m_post.Get()->LockConstants(context, 0);
	constants[196] = m_motionBlurParams[0];
	constants[197] = m_motionBlurParams[1];
	constants[198] = m_motionBlurParams[2] * 0.5f;
	constants[199] = m_motionBlurParams[3];
	if (s_dither != 0)
	{
		// not in the original: the frame's time for the blur (SlComposite_Get), in the shutter times its strength is set for
		// (1/60 s); the original's pass reads neither
		const float kLeast = 0.01f;
		const float kShutterTime = 1.0f / 60.0f;
		const float shutters = SeTickRate::g_renderFrameDt / kShutterTime;
		constants[198] = shutters > kLeast ? shutters : kLeast;
		constants[199] = m_historyDrawn != 0 ? s_motionBlurLength : 0.0f;
	}
	constants[16] = 0.0f;
	constants[17] = 0.0f;
	m_post.Get()->UnlockConstants(0);
	{
		// not in the original (point): at a high frame rate the samples lie less than a pixel apart
		const SlTextureFilter filter = s_dither != 0 ? SlTextureFilter_Linear : SlTextureFilter_Point;
		SlSamplerState sampler;
		sampler.SetMinFilter(filter);
		sampler.SetMagFilter(filter);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_post.Get()->SetTexture(context, 4, &m_history[m_frameParity]);
		m_post.Get()->SetSamplerState(context, 4, sampler);
	}
	FinalComposite(context, 7, viewport, scene, bloom, luminance, key);
	SlRenderStateManager::PopState(context, 1);
}

void SlSceneTonalBloomColourGradingTask::ApplyFXAA(SlRenderContext& context, const TexturePtr& source, const TexturePtr& target, unsigned int version3)
{
	// the target, through the task's own viewport (bit 0 when the sizes differ)
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	if (target.Get()->m_width == m_viewport.m_width && target.Get()->m_height == m_viewport.m_height)
	{
		renderTarget.m_colour[0].m_flags &= ~1u;
	}
	else
	{
		renderTarget.m_colour[0].m_flags |= 1;
	}
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	const SlViewport viewport = m_viewport;
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	MaterialPtr material;
	if (version3 != 0)
	{
		sampler.SetMinFilter(SlTextureFilter_Linear);
		sampler.SetMagFilter(SlTextureFilter_Linear);
		sampler.SetMipFilter(SlTextureFilter_Linear);
		material = m_fxaa3;
	}
	else
	{
		sampler.SetMinFilter(SlTextureFilter_Anisotropic);
		sampler.SetMagFilter(SlTextureFilter_Anisotropic);
		sampler.SetMipFilter(SlTextureFilter_Linear);
		sampler.SetMaxAnisotropy(2);
		material = m_fxaa;
	}
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	material.Get()->SetTexture(context, 0, &source);
	material.Get()->SetSamplerState(context, 0, sampler);
	if (version3 != 0)
	{
		float* constants = material.Get()->LockConstants(context, 0);
		// not in the original: FXAASharp, the narrowest samples and the sharpest edges the program has
		const bool sharp = SlAntiAliasing::s_mode == kSlAntiAliasing_FXAASharp;
		float subpixel = 1.0f < m_fxaaSubpixel || sharp ? 1.0f : m_fxaaSubpixel;
		subpixel = subpixel < 0.0f ? 0.0f : subpixel;
		const float spread = subpixel * 0.33f + (1.0f - subpixel) * 0.5f;
		constants[0] = spread / static_cast<float>(source.Get()->m_width);
		constants[1] = spread / static_cast<float>(source.Get()->m_height);
		constants[2] = 2.0f / static_cast<float>(source.Get()->m_width);
		constants[3] = 2.0f / static_cast<float>(source.Get()->m_height);
		unsigned int sharpness = sharp ? 2 : m_fxaaSharpness;
		if (sharpness > 3)
		{
			sharpness = 3;
		}
		for (unsigned int i = 0; i < 4; ++i)
		{
			constants[4 + i] = g_SlSceneTonalBloomColourGradingTask_FXAASharpness[sharpness][i];
		}
	}
	else
	{
		float* constants = material.Get()->LockConstants(context, 0);
		constants[0] = 1.0f / static_cast<float>(source.Get()->m_width);
		constants[1] = 1.0f / static_cast<float>(source.Get()->m_height);
	}
	material.Get()->UnlockConstants(0);
	material.Get()->Set(context, 0, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		state.m_bits.m_stencilEnable = 0;
		state.m_bits2.m_stencilEnable = 0;
		state.m_masks[2] |= SlRenderStateMask2_StencilEnable;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, target, 0);
	SlRenderStateManager::PopState(context, 1);
	material.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

// a plain copy into the target through the task's viewport ("nofxaa")
void SlSceneTonalBloomColourGradingTask::ResolveToTarget(SlRenderContext& context, const TexturePtr& source, const TexturePtr& target)
{
	// the target, through the task's own viewport (bit 0 when the sizes differ)
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	if (target.Get()->m_width == m_viewport.m_width && target.Get()->m_height == m_viewport.m_height)
	{
		renderTarget.m_colour[0].m_flags &= ~1u;
	}
	else
	{
		renderTarget.m_colour[0].m_flags |= 1;
	}
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	const SlViewport viewport = m_viewport;
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	MaterialPtr material;
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	material = m_noFxaa;
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	material.Get()->SetTexture(context, 0, &source);
	material.Get()->SetSamplerState(context, 0, sampler);
	float* constants = material.Get()->LockConstants(context, 0);
	constants[0] = 1.0f / static_cast<float>(source.Get()->m_width);
	constants[1] = 1.0f / static_cast<float>(source.Get()->m_height);
	material.Get()->UnlockConstants(0);
	material.Get()->Set(context, 0, 0);
	{
		SlRenderState state;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullEnable;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
		state.m_bits.m_stencilEnable = 0;
		state.m_bits2.m_stencilEnable = 0;
		state.m_masks[2] |= SlRenderStateMask2_StencilEnable;
		SlRenderStateManager::PushState(context, state, 1);
	}
	DrawFullScreenQuad(context, target, 0);
	SlRenderStateManager::PopState(context, 1);
	material.Get()->Unset(context);
	SlRenderer::PopViewport(context);
}

void SlSceneTonalBloomColourGradingTask::Process(SlRenderContext& context, SlSceneManager*)
{
	// not in the original: the picture for an HDR screen, in the history's targets (SlComposite_Get)
	const bool motionBlur = m_motionBlur != 0 && s_bMultiViewportLowQualityEnabled == 0;
	m_hdr = SlHdr::IsOn() && SlComposite_Get(context.m_pDevice, motionBlur ? 3 : 2) != 0;
	const TexturePtr picture = !m_hdr ? m_composite[0] : m_history[motionBlur ? m_frameParity ^ 1 : 0];
	const unsigned int lastAdapted = m_adaptIndex;
	++m_adaptIndex;
	if (m_adaptIndex >= 3)
	{
		m_adaptIndex = 0;
	}
	SetInverseToneMappingValue(context);
	SlDisplay::BeginScene(context, 0);
	// not from the original game
	SlMotionPicture motion;
	const bool moved = SlMotionVectors::Draw(context, m_depth, m_scene, m_solidScene, motion);
	SlToneMapping_Measure(context, this, m_adapted[m_adaptIndex].Get());  // not from the original game
	{
		const TexturePtr scene = m_sceneSize == kSlSceneSize_Upscaled ? m_screenScene : m_scene;
		// not in the original: upscaled, the scene made the screen's size first
		if (m_sceneSize == kSlSceneSize_Upscaled)
		{
			SlUpscaling::Upscale(context, m_scene, moved ? &motion : 0, m_screenScene);
		}
		SlUpscaling::EndView();
		// not in the original: a larger scene averaged to the screen's size first
		if (m_sceneSize == kSlSceneSize_Larger)
		{
			IDirect3DSurface9* const from = scene.Get()->m_platform.GetSurfaceLevel(context, 0, 0);
			IDirect3DSurface9* const to = m_screenScene.Get()->m_platform.GetSurfaceLevel(context, 0, 0);
			context.m_pDevice->StretchRect(from, 0, to, 0, D3DTEXF_LINEAR);
			from->Release();
			to->Release();
		}
		Downsample4x4TextureFilter(context, m_sceneSize != kSlSceneSize_Screen ? m_screenScene : scene, m_quarter);
		SampleLuminanceInitial(context, m_quarter, m_lum64);
		Downsample4x4Texture(context, m_lum64, m_lum16);
		Downsample4x4Texture(context, m_lum16, m_lum4);
		SampleLuminanceFinal(context, m_lum4, m_lum1);
		// (a paused clock, rate 0, still adapts nothing)
		const float adaptRate = m_adaptRate > 0.0f && SlToneMapping_FromBlack(this) ? 1.0f : m_adaptRate;
		AdaptLuminance(context, m_adapted[lastAdapted], m_lum1, adaptRate,
			m_adapted[m_adaptIndex], m_luminance);
		BrightPassFilter(context, m_quarter, m_luminance, m_key, m_brightPass);
		GaussBlur5x5Texture(context, m_brightPass, m_brightBlur);
		Downsample2x2Texture(context, m_brightBlur, m_bloom[0]);
		GaussBlur5x5Texture(context, m_bloom[0], m_bloom[1]);
		BloomTexture(context, m_bloom[1], 1, m_bloom[0], 3.0f, 2.0f);
		BloomTextureWithLuminance(context, m_bloom[0], m_luminance, 0, m_bloom[1], 3.0f, 2.0f);
		if (m_motionBlur != 0 && s_bMultiViewportLowQualityEnabled == 0)
		{
			m_renderTarget.m_colour[0].m_texture = m_composite[0];
			m_renderTarget.m_colour[1].m_texture = m_history[m_frameParity ^ 1];
			m_renderTarget.m_colour[1].m_flags = 2;
			FinalCompositeWithMotionBlur(context, scene, m_bloom[1], m_luminance, m_key);
			m_renderTarget.m_colour[1].m_texture = TexturePtr();
			m_renderTarget.m_colour[1].m_flags = 0;
			m_historyDrawn = 1;
		}
		else
		{
			m_historyDrawn = 0;
			m_renderTarget.m_colour[0].m_texture = m_output;
			m_renderTarget.m_colour[0].m_flags = 2;
			m_renderTarget.m_colour[1].m_texture = TexturePtr();
			SlViewport viewport = m_viewport;
			m_renderTarget.m_colour[1].m_flags = 2;
			// (both ways lead to the same target here)
			if (m_fxaaOn != 0 && m_fxaaVersion < 2)
			{
				m_renderTarget.m_colour[0].m_texture = m_composite[0];
			}
			else
			{
				m_renderTarget.m_colour[0].m_texture = m_composite[0];
			}
			const SlTexture* const composite = m_composite[0].Get();
			const unsigned int width = composite->m_width;
			const unsigned int height = composite->m_height;
			viewport.m_x = 0;
			viewport.m_y = 0;
			viewport.m_width = static_cast<unsigned short>(width);
			viewport.m_height = static_cast<unsigned short>(height);
			viewport.m_minZ = 0.0f;
			viewport.m_maxZ = 1.0f;
			viewport.m_scissorX = 0;
			viewport.m_scissorY = 0;
			viewport.m_scissorWidth = static_cast<unsigned short>(width);
			viewport.m_scissorHeight = static_cast<unsigned short>(height);
			if (m_hdr)
			{
				m_renderTarget.m_colour[1].m_texture = picture;
			}
			FinalComposite(context, 6, viewport, scene, m_bloom[1], m_luminance,
				m_key);
			m_renderTarget.m_colour[1].m_texture = TexturePtr();
		}
	}
	// not in the original: without an upscaler a scene of another size is made the screen's last, after the anti-aliasing
	const SlViewport screen = m_viewport;
	const TexturePtr output = m_output;
	if (m_picture.Get() != 0)
	{
		m_output = m_picture;
		m_viewport.m_x = 0;
		m_viewport.m_y = 0;
		m_viewport.m_width = static_cast<unsigned short>(m_picture.Get()->m_width);
		m_viewport.m_height = static_cast<unsigned short>(m_picture.Get()->m_height);
		m_viewport.m_scissorX = 0;
		m_viewport.m_scissorY = 0;
		m_viewport.m_scissorWidth = m_viewport.m_width;
		m_viewport.m_scissorHeight = m_viewport.m_height;
	}
	// not in the original: the antialias setting's other modes; one that can't be drawn leaves the original's FXAA
	if (m_sceneSize == kSlSceneSize_Upscaled)
	{
		// (upscaling smooths the edges itself)
		if (!m_hdr || !SlAntiAliasing::Copy(context, picture, m_output, m_viewport, true))
		{
			ResolveToTarget(context, picture, m_output);
		}
		SlAntiAliasing::SetUsed(m_composite[0], kSlAntiAliasing_Off);
	}
	else if (m_fxaaOn != 0 && SlAntiAliasing::Apply(context, m_composite[0], m_depth, m_gBuffer2, m_output, m_viewport, m_hdr ? &picture : 0))
	{
	}
	else if (m_fxaaOn != 0 && (m_fxaaVersion < 2 || SlAntiAliasing::s_mode > kSlAntiAliasing_FXAA))
	{
		const bool sharp = SlAntiAliasing::s_mode == kSlAntiAliasing_FXAASharp;
		ApplyFXAA(context, m_composite[0], m_output, m_fxaaVersion == 0 || SlAntiAliasing::s_mode > kSlAntiAliasing_FXAA);
		SlAntiAliasing::SetUsed(m_composite[0], sharp ? kSlAntiAliasing_FXAASharp : kSlAntiAliasing_FXAA);
	}
	else
	{
		if (!m_hdr || !SlAntiAliasing::Copy(context, picture, m_output, m_viewport, true))
		{
			ResolveToTarget(context, picture, m_output);
		}
		SlAntiAliasing::SetUsed(m_composite[0], kSlAntiAliasing_Off);
	}
	m_viewport = screen;
	m_output = output;
	if (m_picture.Get() != 0 && !SlAntiAliasing::Copy(context, m_picture, m_output, m_viewport, m_hdr))
	{
		ResolveToTarget(context, m_picture, m_output);
	}
	KeepScene(context);
	SlDisplay::EndScene(context, 0);
	m_frameParity ^= 1;
}

// Not in the original: the picture is finished in the view, before the HUD (SlHdr::KeepScene)
void SlSceneTonalBloomColourGradingTask::KeepScene(SlRenderContext& context) const
{
	if (m_output.Get() != 0 && m_output.Get() == g_SlDefaultColourTarget.Get())
	{
		SlHdr::KeepScene(context, m_output.Get()->m_platform.m_pSurface, m_viewport);
	}
}

// Not in the original: what an effect after the last step draws the scene to first, for an HDR screen: a floating point target
// of the same size in place of an 8 bit one (two sizes are kept)
const TexturePtr& SlSceneTonalBloomColourGradingTask::GetEffectTarget(SlRenderContext& context, const TexturePtr& target)
{
	static TexturePtr s_targets[2];
	static unsigned int s_next = 0;
	if (!SlHdr::IsOn() || target.Get() == 0)
	{
		return target;
	}
	for (unsigned int i = 0; i < 2; ++i)
	{
		if (target.Get() == s_targets[i].Get() || (s_targets[i].Get() != 0 && s_targets[i].Get()->m_width == target.Get()->m_width &&
			s_targets[i].Get()->m_height == target.Get()->m_height))
		{
			return s_targets[i];
		}
	}
	TexturePtr& made = s_targets[s_next];
	s_next ^= 1;
	made = SlSceneTaskHelper_Platform::CreateRenderTarget(context, target.Get()->m_width, target.Get()->m_height, SlTextureFormat_A16B16G16R16F, 1, 0);
	return made.Get() != 0 ? made : target;
}

// the device listener taken out (and destroyed), then the members and the scene task
SlSceneTonalBloomColourGradingTask::~SlSceneTonalBloomColourGradingTask()
{
	SlToneMapping_Forget(this);  // not from the original game
	SlRenderDevice_RemoveListener(this);
}

int SlSceneTonalBloomColourGradingTask::Id() const
{
	return ClassId();
}

int SlSceneTonalBloomColourGradingTask::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneTonalBloomColourGradingTask::Id()) ||
		id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

// everything the task holds let go (the surfaces released)
void SlSceneTonalBloomColourGradingTask::OnRefCount0()
{
	SlToneMapping_Forget(this);  // not from the original game
	m_screenScene.Reset();
	m_declaration.Reset();
	m_downscale.Reset();
	m_downscaleBinding.Reset();
	m_post.Reset();
	m_postBinding.Reset();
	m_fxaaBinding.Reset();
	m_fxaa.Reset();
	m_fxaa3.Reset();
	m_noFxaa.Reset();
	m_lum64.Reset();
	m_lum16.Reset();
	m_lum4.Reset();
	m_lum1.Reset();
	for (unsigned int i = 0; i < kNumSurfaces; ++i)
	{
		if (m_surfaces[i] != 0)
		{
			m_surfaces[i]->Release();
			m_surfaces[i] = 0;
		}
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_adapted[i].Reset();
	}
	m_colourGrading.Reset();
	m_scene.Reset();
	m_depth.Reset();
	m_gBuffer2.Reset();
	m_quarter.Reset();
	m_brightPass.Reset();
	m_brightBlur.Reset();
	m_bloom[0].Reset();
	m_bloom[1].Reset();
	m_history[0].Reset();
	m_history[1].Reset();
	m_composite[0].Reset();
	m_composite[1].Reset();
	m_texture220.Reset();
	m_texture224.Reset();
	m_texture228.Reset();
	m_texture22C.Reset();
	m_noFxaaBinding.Reset();
	m_fxaa3Binding.Reset();
	m_output.Reset();
}

// The defaults: key 0.5, exposure 1, bright pass 50 / 1, adaptation 1/30, the filmic curve
// (0.22, 0.3, 0.1, 0.2, 0.01, 0.3, white 11.2), gamma 2.2, FXAA on (the fxaa3 version). A device listener
// is registered for the task, and it is named "FxaaBloomColrGrading".
SlSceneTonalBloomColourGradingTask::SlSceneTonalBloomColourGradingTask()
	: m_frameParity(0),
	m_adaptIndex(0),
	m_key(0.5f),
	m_exposure(1.0f),
	m_brightThreshold(50.0f),
	m_brightOffset(1.0f),
	m_bloomSettingA(0.0f),
	m_bloomSettingB(0.0f),
	m_adaptRate(0.033333335f),
	m_lum(0.0f, 0.0f, 0.0f, 0.0f),
	m_curve(0.22f, 0.3f, 0.1f, 0.2f),
	m_toe(0.01f, 0.3f, 11.2f, 1.0f),
	m_filter(1.0f, 20.0f, 0.0f, 0.0f),
	m_motionBlurParams(2.0f, 0.3f, 0.4f, 0.0f),
	m_colourBalance(1.0f, 1.0f, 1.0f, 1.0f),
	m_colourOffset(0.0f, 0.0f, 0.0f, 0.0f),
	m_grade(1.0f, 0.2f, 0.0f, 2.2f)
{
	m_hdr = false;
	m_fxaaSubpixel = 0.0f;
	m_fxaaOn = 1;
	m_unknown270 = 0;
	m_fxaaVersion = 0;
	m_fxaaSharpness = 0;
	m_pSelf = this;
	m_sceneSize = kSlSceneSize_Screen;  // not from the original game
	m_screenWidth = 0;
	m_screenHeight = 0;
	SlRenderDevice_AddListener<SlSceneTonalBloomColourGradingTaskDeviceListener>(this, this);
	m_name = "FxaaBloomColrGrading";
	for (unsigned int i = 0; i < kNumSurfaces; ++i)
	{
		m_surfaces[i] = 0;
	}
	OnRefCount0();
}

// The luminance targets (64x64, 16x16, 4x4 and two 1x1, R32F) cleared, the three adapted
// luminance targets made and cleared, the targets handed in, the quad declaration (a position and
// texture coordinates), the five materials, and the viewport and scissor over the output.
void SlSceneTonalBloomColourGradingTask::Init(SlRenderContext& context, const TexturePtr& scene, const TexturePtr& second, const TexturePtr& first,
	const TexturePtr& output, const TexturePtr& fourth)
{
	m_renderTarget.m_colour[0].m_flags = 0;
	m_lum64 = SlSceneTaskHelper_Platform::CreateRenderTarget(context, 64, 64, SlTextureFormat_R32F, 0, 1);
	m_lum16 = SlSceneTaskHelper_Platform::CreateRenderTarget(context, 16, 16, SlTextureFormat_R32F, 0, 1);
	m_lum4 = SlSceneTaskHelper_Platform::CreateRenderTarget(context, 4, 4, SlTextureFormat_R32F, 0, 1);
	m_lum1 = SlSceneTaskHelper_Platform::CreateRenderTarget(context, 1, 1, SlTextureFormat_R32F, 0, 1);
	m_luminance = SlSceneTaskHelper_Platform::CreateRenderTarget(context, 1, 1, SlTextureFormat_R32F, 0, 1);
	SlRenderTarget target;
	const SlRenderTargetClear clear;
	target.m_colour[0].m_texture = m_luminance;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	const SlTexture* const cleared = target.m_colour[0].m_texture.Get();
	const unsigned int clearedWidth = cleared->m_width;
	const unsigned int clearedHeight = cleared->m_height;
	viewport.m_x = 0;
	viewport.m_y = 0;
	viewport.m_width = static_cast<unsigned short>(clearedWidth);
	viewport.m_height = static_cast<unsigned short>(clearedHeight);
	viewport.m_minZ = 0.0f;
	viewport.m_maxZ = 1.0f;
	viewport.m_scissorX = 0;
	viewport.m_scissorY = 0;
	viewport.m_scissorWidth = static_cast<unsigned short>(clearedWidth);
	viewport.m_scissorHeight = static_cast<unsigned short>(clearedHeight);
	SlRenderer::PushViewport(context, viewport);
	SlRenderer_Platform::ClearRenderTarget(context, clear);
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_adapted[i] = SlSceneTaskHelper_Platform::CreateRenderTarget(context, 1, 1, SlTextureFormat_R32F, 0, 1);
		target.m_colour[0].m_texture = m_adapted[i];
		SlRenderer::SetRenderTarget(context, target, 0, 0);
		SlRenderer_Platform::ClearRenderTarget(context, clear);
	}
	SlRenderer::PopViewport(context);
	SetTargets(context, scene, second, first, output, fourth);
	m_declaration = SlVertexDeclaration_Create();
	SlVertexDeclaration* const declaration = m_declaration.Get();
	SlVertexAttribute* const elements = declaration->Open(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 8, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	declaration->Close(context);
	{
		m_downscale = SlMaterial2_Allocate();
		SlMaterial2* const made = m_downscale.Get();
		{
			const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<19>::Calc("downscale.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			made->Instance(context, found);
		}
		m_downscaleBinding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made->GetShader(context);
			m_downscaleBinding.Get()->Create(context, shader, m_declaration);
		}
		made->m_binding = m_downscaleBinding;
	}
	{
		m_post = SlMaterial2_Allocate();
		SlMaterial2* const made = m_post.Get();
		{
			const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<26>::Calc("scenepostprocess.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			made->Instance(context, found);
		}
		m_postBinding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made->GetShader(context);
			m_postBinding.Get()->Create(context, shader, m_declaration);
		}
		made->m_binding = m_postBinding;
	}
	{
		m_fxaa = SlMaterial2_Allocate();
		SlMaterial2* const made = m_fxaa.Get();
		{
			const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<14>::Calc("fxaa.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			made->Instance(context, found);
		}
		m_fxaaBinding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made->GetShader(context);
			m_fxaaBinding.Get()->Create(context, shader, m_declaration);
		}
		made->m_binding = m_fxaaBinding;
	}
	{
		m_fxaa3 = SlMaterial2_Allocate();
		SlMaterial2* const made = m_fxaa3.Get();
		{
			const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<15>::Calc("fxaa3.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			made->Instance(context, found);
		}
		m_fxaa3Binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made->GetShader(context);
			m_fxaa3Binding.Get()->Create(context, shader, m_declaration);
		}
		made->m_binding = m_fxaa3Binding;
	}
	{
		m_noFxaa = SlMaterial2_Allocate();
		SlMaterial2* const made = m_noFxaa.Get();
		{
			const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<16>::Calc("nofxaa.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			made->Instance(context, found);
		}
		m_noFxaaBinding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made->GetShader(context);
			m_noFxaaBinding.Get()->Create(context, shader, m_declaration);
		}
		made->m_binding = m_noFxaaBinding;
	}
	const unsigned int width = output.Get()->m_width;
	const unsigned int height = output.Get()->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
	m_motionBlur = 0;
	m_historyDrawn = 0;
}
