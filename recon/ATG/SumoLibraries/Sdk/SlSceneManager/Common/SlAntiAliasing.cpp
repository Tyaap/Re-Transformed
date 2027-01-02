#include "SlAntiAliasing.h"
#include "SlScenePSSMTask.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlHdr.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlSceneManager/PcDx9/SlTextureFormat.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include <d3dcompiler.h>
#include <windows.h>
#include <d3d9.h>
#include <string>
#include <string.h>

// Not in the original game. CMAA and SMAA are three or four passes over the tone mapped picture: the edges between
// pixels, how far each edge's pixels blend with their neighbours (the weights), and the blend. The two work targets
// (edges and weights) are shared by every view of the same size. SMAA is the authors' own source and tables, kept whole
// in recon\ExternalLibraries\smaa and linked in as resources; the CMAA here is written after Intel's, its edges' ends
// looked for from each pixel (Direct3D 9 can't write to a pixel other than its own). The stages are past the eight the
// context caches, and the states and programs changed are put back, so the engine's are left as they were.

unsigned int SlAntiAliasing::s_mode = kSlAntiAliasing_SMAA;
unsigned int SlAntiAliasing::s_statUsed = 0;
unsigned int SlAntiAliasing::s_statWidth = 0;
unsigned int SlAntiAliasing::s_statHeight = 0;

namespace
{
	enum { kStage0 = 13, kStage1 = 14, kStage2 = 15 };
	enum { kStatBit = 4 };  // its bit in g_SlSceneShaders_statMade and _statBroken

	enum Program
	{
		kProgram_Copy,
		kProgram_CmaaStrengths,
		kProgram_CmaaEdges,
		kProgram_CmaaWeights,
		kProgram_SmaaEdges,
		kProgram_SmaaWeights,
		kProgram_Blend,
		kProgram_Fxaa,
		kProgram_FxaaSharp,
		kProgram_Count
	};

	struct ProgramSource
	{
		const char* m_name;
		const char* m_body;
	};

	// the corners carry the source's size: (1 / width, 1 / height, width, height), SMAA's SMAA_RT_METRICS
	const char kVertexSource[] =
		"struct Out { float4 pos : POSITION; float2 uv : TEXCOORD0; float4 metrics : TEXCOORD1; };\n"
		"Out main(float4 pos : POSITION, float2 uv : TEXCOORD0, float4 metrics : TEXCOORD1)\n"
		"{\n"
		"	Out o; o.pos = pos; o.uv = uv; o.metrics = metrics; return o;\n"
		"}\n";

	// before SMAA.hlsl, in every program: the threshold of its high preset with the search lengths of its ultra one
	const char kSmaaSettings[] =
		"static float4 g_metrics;\n"
		"#define SMAA_RT_METRICS g_metrics\n"
		"#define SMAA_HLSL_3\n"
		"#define SMAA_THRESHOLD 0.1\n"
		"#define SMAA_MAX_SEARCH_STEPS 32\n"
		"#define SMAA_MAX_SEARCH_STEPS_DIAG 16\n"
		"#define SMAA_CORNER_ROUNDING 25\n"
		"sampler2D map0 : register(s13);\n"
		"sampler2D map1 : register(s14);\n"
		"sampler2D map2 : register(s15);\n";

#define FXAA_BODY(spread) \
			"float Light(float2 uv, float x, float y) { return tex2Dlod(map0, float4(uv + float2(x, y) * g_metrics.xy, 0, 0)).a; }\n" \
			"float4 At(float2 uv) { return tex2Dlod(map1, float4(uv, 0, 0)); }\n" \
			"float LightAt(float2 uv) { return tex2Dlod(map0, float4(uv, 0, 0)).a; }\n" \
			"float4 Pixel(float2 uv)\n" \
			"{\n" \
			"	float nw = Light(uv, -0.5, -0.5);\n" \
			"	float ne = Light(uv, 0.5, -0.5) + 1.0 / 384;\n" \
			"	float sw = Light(uv, -0.5, 0.5);\n" \
			"	float se = Light(uv, 0.5, 0.5);\n" \
			"	float m = LightAt(uv);\n" \
			"	float most = max(max(nw, sw), max(ne, se));\n" \
			"	float least = min(min(nw, sw), min(ne, se));\n" \
			"	float2 turn = float2(sw - ne + se - nw, sw - ne - se + nw);\n" \
			"	float2 along = turn / max(length(turn), 1e-6);\n" \
			"	float2 close = along * " spread " * g_metrics.xy;\n" \
			"	float2 away = clamp(along / max(min(abs(along.x), abs(along.y)) * 8, 1e-6), -2, 2) * 2 * g_metrics.xy;\n" \
			"	float4 a = 0.5 * (At(uv - close) + At(uv + close));\n" \
			"	float4 b = 0.5 * a + 0.25 * (At(uv - away) + At(uv + away));\n" \
			"	float light = 0.25 * (LightAt(uv - close) + LightAt(uv + close) + LightAt(uv - away) + LightAt(uv + away));\n" \
			"	float4 c = light < least || light > most ? a : b;\n" \
			"	return max(most, m) - min(least, m) < max(0.05, most * 0.125) ? At(uv) : c;\n" \
			"}\n"

