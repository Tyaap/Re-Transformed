#include "SlScreenShine.h"
#include "ExternalLibraries/dxvk/SlRayTracing.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRayTracedLighting.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlSceneCamera.h"
#include "SlSceneGBufferTask.h"
#include "SlScenePSSMTask.h"
#include <d3d9.h>
#include <d3dcompiler.h>

unsigned int SlScreenShine::s_enabled = 0;

namespace
{
	enum { kPart_Search, kPart_Show, kPart_Count };
	enum { kStatBit = 128 };  // its bit in g_SlSceneShaders_statMade and _statBroken
	enum { kFirstStage = 12, kStages = 4, kConstants = 8 };

	const float kFarthest = 2000.0f;  // how far a ray goes
	const float kMostShine = 0.4f;    // of what a surface shows, where its material shines in full (as with rays)

	// Both parts: where things are is relative to the eye, in the world's directions; a place on the screen goes from 0 to 1 at the pixels'
	// corners (at + texel is its middle, to read there).
	// Search: the ray in steps that grow, as the water's (WaterReflections.cpp), then the picture where it went behind something.
	// Where it meets nothing and ends in the sky the picture shows, that. It gives the colour times how sure it is, and that (-1: doesn't shine).
	// Show: those of the pixels around on the same surface together, in place of the cube map's part, as sure as they are.
	const char kSource[] =
		"sampler2D picture : register(s12);\n"
		"sampler2D depth : register(s13);\n"
		"sampler2D shine : register(s14);\n"
		"sampler2D found : register(s15);\n"
		"float4 forward : register(c0);\n"
		"float4 right : register(c1);\n"
		"float4 up : register(c2);\n"
		"float4 toX : register(c3);\n"
		"float4 toY : register(c4);\n"
		"float4 ahead : register(c5);\n"
		"float4 depths : register(c6);\n"   // the depth's scale (2), how far a ray goes, how much is shown
		"float4 texel : register(c7);\n"    // half a pixel, a pixel
		"float Distance(float2 at)\n"
		"{\n"
		"	return depths.y / (min(tex2Dlod(depth, float4(at + texel.xy, 0, 0)).r, 0.9999999) - depths.x);\n"
		"}\n"
		"float3 Direction(float2 at)\n"
		"{\n"
		"	return forward.xyz + right.xyz * (at.x * 2 - 1) - up.xyz * (at.y * 2 - 1);\n"
		"}\n"
		"float4 Written(float2 at)\n"
		"{\n"
		"	return tex2Dlod(shine, float4(at + texel.xy, 0, 0));\n"
		"}\n"
		"float3 Colour(float packed)\n"
		"{\n"
		"	float3 parts = float3(floor(packed / 65536), floor(packed / 256), packed);\n"
		"	parts.yz -= parts.xy * 256;\n"
		"	return parts / 255;\n"
		"}\n"
		// how much it shines, 0 where something else was drawn over it
		"float3 Share(float4 written, float3 to)\n"
		"{\n"
		"	float share = floor(written.w) / 512;\n"
		"	float near = 1 / (1 + length(to));\n"
		"	return share < 0.02 || abs(frac(written.w) - near) > 0.0005 + near * 0.01 ? 0 : Colour(written.y) * share;\n"
		"}\n"
		"#if PART == 0\n"
		"#define STEPS 32\n"
		"float3 Way(float packed)\n"
		"{\n"
		"	float high = floor(packed / 4096);\n"
		"	float2 at = float2(high, packed - high * 4096) / 4095 * 2 - 1;\n"
		"	float3 way = float3(at, 1 - abs(at.x) - abs(at.y));\n"
		"	way.xy = way.z < 0 ? (1 - abs(at.yx)) * (at >= 0 ? 1 : -1) : way.xy;\n"
		"	return normalize(way);\n"
		"}\n"
		// to the next point of the same surface, on the side whose distance is nearer
		"float3 Slope(float2 at, float away, float2 aside)\n"
		"{\n"
		"	float before = Distance(at - aside);\n"
		"	float after = Distance(at + aside);\n"
		"	float3 to = Direction(at) * away;\n"
		"	return abs(before - away) < abs(after - away) ? to - Direction(at - aside) * before : Direction(at + aside) * after - to;\n"
		"}\n"
		"float Edge(float2 at)\n"
		"{\n"
		"	float2 inside = saturate((1 - abs(at * 2 - 1)) * 6);\n"
		"	return inside.x * inside.y;\n"
		"}\n"
		"float4 main(float2 uv : TEXCOORD0) : COLOR\n"
		"{\n"
		"	float2 at = uv - texel.xy;\n"
		"	float away = Distance(at);\n"
		"	float3 from = Direction(at) * away;\n"
		"	float4 written = Written(at);\n"
		"	float4 result = float4(0, 0, 0, -1);\n"
		"	[branch] if (dot(Share(written, from), 1) > 0)\n"
		"	{\n"
		"		float3 way = Way(written.x);\n"
		"		float3 flat = normalize(cross(Slope(at, away, float2(texel.z, 0)), Slope(at, away, float2(0, texel.w))));\n"
		"		flat = dot(flat, from) > 0 ? -flat : flat;\n"
		"		way = normalize(way - flat * min(dot(way, flat), 0) * 2);\n"
		"		from += flat * (0.01 + away * 0.002);\n"
		"		float3 begin = float3(dot(toX.xyz, from), dot(toY.xyz, from), dot(ahead.xyz, from));\n"
		"		float3 along = float3(dot(toX.xyz, way), dot(toY.xyz, way), dot(ahead.xyz, way));\n"
		"		float reach = along.z < 0 ? min(depths.z, -0.9 * begin.z / along.z) : depths.z;\n"
		"		float3 end = begin + along * reach;\n"
		"		float3 start = float3(begin.xy / begin.z * float2(0.5, -0.5) + 0.5, 1 / begin.z);\n"
		"		float3 travel = float3(end.xy / end.z * float2(0.5, -0.5) + 0.5, 1 / end.z) - start;\n"
		"		float2 room = (travel.xy > 0 ? 1 - start.xy : start.xy) / max(abs(travel.xy), 1e-5);\n"
		"		float whole = saturate(min(room.x, room.y));\n"
		"		travel *= whole;\n"
		"		float before = 0;\n"
		"		float beforeDepth = begin.z;\n"
		"		float hit = 0;\n"
		"		float sure = 0;\n"
		"		[loop] for (int n = 1; n <= STEPS; ++n)\n"
		"		{\n"
		"			[branch] if (hit == 0)\n"
		"			{\n"
		"				float t = n / (float)STEPS;\n"
		"				t *= 0.2 + 0.8 * t;\n"
		"				float3 there = start + travel * t;\n"
		"				float rayDepth = 1 / there.z;\n"
		"				float stride = abs(rayDepth - beforeDepth);\n"
		"				float behind = rayDepth - Distance(there.xy);\n"
		"				[branch] if (behind > 0 && behind < 1 + 1.5 * stride)\n"
		"				{\n"
		"					float last = t;\n"
		"					[unroll] for (int r = 0; r < 5; ++r)\n"
		"					{\n"
		"						float middle = (before + last) * 0.5;\n"
		"						float3 between = start + travel * middle;\n"
		"						if (1 / between.z > Distance(between.xy)) last = middle; else before = middle;\n"
		"					}\n"
		"					there = start + travel * last;\n"
		"					sure = saturate(2 - (1 / there.z - Distance(there.xy)) / (0.25 + stride * 0.0625 + 0.01 / there.z));\n"
		"					hit = sure > 0 ? last : 0;\n"
		"				}\n"
		"				before = t;\n"
		"				beforeDepth = rayDepth;\n"
		"			}\n"
		"		}\n"
		"		float2 met = start.xy + travel.xy * hit;\n"
		// (a ray that comes back shows the side of a thing that can't be seen)
		"		sure *= saturate(1.5 + 2 * dot(way, normalize(from)));\n"
		"		[branch] if (hit == 0 && along.z > 0)\n"
		"		{\n"
		"			met = along.xy / along.z * float2(0.5, -0.5) + 0.5;\n"
		"			sure = tex2Dlod(depth, float4(met + texel.xy, 0, 0)).r >= 0.9999999 ? 1 : 0;\n"
		"		}\n"
		"		sure *= Edge(met);\n"
		"		result = 0;\n"
		"		[branch] if (sure > 0)\n"
		"		{\n"
		"			result = float4(min(tex2Dlod(picture, float4(met + texel.xy, 0, 0)).rgb, 4), 1) * sure;\n"
		"		}\n"
		"	}\n"
		"	return result;\n"
		"}\n"
		"#else\n"
		"float4 main(float2 uv : TEXCOORD0) : COLOR\n"
		"{\n"
		"	float2 at = uv - texel.xy;\n"
		"	float4 own = tex2Dlod(picture, float4(uv, 0, 0));\n"
		"	[branch] if (tex2Dlod(found, float4(uv, 0, 0)).w >= 0)\n"
		"	{\n"
		"		float away = Distance(at);\n"
		"		float4 written = Written(at);\n"
		"		float3 share = Share(written, Direction(at) * away);\n"
		"		float4 sum = 0;\n"
		"		float total = 0;\n"
		"		[loop] for (int y = -2; y <= 2; ++y)\n"
		"		{\n"
		"			[loop] for (int x = -2; x <= 2; ++x)\n"
		"			{\n"
		"				float2 beside = at + float2(x, y) * texel.zw;\n"
		"				float4 there = tex2Dlod(found, float4(beside + texel.xy, 0, 0));\n"
		"				float weight = there.w >= 0 && abs(Distance(beside) - away) < away * 0.02 ? exp(-(x * x + y * y) * 0.25) : 0;\n"
		"				sum += there * weight;\n"
		"				total += weight;\n"
		"			}\n"
		"		}\n"
		"		float3 without = max(own.rgb - Colour(written.z) * share, 0);\n"
		"		float3 with = lerp(without, sum.rgb / max(sum.w, 1e-4), min(share, 1) * depths.w);\n"
		"		own.rgb = lerp(own.rgb, with, saturate(sum.w / max(total, 1e-4)));\n"
		"	}\n"
		"	return own;\n"
		"}\n"
		"#endif\n";