	const ProgramSource kPrograms[kProgram_Count] =
	{
		// a point between pixels, read linearly: the average of the four round it
		{ "Copy",
			"float4 Pixel(float2 uv) { return tex2D(map0, uv); }\n" },

		// how much a pixel differs from the one on its left (r) and the one above (g)
		{ "CmaaStrengths",
			"float4 Pixel(float2 uv)\n"
			"{\n"
			"	const float3 weights = float3(0.299, 0.587, 0.114);\n"
			"	float3 c = tex2D(map0, uv).rgb;\n"
			"	float3 l = tex2D(map0, uv - float2(g_metrics.x, 0)).rgb;\n"
			"	float3 t = tex2D(map0, uv - float2(0, g_metrics.y)).rgb;\n"
			"	return float4(dot(abs(c - l), weights), dot(abs(c - t), weights), 0, 0);\n"
			"}\n" },

		// the edges kept: those that stand out from the six touching or beside them
		{ "CmaaEdges",
			"float2 At(float2 uv, float x, float y) { return tex2D(map0, uv + float2(x, y) * g_metrics.xy).rg; }\n"
			"float4 Pixel(float2 uv)\n"
			"{\n"
			"	float2 c = At(uv, 0, 0);\n"
			"	float2 l = At(uv, -1, 0);\n"
			"	float2 t = At(uv, 0, -1);\n"
			"	float2 r = At(uv, 1, 0);\n"
			"	float2 b = At(uv, 0, 1);\n"
			"	float2 beside = max(float2(l.r, t.g), float2(r.r, b.g));\n"
			"	float2 average = (float2(l.r + r.r, t.g + b.g) + float2(c.g + l.g + b.g + At(uv, -1, 1).g,\n"
			"		c.r + t.r + r.r + At(uv, 1, -1).r)) / 6.0;\n"
			"	float2 kept = step(0.07 + 0.35 * average, c) * step(0.5 * beside, c);\n"
			"	return float4(kept, 0, 0);\n"
			"}\n" },

		// A run of edges whose two ends turn opposite ways (a Z) is a step of a slanted line: the line is taken to go from
		// half a pixel on one side at one end to half a pixel on the other at the other end, and a pixel blends with the
		// one across the edge by the area the line cuts off it. Any other shape is left alone.
		{ "CmaaWeights",
			"float Edge(float2 uv, float2 mask) { return dot(tex2Dlod(map0, float4(uv, 0, 0)).rg, mask); }\n"
			"// how many more edges the run has that way, up to 48 (two at a time, read between the two)\n"
			"float Reach(float2 uv, float2 along, float2 mask)\n"
			"{\n"
			"	float reach = 0;\n"
			"	[loop] for (int i = 0; i < 24; ++i)\n"
			"	{\n"
			"		if (Edge(uv + along * (reach + 1.5), mask) < 0.75)\n"
			"		{\n"
			"			reach += step(0.5, Edge(uv + along * (reach + 1), mask));\n"
			"			break;\n"
			"		}\n"
			"		reach += 2;\n"
			"	}\n"
			"	return reach;\n"
			"}\n"
			"// the area over the line from a to b across one pixel\n"
			"float Over(float a, float b)\n"
			"{\n"
			"	float high = max(a, b);\n"
			"	float low = min(a, b);\n"
			"	return low >= 0 ? 0.5 * (a + b) : (high <= 0 ? 0 : 0.5 * high * high / (high - low));\n"
			"}\n"
			"// the weights of this pixel and of the one across the edge\n"
			"float2 Step(float2 uv, float2 along, float2 across, float2 mask)\n"
			"{\n"
			"	float before = Reach(uv, -along, mask);\n"
			"	float after = Reach(uv, along, mask);\n"
			"	float2 first = uv - along * before;\n"
			"	float2 last = uv + along * (after + 1);\n"
			"	float start = 0.5 * (Edge(first - across, mask.yx) - Edge(first, mask.yx));\n"
			"	float end = 0.5 * (Edge(last - across, mask.yx) - Edge(last, mask.yx));\n"
			"	float run = before + after + 1;\n"
			"	float a = lerp(start, end, before / run);\n"
			"	float b = lerp(start, end, (before + 1) / run);\n"
			"	return start * end < 0 ? float2(Over(-a, -b), Over(a, b)) : 0;\n"
			"}\n"
			"float4 Pixel(float2 uv)\n"
			"{\n"
			"	float4 weights = 0;\n"
			"	float2 e = tex2Dlod(map0, float4(uv, 0, 0)).rg;\n"
			"	float2 right = float2(g_metrics.x, 0);\n"
			"	float2 down = float2(0, g_metrics.y);\n"
			"	[branch] if (e.g > 0.5) weights.rg = Step(uv, right, down, float2(0, 1));\n"
			"	[branch] if (e.r > 0.5) weights.ba = Step(uv, down, right, float2(1, 0));\n"
			"	return weights;\n"
			"}\n" },

		// SMAA's colour edges, with a threshold of half its own where the depth or the normals break and half as much again
		// as its own inside a surface, so outlines are found in little contrast and textures stay sharp. A flat surface's
		// depth (1 / distance, scaled) is a plane on the screen: a break is where it goes off the plane from both sides.
		{ "SmaaEdges",
			"float Colour(float3 c, float2 uv, float x, float y)\n"
			"{\n"
			"	float3 d = abs(c - tex2D(map0, uv + float2(x, y) * g_metrics.xy).rgb);\n"
			"	return max(max(d.r, d.g), d.b);\n"
			"}\n"
			"float Depth(float2 uv, float x, float y) { return 1.0 - tex2D(map1, uv + float2(x, y) * g_metrics.xy).r; }\n"
			"float3 Normal(float2 uv, float x, float y) { return tex2D(map2, uv + float2(x, y) * g_metrics.xy).rgb; }\n"
			"float4 Pixel(float2 uv)\n"
			"{\n"
			"	float depth = Depth(uv, 0, 0);\n"
			"	float2 next = float2(Depth(uv, -1, 0), Depth(uv, 0, -1));\n"
			"	float2 past = float2(Depth(uv, -2, 0), Depth(uv, 0, -2));\n"
			"	float2 back = float2(Depth(uv, 1, 0), Depth(uv, 0, 1));\n"
			"	float2 off = min(abs(next - (2 * depth - back)), abs(depth - (2 * next - past)));\n"
			"	float2 breaks = step(0.02 * max(max(next, depth), 1e-7), off);\n"
			"	float3 n = Normal(uv, 0, 0);\n"
			"	float2 turns = float2(dot(abs(n - Normal(uv, -1, 0)), 1), dot(abs(n - Normal(uv, 0, -1)), 1));\n"
			"	breaks = max(breaks, step(0.5, turns));\n"
			"	float3 c = tex2D(map0, uv).rgb;\n"
			"	float2 delta = float2(Colour(c, uv, -1, 0), Colour(c, uv, 0, -1));\n"
			"	float2 edges = step(SMAA_THRESHOLD * lerp(1.5, 0.5, breaks), delta);\n"
			"	float2 most = max(delta, float2(Colour(c, uv, 1, 0), Colour(c, uv, 0, 1)));\n"
			"	most = max(most, float2(Colour(c, uv, -2, 0), Colour(c, uv, 0, -2)));\n"
			"	edges *= step(max(most.x, most.y), SMAA_LOCAL_CONTRAST_ADAPTATION_FACTOR * delta);\n"
			"	return float4(edges, 0, 0);\n"
			"}\n" },

		{ "SmaaWeights",
			"float4 Pixel(float2 uv)\n"
			"{\n"
			"	float2 at;\n"
			"	float4 offset[3];\n"
			"	SMAABlendingWeightCalculationVS(uv, at, offset);\n"
			"	return SMAABlendingWeightCalculationPS(uv, at, offset, map0, map1, map2, 0);\n"
			"}\n" },

		// both modes' blend: a pixel with its neighbours across its horizontal or its vertical edges, the heavier of the two
		{ "Blend",
			"float4 Pixel(float2 uv)\n"
			"{\n"
			"	float4 offset;\n"
			"	SMAANeighborhoodBlendingVS(uv, offset);\n"
			"	return SMAANeighborhoodBlendingPS(uv, offset, map0, map1);\n"
			"}\n" },

		// The original's FXAA modes for an HDR screen: FXAA 3.11's short program (Timothy Lottes, public domain), with the
		// original's settings. The brightness in the picture's alpha finds the edge, the colours come from the HDR picture.
		{ "Fxaa", FXAA_BODY("0.5") },
		{ "FxaaSharp", FXAA_BODY("0.33") },
	};

	const char kPixelMain[] =
		"float4 main(float2 uv : TEXCOORD0, float4 metrics : TEXCOORD1) : COLOR { g_metrics = metrics; return Pixel(uv); }\n";

	IDirect3DVertexShader9* g_vertexShader = 0;
	IDirect3DPixelShader9* g_programs[kProgram_Count];
	int g_broken[kProgram_Count];  // can't be made: not tried again
	IDirect3DTexture9* g_areaTexture = 0;
	IDirect3DTexture9* g_searchTexture = 0;

	// the work targets of one picture size
	enum { kMostSizes = 4 };
	struct WorkTargets
	{
		unsigned int m_width;
		unsigned int m_height;
		unsigned int m_used;  // g_uses when last used
		IDirect3DTexture9* m_textures[2];
	};
	WorkTargets g_targets[kMostSizes];
	unsigned int g_uses = 0;

	template <typename T> void Release(T*& object)
	{
		if (object != 0)
		{
			object->Release();
			object = 0;
		}
	}

	// a file linked into the game (ASN_App.rc)
	const char* GetFile(const char* name, unsigned int* size)
	{
		const HRSRC found = FindResourceA(0, name, MAKEINTRESOURCEA(10));
		const HGLOBAL loaded = found != 0 ? LoadResource(0, found) : 0;
		*size = loaded != 0 ? SizeofResource(0, found) : 0;
		return loaded != 0 ? static_cast<const char*>(LockResource(loaded)) : 0;
	}