	// for a size of picture
	struct Targets
	{
		unsigned int m_width;
		unsigned int m_height;
		IDirect3DTexture9* m_pShine;    // (SlRayTracedShine.h)
		IDirect3DTexture9* m_pFound;
		IDirect3DTexture9* m_pPicture;  // as it was
	};

	Targets g_targets[2];  // (a race's views, and another of some other size)
	IDirect3DPixelShader9* g_programs[kPart_Count];
	bool g_broken = false;

	// the view whose scene was last drawn
	unsigned int g_frame = 0;
	const SlTexture* g_depth = 0;
	float g_constants[kConstants][4];

	template <class T> void Release(T*& object)
	{
		if (object != 0)
		{
			object->Release();
			object = 0;
		}
	}

	void Release(Targets& targets)
	{
		Release(targets.m_pShine);
		Release(targets.m_pFound);
		Release(targets.m_pPicture);
		targets = Targets();
	}

	// (0 when they can't be made)
	Targets* FindTargets(IDirect3DDevice9* device, unsigned int width, unsigned int height)
	{
		for (Targets& targets : g_targets)
		{
			if (targets.m_pShine != 0 && targets.m_width == width && targets.m_height == height)
			{
				return &targets;
			}
		}
		Release(g_targets[1]);
		g_targets[1] = g_targets[0];
		Targets& targets = g_targets[0];
		targets = Targets();
		targets.m_width = width;
		targets.m_height = height;
		if (device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A32B32G32R32F, D3DPOOL_DEFAULT, &targets.m_pShine, 0) != D3D_OK ||
			device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &targets.m_pFound, 0) != D3D_OK ||
			device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &targets.m_pPicture, 0) != D3D_OK)
		{
			Release(targets);
			return 0;
		}
		return &targets;
	}

	bool MakePrograms(IDirect3DDevice9* device)
	{
		for (unsigned int part = 0; part < kPart_Count && !g_broken; ++part)
		{
			if (g_programs[part] != 0)
			{
				continue;
			}
			const D3D_SHADER_MACRO macros[] = { { "PART", part == kPart_Search ? "0" : "1" }, { 0, 0 } };
			ID3DBlob* code = 0;
			ID3DBlob* errors = 0;
			if (D3DCompile(kSource, sizeof(kSource) - 1, 0, macros, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
				device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_programs[part]) != D3D_OK)
			{
				g_programs[part] = 0;
				g_broken = true;
				OutputDebugStringA(errors != 0 ? static_cast<const char*>(errors->GetBufferPointer()) : "SlScreenShine: no program\n");
			}
			Release(errors);
			Release(code);
			(g_broken ? g_SlSceneShaders_statBroken : g_SlSceneShaders_statMade) |= kStatBit;
		}
		return !g_broken;
	}

	const D3DRENDERSTATETYPE kStates[] = { D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_ALPHATESTENABLE,
		D3DRS_ALPHABLENDENABLE, D3DRS_CULLMODE, D3DRS_FILLMODE, D3DRS_COLORWRITEENABLE, D3DRS_SRGBWRITEENABLE, D3DRS_SCISSORTESTENABLE };
	const DWORD kValues[] = { D3DZB_FALSE, FALSE, FALSE, FALSE, FALSE, D3DCULL_NONE, D3DFILL_SOLID, 0xF, FALSE, FALSE };
	const unsigned int kStateCount = sizeof(kStates) / sizeof(kStates[0]);

	void DrawPart(IDirect3DDevice9* device, unsigned int part, IDirect3DSurface9* target, const Targets& targets, IDirect3DTexture9* depth)
	{
		struct Vertex
		{
			float x, y, z, w, u, v;
		};
		IDirect3DTexture9* const textures[kStages] = { targets.m_pPicture, depth, targets.m_pShine, part == kPart_Show ? targets.m_pFound : 0 };
		device->SetTexture(kFirstStage + kStages - 1, 0);  // (it may be drawn to)
		device->SetRenderTarget(0, target);
		for (DWORD i = 0; i < kStages; ++i)
		{
			const DWORD stage = kFirstStage + i;
			device->SetTexture(stage, textures[i]);
			device->SetSamplerState(stage, D3DSAMP_MINFILTER, D3DTEXF_POINT);
			device->SetSamplerState(stage, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
			device->SetSamplerState(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
			device->SetSamplerState(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			device->SetSamplerState(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
			device->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, 0);
		}
		device->SetPixelShader(g_programs[part]);
		const float right = static_cast<float>(targets.m_width) - 0.5f;
		const float bottom = static_cast<float>(targets.m_height) - 0.5f;
		const Vertex quad[4] = {
			{ -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f },
			{ right, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f },
			{ -0.5f, bottom, 0.0f, 1.0f, 0.0f, 1.0f },
			{ right, bottom, 0.0f, 1.0f, 1.0f, 1.0f } };
		device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
	}
}

bool SlScreenShine::IsUsed()
{
	return s_enabled != 0 && !g_broken && (SlRayTracedLighting::s_reflections < 2 || !SlRayTracing_IsAvailable());
}

void SlScreenShine::BeginScene(SlRenderContext& context, const SlSceneGBufferTask& task)
{
	g_depth = 0;
	if (!IsUsed() || context.m_deviceLost != 0 || task.m_buffer0.Get() == 0 || task.m_buffer3.Get() != 0 || !MakePrograms(context.m_pDevice))
	{
		return;
	}
	Targets* const targets = FindTargets(context.m_pDevice, task.m_buffer0->m_width, task.m_buffer0->m_height);
	IDirect3DSurface9* surface = 0;
	if (targets != 0 && targets->m_pShine->GetSurfaceLevel(0, &surface) == D3D_OK)
	{
		context.m_pDevice->ColorFill(surface, 0, 0);
		context.m_pDevice->SetRenderTarget(3, surface);
		surface->Release();
		g_frame = SlDisplay::ms_uDisplayFrameID;
		g_depth = task.m_renderTarget.m_depth.Get();
	}
}

void SlScreenShine::SetView(const SlRenderContext& context, const SlSceneGBufferTask& task)
{
	if (g_depth == 0)
	{
		return;
	}
	const SlSimdMath::SlMatrix4& camera = context.m_inverseView;
	const SlSimdMath::SlMatrix4& projection = context.m_projection;  // (with the upscaler's jitter)
	const float x = 1.0f / projection.row[0][0];
	const float y = 1.0f / projection.row[1][1];
	for (unsigned int i = 0; i < 3; ++i)
	{
		const float ahead = -camera.row[2][i];
		g_constants[0][i] = camera.row[0][i] * projection.row[2][0] * x + camera.row[1][i] * projection.row[2][1] * y + ahead;
		g_constants[1][i] = camera.row[0][i] * x;
		g_constants[2][i] = camera.row[1][i] * y;
		// (the way back: a point's place on the screen from -1 to 1, times its distance)
		g_constants[3][i] = camera.row[0][i] * projection.row[0][0] - ahead * projection.row[2][0];
		g_constants[4][i] = camera.row[1][i] * projection.row[1][1] - ahead * projection.row[2][1];
		g_constants[5][i] = ahead;
	}
	const float nearest = task.m_sceneCamera.Get()->m_pCamera->m_near;
	const float farthest = task.m_sceneCamera.Get()->m_pCamera->m_far;
	g_constants[6][0] = farthest / (farthest - nearest);
	g_constants[6][1] = -nearest * farthest / (farthest - nearest);
	g_constants[6][2] = kFarthest;
	g_constants[6][3] = kMostShine;
}

void SlScreenShine::Draw(SlRenderContext& context, const SlSceneDeferredGIShadingTask& task)
{
	const SlTexture* const picture = task.m_renderTarget.m_colour[0].m_texture.Get();
	const SlTexture* const depth = task.m_renderTarget.m_depth.Get();
	if (g_depth == 0 || depth != g_depth || g_frame != SlDisplay::ms_uDisplayFrameID || picture == 0 || context.m_deviceLost != 0)
	{
		return;
	}
	g_depth = 0;
	IDirect3DDevice9* const device = context.m_pDevice;
	const Targets* const targets = FindTargets(device, picture->m_width, picture->m_height);
	if (targets == 0)
	{
		return;
	}
	IDirect3DSurface9* surfaces[3] = { };  // the picture, its copy, what is found
	IDirect3DTexture9* const textures[3] = { picture->m_platform.m_p2D, targets->m_pPicture, targets->m_pFound };
	bool complete = true;
	for (unsigned int i = 0; i < 3; ++i)
	{
		complete = complete && textures[i]->GetSurfaceLevel(0, &surfaces[i]) == D3D_OK;
	}
	if (complete && device->StretchRect(surfaces[0], 0, surfaces[1], 0, D3DTEXF_NONE) == D3D_OK)
	{
		IDirect3DSurface9* before[4] = { };
		for (DWORD i = 0; i < 4; ++i)
		{
			if (device->GetRenderTarget(i, &before[i]) != D3D_OK)
			{
				before[i] = 0;
			}
		}
		IDirect3DSurface9* beforeDepth = 0;
		if (device->GetDepthStencilSurface(&beforeDepth) != D3D_OK)
		{
			beforeDepth = 0;
		}
		D3DVIEWPORT9 viewport;
		device->GetViewport(&viewport);
		RECT scissor;
		device->GetScissorRect(&scissor);

		SlDisplay::BeginScene(context, 0);
		for (DWORD i = 1; i < 4; ++i)
		{
			if (before[i] != 0)
			{
				device->SetRenderTarget(i, 0);
			}
		}
		device->SetDepthStencilSurface(0);
		for (unsigned int i = 0; i < kStateCount; ++i)
		{
			device->SetRenderState(kStates[i], kValues[i]);
		}
		g_constants[7][0] = 0.5f / static_cast<float>(targets->m_width);
		g_constants[7][1] = 0.5f / static_cast<float>(targets->m_height);
		g_constants[7][2] = 1.0f / static_cast<float>(targets->m_width);
		g_constants[7][3] = 1.0f / static_cast<float>(targets->m_height);
		device->SetVertexShader(0);
		device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
		device->SetPixelShaderConstantF(0, g_constants[0], kConstants);
		DrawPart(device, kPart_Search, surfaces[2], *targets, depth->m_platform.m_p2D);
		DrawPart(device, kPart_Show, surfaces[0], *targets, depth->m_platform.m_p2D);

		// what the engine had (its draws set their declaration, streams and constants themselves)
		for (DWORD i = 0; i < kStages; ++i)
		{
			device->SetTexture(kFirstStage + i, 0);
		}
		device->SetVertexShader(context.m_pVertexShader);
		device->SetPixelShader(context.m_pPixelShader);
		for (unsigned int i = 0; i < kStateCount; ++i)
		{
			device->SetRenderState(kStates[i], context.m_renderStates[kStates[i]]);
		}
		for (DWORD i = 0; i < 4; ++i)
		{
			if (i == 0 || before[i] != 0)
			{
				device->SetRenderTarget(i, before[i]);
			}
			Release(before[i]);
		}
		device->SetDepthStencilSurface(beforeDepth);
		Release(beforeDepth);
		device->SetViewport(&viewport);
		device->SetScissorRect(&scissor);
		SlDisplay::EndScene(context, 0);
	}
	for (IDirect3DSurface9*& surface : surfaces)
	{
		Release(surface);
	}
}

void SlScreenShine::ReleaseRenderTargetsForResize()
{
	g_depth = 0;
	Release(g_targets[0]);
	Release(g_targets[1]);
}