	bool MakeProgram(IDirect3DDevice9* device, Program program)
	{
		if (g_programs[program] != 0)
		{
			return true;
		}
		if (g_broken[program] != 0)
		{
			return false;
		}
		ID3DBlob* code = 0;
		if (g_vertexShader == 0 && D3DCompile(kVertexSource, sizeof(kVertexSource) - 1, 0, 0, 0, "main", "vs_3_0", 0, 0, &code, 0) == S_OK)
		{
			device->CreateVertexShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_vertexShader);
		}
		Release(code);
		unsigned int size;
		const char* const smaa = GetFile("SMAA_HLSL", &size);
		if (g_vertexShader != 0 && smaa != 0)
		{
			std::string source(kSmaaSettings);
			source.append(smaa, size);
			source += "\n";
			source += kPrograms[program].m_body;
			source += kPixelMain;
			ID3DBlob* errors = 0;
			if (D3DCompile(source.c_str(), source.size(), kPrograms[program].m_name, 0, 0, "main", "ps_3_0", 0, 0, &code, &errors) == S_OK)
			{
				device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_programs[program]);
			}
			else if (errors != 0)
			{
				OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
			}
			Release(errors);
			Release(code);
		}
		if (g_programs[program] == 0)
		{
			g_broken[program] = 1;
			g_SlSceneShaders_statBroken |= kStatBit;
			return false;
		}
		g_SlSceneShaders_statMade |= kStatBit;
		return true;
	}

	// one of SMAA's tables: an uncompressed .dds without mip levels, its pixels after a header of 128 bytes
	bool MakeTable(IDirect3DDevice9* device, const char* name, unsigned int width, unsigned int height, D3DFORMAT format,
		unsigned int pixelSize, IDirect3DTexture9** texture)
	{
		if (*texture != 0)
		{
			return true;
		}
		const unsigned int kHeader = 128;
		unsigned int size;
		const char* const file = GetFile(name, &size);
		D3DLOCKED_RECT locked;
		if (file == 0 || size != kHeader + width * height * pixelSize ||
			device->CreateTexture(width, height, 1, 0, format, D3DPOOL_MANAGED, texture, 0) != D3D_OK)
		{
			return false;
		}
		if ((*texture)->LockRect(0, &locked, 0, 0) != D3D_OK)
		{
			Release(*texture);
			return false;
		}
		for (unsigned int y = 0; y < height; ++y)
		{
			memcpy(static_cast<char*>(locked.pBits) + y * locked.Pitch, file + kHeader + y * width * pixelSize, width * pixelSize);
		}
		(*texture)->UnlockRect(0);
		return true;
	}

	void ReleaseRenderTargetsForResize(WorkTargets& targets)
	{
		Release(targets.m_textures[0]);
		Release(targets.m_textures[1]);
		targets.m_width = 0;
		targets.m_height = 0;
	}

	// the work targets of a size, in place of those used longest ago when there are none; 0 when they can't be made
	WorkTargets* GetTargets(IDirect3DDevice9* device, unsigned int width, unsigned int height)
	{
		WorkTargets* targets = &g_targets[0];
		for (unsigned int i = 0; i < kMostSizes; ++i)
		{
			if (g_targets[i].m_width == width && g_targets[i].m_height == height)
			{
				targets = &g_targets[i];
				break;
			}
			if (g_targets[i].m_used < targets->m_used)
			{
				targets = &g_targets[i];
			}
		}
		targets->m_used = ++g_uses;
		if (targets->m_width == width && targets->m_height == height)
		{
			return targets;
		}
		ReleaseRenderTargetsForResize(*targets);
		for (unsigned int i = 0; i < 2; ++i)
		{
			if (device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &targets->m_textures[i], 0) != D3D_OK)
			{
				ReleaseRenderTargetsForResize(*targets);
				return 0;
			}
		}
		targets->m_width = width;
		targets->m_height = height;
		return targets;
	}

	const D3DRENDERSTATETYPE kStates[] = { D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_ALPHATESTENABLE,
		D3DRS_ALPHABLENDENABLE, D3DRS_CULLMODE, D3DRS_FILLMODE, D3DRS_COLORWRITEENABLE, D3DRS_SRGBWRITEENABLE };
	const DWORD kValues[] = { D3DZB_FALSE, FALSE, FALSE, FALSE, FALSE, D3DCULL_NONE, D3DFILL_SOLID, 0xF, FALSE };
	const unsigned int kStateCount = sizeof(kStates) / sizeof(kStates[0]);

	// The passes' states and programs; the engine's are put back when it goes.
	class Passes
	{
	public:
		Passes(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& output, const SlViewport& viewport)
			: m_context(context), m_device(context.m_pDevice), m_output(output), m_viewport(viewport),
			m_width(picture.Get()->m_width), m_height(picture.Get()->m_height)
		{
			// (no depth, and the history target of the motion blur let go)
			SetOutput();
			for (unsigned int i = 0; i < kStateCount; ++i)
			{
				if (m_context.m_renderStates[kStates[i]] != kValues[i])
				{
					m_device->SetRenderState(kStates[i], kValues[i]);
				}
			}
			m_device->SetVertexShader(g_vertexShader);
			m_device->SetFVF(D3DFVF_XYZW | D3DFVF_TEX2 | D3DFVF_TEXCOORDSIZE4(1));
		}

		~Passes()
		{
			for (DWORD stage = kStage0; stage <= kStage2; ++stage)
			{
				m_device->SetTexture(stage, 0);
				m_device->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, 0);
			}
			m_device->SetVertexShader(m_context.m_pVertexShader);
			m_device->SetPixelShader(m_context.m_pPixelShader);
			for (unsigned int i = 0; i < kStateCount; ++i)
			{
				if (m_context.m_renderStates[kStates[i]] != kValues[i])
				{
					m_device->SetRenderState(kStates[i], m_context.m_renderStates[kStates[i]]);
				}
			}
		}

		void SetTexture(DWORD stage, IDirect3DBaseTexture9* texture, D3DTEXTUREFILTERTYPE filter, DWORD srgb = 0)
		{
			m_device->SetTexture(stage, texture);
			m_device->SetSamplerState(stage, D3DSAMP_MINFILTER, filter);
			m_device->SetSamplerState(stage, D3DSAMP_MAGFILTER, filter);
			m_device->SetSamplerState(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
			m_device->SetSamplerState(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			m_device->SetSamplerState(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
			m_device->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, srgb);
		}

		// into a work target of the picture's size, cleared first (SMAA's edge pass leaves the pixels without one)
		void DrawToWork(Program program, IDirect3DTexture9* target)
		{
			IDirect3DSurface9* surface = 0;
			target->GetSurfaceLevel(0, &surface);
			m_device->SetRenderTarget(0, surface);  // (its whole size becomes the viewport and the scissor)
			surface->Release();
			m_device->Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
			Draw(program, m_width, m_height);
		}

		// into the output, its colours blended as light (the screen's curve undone before and put back after; not for an HDR
		// picture: the bright side of an edge would outweigh the other, and leave it as jagged as it was)
		void DrawToOutput(Program program, bool hdr = false)
		{
			SetOutput();
			SlRenderer::PushViewport(m_context, m_viewport);
			m_device->SetRenderState(D3DRS_SRGBWRITEENABLE, hdr ? FALSE : TRUE);
			Draw(program, m_viewport.m_width, m_viewport.m_height);
			m_device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
			SlRenderer::PopViewport(m_context);
		}

	private:
		void SetOutput()
		{
			SlRenderTarget target;
			target.m_colour[0].m_texture = m_output;
			SlRenderer::SetRenderTarget(m_context, target, 0, 1);  // (set even when the engine has it as the current one)
		}

		void Draw(Program program, unsigned int width, unsigned int height)
		{
			struct Vertex
			{
				float x, y, z, w, u, v, metrics[4];
			};
			// the corners moved by half a pixel, so each pixel reads its own texel (Direct3D 9's pixel centres)
			const float w = static_cast<float>(m_width);
			const float h = static_cast<float>(m_height);
			const float halfX = 1.0f / static_cast<float>(width);
			const float halfY = 1.0f / static_cast<float>(height);
			Vertex quad[4];
			for (int i = 0; i < 4; ++i)
			{
				const float u = static_cast<float>(i & 1);
				const float v = static_cast<float>(i >> 1);
				const Vertex corner = { u * 2.0f - 1.0f - halfX, 1.0f - v * 2.0f + halfY, 0.0f, 1.0f, u, v, { 1.0f / w, 1.0f / h, w, h } };
				quad[i] = corner;
			}
			m_device->SetPixelShader(g_programs[program]);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
		}

		SlRenderContext& m_context;
		IDirect3DDevice9* m_device;
		const SlResPtr<SlTexture> m_output;
		const SlViewport m_viewport;
		unsigned int m_width;
		unsigned int m_height;
	};

	IDirect3DBaseTexture9* GetTexture(const SlResPtr<SlTexture>& texture)
	{
		return texture.Get() != 0 ? texture.Get()->m_platform.m_pTexture : 0;
	}
}

void SlAntiAliasing::SetUsed(const SlResPtr<SlTexture>& picture, unsigned int mode)
{
	s_statUsed = mode;
	s_statWidth = picture.Get()->m_width;
	s_statHeight = picture.Get()->m_height;
}

// a floating point target: an HDR screen's picture in place of the back buffer (SlHdr.h), or one of its size before it
static bool IsFloat(const SlResPtr<SlTexture>& target)
{
	return target.Get()->m_format == SlTextureFormat_A16B16G16R16F || (SlHdr::s_used != kSlHdr_Off && target.Get() == g_SlDefaultColourTarget.Get());
}

bool SlAntiAliasing::Copy(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& output,
	const SlViewport& viewport, bool hdr)
{
	if (!MakeProgram(context.m_pDevice, kProgram_Copy))
	{
		return false;
	}
	Passes passes(context, picture, output, viewport);
	hdr = hdr || IsFloat(output) || IsFloat(picture);  // (it has no such curve to undo)
	passes.SetTexture(kStage0, GetTexture(picture), D3DTEXF_LINEAR, hdr ? 0 : 1);
	passes.DrawToOutput(kProgram_Copy, hdr);
	return true;
}

bool SlAntiAliasing::Apply(SlRenderContext& context, const SlResPtr<SlTexture>& picture, const SlResPtr<SlTexture>& depth,
	const SlResPtr<SlTexture>& normals, const SlResPtr<SlTexture>& output, const SlViewport& viewport, const SlResPtr<SlTexture>* hdr)
{
	IDirect3DDevice9* const device = context.m_pDevice;
	const bool cmaa = s_mode == kSlAntiAliasing_CMAA;
	if (hdr != 0 && (s_mode == kSlAntiAliasing_FXAA || s_mode == kSlAntiAliasing_FXAASharp))
	{
		const Program program = s_mode == kSlAntiAliasing_FXAASharp ? kProgram_FxaaSharp : kProgram_Fxaa;
		if (!MakeProgram(device, program))
		{
			return false;
		}
		Passes passes(context, picture, output, viewport);
		passes.SetTexture(kStage0, GetTexture(picture), D3DTEXF_LINEAR);
		passes.SetTexture(kStage1, GetTexture(*hdr), D3DTEXF_LINEAR);
		passes.DrawToOutput(program, true);
		SetUsed(picture, s_mode);
		return true;
	}
	if (!cmaa && s_mode != kSlAntiAliasing_SMAA)
	{
		return false;
	}
	if (cmaa)
	{
		if (!MakeProgram(device, kProgram_CmaaStrengths) || !MakeProgram(device, kProgram_CmaaEdges) || !MakeProgram(device, kProgram_CmaaWeights))
		{
			return false;
		}
	}
	else
	{
		// (INTZ: the depth format a program can read)
		if (GetTexture(depth) == 0 || GetTexture(normals) == 0 || depth.Get()->m_format != SlTextureFormat_INTZ ||
			!MakeProgram(device, kProgram_SmaaEdges) || !MakeProgram(device, kProgram_SmaaWeights) ||
			!MakeTable(device, "SMAA_AREA", 160, 560, D3DFMT_A8L8, 2, &g_areaTexture) ||
			!MakeTable(device, "SMAA_SEARCH", 64, 16, D3DFMT_L8, 1, &g_searchTexture))
		{
			return false;
		}
	}
	WorkTargets* const work = MakeProgram(device, kProgram_Blend) ? GetTargets(device, picture.Get()->m_width, picture.Get()->m_height) : 0;
	if (work == 0)
	{
		return false;
	}

	Passes passes(context, picture, output, viewport);
	IDirect3DTexture9* weights;
	passes.SetTexture(kStage0, GetTexture(picture), D3DTEXF_POINT);
	if (cmaa)
	{
		weights = work->m_textures[0];
		passes.DrawToWork(kProgram_CmaaStrengths, work->m_textures[0]);
		passes.SetTexture(kStage0, work->m_textures[0], D3DTEXF_POINT);
		passes.DrawToWork(kProgram_CmaaEdges, work->m_textures[1]);
		passes.SetTexture(kStage0, work->m_textures[1], D3DTEXF_LINEAR);
		passes.DrawToWork(kProgram_CmaaWeights, weights);
	}
	else
	{
		weights = work->m_textures[1];
		passes.SetTexture(kStage1, GetTexture(depth), D3DTEXF_POINT);
		passes.SetTexture(kStage2, GetTexture(normals), D3DTEXF_POINT);
		passes.DrawToWork(kProgram_SmaaEdges, work->m_textures[0]);
		passes.SetTexture(kStage0, work->m_textures[0], D3DTEXF_LINEAR);
		passes.SetTexture(kStage1, g_areaTexture, D3DTEXF_LINEAR);
		passes.SetTexture(kStage2, g_searchTexture, D3DTEXF_POINT);
		passes.DrawToWork(kProgram_SmaaWeights, weights);
	}
	const bool flat = hdr != 0 || IsFloat(output) || IsFloat(picture);  // (as Copy)
	passes.SetTexture(kStage0, GetTexture(hdr != 0 ? *hdr : picture), D3DTEXF_LINEAR, flat ? 0 : 1);
	passes.SetTexture(kStage1, weights, D3DTEXF_LINEAR);
	passes.DrawToOutput(kProgram_Blend, flat);
	SetUsed(picture, s_mode);
	return true;
}

void SlAntiAliasing::ReleaseRenderTargetsForResize()
{
	for (unsigned int i = 0; i < kMostSizes; ++i)
	{
		::ReleaseRenderTargetsForResize(g_targets[i]);
	}
}
