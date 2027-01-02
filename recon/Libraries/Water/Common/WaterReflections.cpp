#include "WaterReflections.h"
#include "WaterShaderUtils.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "WaterSimulationBatch.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include <d3d9.h>
#include <d3dcompiler.h>
#include <stdlib.h>
#include <unordered_map>
#include <vector>

namespace
{
	enum { kStatBit = 64 };          // its bit in g_SlSceneShaders_statMade and _statBroken
	enum { kShadowStage = 12, kShadowConstant = 220 };  // the game's programs go up to 219
	enum { kColourStage = 13, kDepthStage = 14 };  // past the eight the context caches
	enum { kFirstConstant = 10, kConstants = 5 };  // between the water materials' own

	// what a program is for: following the rays over the screen, giving them to SlRayTracedLighting, and showing what they met
	enum Part { part_Search, part_Rays, part_Traced, part_Count };

	IDirect3DPixelShader9* g_WaterReflections_programs[part_Count][WaterReflections::kind_Count] = { };
	unsigned int g_WaterReflections_broken[part_Count] = { };
	WaterReflections::Kind g_WaterReflections_kind = WaterReflections::kind_None;

	const float kFarthest = 2000.0f;  // how far a ray goes
	const float kStrength = 0.6f;     // of what real water reflects at each angle (a material whose own share is more keeps most of it)
	const float kRipples = 0.2f;      // how much of the ripples' slope bends it (with all of it the picture falls apart)
	const float kSmoother = 3.0f;     // how many mip levels smoother those ripples are than the water's (else fast, choppy water turns it to specks)

	// The ripples as the water shaders work them out (two of them from a flow map), then the search over the screen: steps
	// that grow, between which a ray has to pass from in front of what is there to behind it, but not far behind (it would
	// have gone past the back of something near), then five halvings between the last two. A ray that only went behind
	// the edge of something is still well behind it there, and the search goes on past it: ended there, it left holes in
	// the reflections of plants, piers and ships. (No break: the compiler makes it break_ne -c.w, -c.w here, which never does.)
	// What it found is shown soft, as the painted look of the game's water has it, not as a mirror: twelve points along the
	// way to it (and a little to each side) averaged, without those far nearer or further than it, its colours and brightness
	// held back, never more than 0.4 of the water's colour, and fading out with the length of the way over the screen.
	// Traced rays (PART 1 draws them, PART 2 what they met) are shown as softly, which SlRayTracing_DrawReflections sees to, at half the size.
	const char kSource[] =
		"sampler2D colour : register(s13);\n"
		"sampler2D depth : register(s14);\n"
		"sampler2D ripples : register(s2);\n"
		"float4 toClipX : register(c10);\n"
		"float4 toClipY : register(c11);\n"
		"float4 toClipW : register(c12);\n"
		"float4 depths : register(c13);\n"
		"float4 texel : register(c14);\n"
		"#if WATER == 2\n"
		"struct In { float4 uv : TEXCOORD1; float4 tangent : TEXCOORD3; float4 normal : TEXCOORD4; float3 at : TEXCOORD5; };\n"
		"float4 fresnel : register(c35);\n"
		"float4 ripple : register(c41);\n"
		"#else\n"
		"struct In { float4 uv : TEXCOORD0; float4 tangent : TEXCOORD2; float3 normal : TEXCOORD3; float3 at : TEXCOORD4; };\n"
		"#if WATER == 3\n"
		"float4 time : register(c2);\n"
		"float4 fresnel : register(c34);\n"
		"float4 ripple : register(c36);\n"
		"float4 speed : register(c39);\n"
		"float4 flowOffset : register(c42);\n"
		"float4 flowSize : register(c43);\n"
		"#elif WATER == 6\n"
		"float4 time : register(c0);\n"
		"float4 fresnel : register(c34);\n"
		"float4 ripple : register(c40);\n"
		"float4 speed : register(c36);\n"
		"#else\n"
		"float4 time : register(c0);\n"
		"float4 fresnel : register(c32);\n"
		"float4 ripple : register(c34);\n"
		"float4 flowOffset : register(c39);\n"
		"float4 flowSize : register(c40);\n"
		"float4 speed : register(c41);\n"
		"#endif\n"
		"#if WATER == 3 || WATER == 4\n"
		"sampler2D flow : register(s4);\n"
		"#endif\n"
		"#endif\n"
		"#define RIPPLES(at) tex2Dbias(ripples, float4(at, 0, texel.w))\n"
		"float3 Ripple(In i)\n"
		"{\n"
		"#if WATER == 2\n"
		"	float2 a = (RIPPLES(i.uv.zw).wy * 2 - 1) * ripple.y + (RIPPLES(i.uv.xy).wy * 2 - 1) * ripple.x;\n"
		"	return float3(a, sqrt(max(1 - a.x * a.x + a.y * a.y, 0.01)));\n"
		"#else\n"
		"	float4 phase = RIPPLES(i.uv.xy * 8).w * 0.5 + time.xxyy;\n"
		"	float size = 1;\n"
		"#if WATER == 3 || WATER == 4\n"
		"	float2 part = frac(i.uv.xy * flowSize.xy);\n"
		"	float3 along = lerp(lerp(tex2D(flow, i.uv.xy).xyz, tex2D(flow, i.uv.xy + flowOffset.zw).xyz, part.y),\n"
		"		lerp(tex2D(flow, i.uv.xy + flowOffset.xy).xyz, tex2D(flow, i.uv.xy + flowOffset.xw).xyz, part.y), part.x);\n"
		"	float2 way = along.xy * 2 - 1;\n"
		"	size = along.z;\n"
		"	way *= size * speed.x / max(length(way), 1e-3);\n"
		"#elif WATER == 5\n"
		"	phase = dot(i.uv.xy, i.uv.xy) * 4 + time.xxyy;\n"
		"	float2 way = flowOffset.xy * speed.x;\n"
		"	size = flowOffset.z;\n"
		"#else\n"
		"	float2 way = speed.xy;\n"
		"#endif\n"
		"	float4 at = way.xyxy * phase + i.uv.zwzw;\n"
		"	return float3((lerp(RIPPLES(at.xy).xy, RIPPLES(at.zw).xy, time.z) * 2 - 1) * size, ripple.z);\n"
		"#endif\n"
		"}\n"
		"float SceneDepth(float2 uv)\n"
		"{\n"
		"	return depths.y / (tex2Dlod(depth, float4(uv, 0, 0)).r - depths.x);\n"
		"}\n"
		"#define STEPS 32\n"
		"float4 main(In i) : COLOR\n"
		"{\n"
		"	float3 local = Ripple(i);\n"
		"	float3 tangent = normalize(i.tangent.xyz);\n"
		"	float3 normal = normalize(i.normal.xyz);\n"
		"	float3 side = normalize(cross(tangent, normal));\n"
		"	float3 bent = normalize(tangent * local.x + side * local.y + normal * local.z);\n"
		"	float3 away = normalize(i.at);\n"
		"	float facing = saturate(dot(-away, bent));\n"
		"#if WATER == 2\n"
		"	float share = pow(max(1 - facing, 1e-4), fresnel.x) * fresnel.y;\n"
		"#else\n"
		"	float share = pow(max(1 - facing, 1e-4), fresnel.x) * fresnel.y + fresnel.z;\n"
		"#endif\n"
		"	float3 face = normalize(lerp(normal, bent, depths.w));\n"
		"	share = max(share * 0.8, (0.02 + 0.98 * pow(1 - saturate(dot(-away, face)), 5)) * texel.z);\n"
		"	float3 ray = reflect(away, face);\n"
		"	ray.y = max(ray.y, 0.01);\n"
		"#if PART == 1\n"
		"	return float4(ray, dot(toClipW, float4(i.at, 1)));\n"
		"#else\n"
		"	float4 from4 = float4(i.at, 1);\n"
		"	float3 from = float3(dot(toClipX, from4), dot(toClipY, from4), dot(toClipW, from4));\n"
		"#if PART == 2\n"
		"	float4 met = tex2Dlod(colour, float4(from.xy / from.z * float2(0.5, -0.5) + 0.5 + texel.xy * 2, 0, 0));\n"  // (each of its texels is the first of 2x2 pixels)
		"	float3 soft = met.rgb / max(met.a, 1e-3);\n"
		"	soft = lerp(dot(soft, float3(0.3, 0.59, 0.11)), soft, 0.8);\n"
		"	return float4(soft, min(share, 0.4) * met.a);\n"
		"#else\n"
		"	float3 along = float3(dot(toClipX.xyz, ray), dot(toClipY.xyz, ray), dot(toClipW.xyz, ray));\n"
		"	float reach = along.z < 0 ? min(depths.z, -0.9 * from.z / along.z) : depths.z;\n"
		"	float3 to = from + along * reach;\n"
		"	float3 start = float3(from.xy / from.z * float2(0.5, -0.5) + 0.5, 1 / from.z);\n"
		"	float3 travel = float3(to.xy / to.z * float2(0.5, -0.5) + 0.5, 1 / to.z) - start;\n"
		"	float2 room = (travel.xy > 0 ? 1 - start.xy : start.xy) / max(abs(travel.xy), 1e-5);\n"
		"	travel *= saturate(min(room.x, room.y));\n"
		"	float before = 0;\n"
		"	float beforeDepth = from.z;\n"
		"	float found = 0;\n"
		"	float hit = 0;\n"
		"	float close = 0;\n"
		"	[loop] for (int n = 1; n <= STEPS; ++n)\n"
		"	{\n"
		"		[branch] if (found == 0)\n"
		"		{\n"
		"			float t = n / (float)STEPS;\n"
		"			t *= 0.3 + 0.7 * t;\n"
		"			float3 at = start + travel * t;\n"
		"			float rayDepth = 1 / at.z;\n"
		"			float stride = abs(rayDepth - beforeDepth);\n"
		"			float behind = rayDepth - SceneDepth(at.xy + texel.xy);\n"
		"			[branch] if (behind > 0 && behind < 1 + 1.5 * stride)\n"
		"			{\n"
		"				float last = t;\n"
		"				[unroll] for (int r = 0; r < 5; ++r)\n"
		"				{\n"
		"					float middle = (before + last) * 0.5;\n"
		"					float3 there = start + travel * middle;\n"
		"					if (1 / there.z > SceneDepth(there.xy + texel.xy)) last = middle; else before = middle;\n"
		"				}\n"
		"				float3 end = start + travel * last;\n"
		"				hit = 1 / end.z;\n"
		"				close = saturate(2 - (hit - SceneDepth(end.xy + texel.xy)) / (0.25 + stride * 0.0625 + hit * 0.01));\n"
		"				found = close > 0 ? last : 0;\n"
		"			}\n"
		"			before = t;\n"
		"			beforeDepth = rayDepth;\n"
		"		}\n"
		"	}\n"
		"	float2 uv = start.xy + travel.xy * found;\n"
		"	float2 across = uv - start.xy;\n"
		"	float run = length(across);\n"
		"	float2 edge = saturate((1 - abs(uv * 2 - 1)) * float2(4, 3));\n"
		"	float strength = found > 0 ? min(share, 0.4) * saturate(1 - run) * edge.x * edge.y * close : 0;\n"
		"	float4 sum = 0;\n"
		"	[branch] if (strength > 0.002)\n"
		"	{\n"
		"		float2 streak = across * min(0.08, 0.05 / max(run, 1e-4));\n"
		"		float2 wide = float2(-streak.y, streak.x) * 0.35;\n"
		"		[unroll] for (int k = 0; k < 12; ++k)\n"
		"		{\n"
		"			float s = (k - 5.5) / 5.5;\n"
		"			float2 at = uv + streak * s + wide * ((k % 3) - 1) + texel.xy;\n"
		"			float there = SceneDepth(at);\n"
		"			float weight = there > hit * 0.6 - 2 && there < hit * 2 + 20 ? 1.1 - s * s : 0;\n"
		"			sum += float4(min(tex2Dlod(colour, float4(at, 0, 0)).rgb, 1.5), 1) * weight;\n"
		"		}\n"
		"	}\n"
		"	float3 soft = sum.rgb / max(sum.a, 1e-3);\n"
		"	soft = lerp(dot(soft, float3(0.3, 0.59, 0.11)), soft, 0.8);\n"
		"	return float4(soft, strength * saturate(sum.a * 0.244 - 0.6));\n"
		"#endif\n"
		"#endif\n"
		"}\n";

	DWORD Register(DWORD type, DWORD number, DWORD more)
	{
		return 0x80000000 | ((type << D3DSP_REGTYPE_SHIFT) & D3DSP_REGTYPE_MASK) | ((type << D3DSP_REGTYPE_SHIFT2) & D3DSP_REGTYPE_MASK2) | number | more;
	}

	bool IsRegister(DWORD token, DWORD type, DWORD number)
	{
		return ((token & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT | (token & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2) == type && (token & D3DSP_REGNUM_MASK) == number;
	}

	// A program that reads the shadow maps with the shadow taken from kShadowStage instead, at the pixel's own place. It looks in all the splits, then
	// takes one by the distances to their spheres, the first one's (c190, its radius in w) last: cmp shadow, distance - c190.w, the others', its own.
	// That becomes what was traced.
	bool TakeShadow(const std::vector<DWORD>& code, std::vector<DWORD>& out)
	{
		const DWORD kSphere = 190, kXyzw = 0xE4 << D3DSP_SWIZZLE_SHIFT, kXyxy = 0x44 << D3DSP_SWIZZLE_SHIFT, kZwzw = 0xEE << D3DSP_SWIZZLE_SHIFT;
		const DWORD kAll = D3DSP_WRITEMASK_ALL, kXy = D3DSP_WRITEMASK_0 | D3DSP_WRITEMASK_1;
		const auto length = [&](size_t at) { return (code[at] & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT ? (code[at] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT :
			(code[at] & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT; };
		if (code.empty() || code[0] != D3DPS_VERSION(3, 0))
		{
			return false;
		}
		DWORD temp = 0;  // the first none of it uses
		for (size_t at = 1; code[at] != D3DSIO_END; at += 1 + length(at))
		{
			const DWORD opcode = code[at] & D3DSI_OPCODE_MASK;
			for (DWORD i = opcode == D3DSIO_DCL ? 2 : 1; opcode != D3DSIO_COMMENT && i <= (opcode == D3DSIO_DEF || opcode == D3DSIO_DEFI ? 1 : length(at)); ++i)
			{
				const DWORD number = code[at + i] & D3DSP_REGNUM_MASK;
				temp = IsRegister(code[at + i], D3DSPR_TEMP, number) && number >= temp ? number + 1 : temp;
			}
		}
		out.assign(1, code[0]);
		size_t at = 1;
		for (; (code[at] & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT; at += 1 + length(at))
		{
			out.insert(out.end(), code.begin() + at, code.begin() + at + 1 + length(at));
		}
		const DWORD place = Register(D3DSPR_MISCTYPE, D3DSMO_POSITION, 0);
		const DWORD before[] = { D3DSIO_DCL | 2 << D3DSI_INSTLENGTH_SHIFT, 0x80000000, place | kXy,
			D3DSIO_DCL | 2 << D3DSI_INSTLENGTH_SHIFT, 0x80000000 | D3DSTT_2D, Register(D3DSPR_SAMPLER, kShadowStage, kAll) };
		out.insert(out.end(), before, before + sizeof(before) / sizeof(before[0]));
		DWORD from = 0;  // the distance from the first split's edge, as it is written
		unsigned int found = 0;
		for (; code[at] != D3DSIO_END; at += 1 + length(at))
		{
			const DWORD* const words = &code[at];
			const DWORD opcode = words[0] & D3DSI_OPCODE_MASK;
			const DWORD mask = opcode == D3DSIO_ADD || opcode == D3DSIO_CMP ? words[1] & D3DSP_WRITEMASK_ALL : 0;
			const DWORD part = mask == D3DSP_WRITEMASK_0 ? 0 : mask == D3DSP_WRITEMASK_1 ? 1 : mask == D3DSP_WRITEMASK_2 ? 2 : mask == D3DSP_WRITEMASK_3 ? 3 : 4;
			const auto taken = [&](DWORD source) { return (source >> (D3DSP_SWIZZLE_SHIFT + part * 2)) & 3; };
			if (from != 0 && opcode == D3DSIO_CMP && part < 4 && IsRegister(words[2], D3DSPR_TEMP, from & D3DSP_REGNUM_MASK) && (from & (D3DSP_WRITEMASK_0 << taken(words[2]))) != 0)
			{
				const DWORD own = Register(D3DSPR_TEMP, temp, 0);
				const DWORD instead[] = { D3DSIO_MAD | 4 << D3DSI_INSTLENGTH_SHIFT, own | kAll, place | kXyxy, Register(D3DSPR_CONST, kShadowConstant, kXyxy), Register(D3DSPR_CONST, kShadowConstant, kZwzw),
					D3DSIO_TEX | 3 << D3DSI_INSTLENGTH_SHIFT, own | kAll, own | kXyzw, Register(D3DSPR_SAMPLER, kShadowStage, kXyzw),
					D3DSIO_MOV | 2 << D3DSI_INSTLENGTH_SHIFT, words[1], own };  // (.xxxx)
				out.insert(out.end(), instead, instead + sizeof(instead) / sizeof(instead[0]));
				from = 0;
				++found;
				continue;
			}
			if (opcode == D3DSIO_ADD && part < 4 && ((IsRegister(words[2], D3DSPR_CONST, kSphere) && taken(words[2]) == 3) || (IsRegister(words[3], D3DSPR_CONST, kSphere) && taken(words[3]) == 3)))
			{
				from = words[1];
			}
			out.insert(out.end(), words, words + 1 + length(at));
		}
		out.push_back(D3DSIO_END);
		return found == 1 && temp < 32;
	}

	// the program set now, changed so (kept with it; 0 when it can't be)
	IDirect3DPixelShader9* GetShadowed(IDirect3DDevice9* device, IDirect3DPixelShader9* own)
	{
		static std::unordered_map<IDirect3DPixelShader9*, IDirect3DPixelShader9*> s_programs;
		const auto known = s_programs.find(own);
		if (known != s_programs.end())
		{
			return known->second;
		}
		IDirect3DPixelShader9* program = 0;
		UINT size = 0;
		if (own != 0 && own->GetFunction(0, &size) == D3D_OK)
		{
			std::vector<DWORD> code(size / sizeof(DWORD));
			std::vector<DWORD> changed;
			if (own->GetFunction(code.data(), &size) != D3D_OK || !TakeShadow(code, changed) || device->CreatePixelShader(changed.data(), &program) != D3D_OK)
			{
				program = 0;
			}
			own->AddRef();  // (so that no other gets its place in memory)
		}
		s_programs[own] = program;
		return program;
	}

	IDirect3DPixelShader9* GetProgram(IDirect3DDevice9* device, unsigned int kind, Part part)
	{
		IDirect3DPixelShader9*& program = g_WaterReflections_programs[part][kind];
		if (program != 0 || (g_WaterReflections_broken[part] & (1 << kind)) != 0)
		{
			return program;
		}
		char name[12];
		_itoa_s(kind, name, 10);
		const char partName[2] = { static_cast<char>('0' + part), 0 };
		const D3D_SHADER_MACRO macros[] = { { "WATER", name }, { "PART", partName }, { 0, 0 } };
		ID3DBlob* code = 0;
		ID3DBlob* errors = 0;
		if (D3DCompile(kSource, sizeof(kSource) - 1, 0, macros, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
			device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &program) != D3D_OK)
		{
			program = 0;
			g_WaterReflections_broken[part] |= 1 << kind;
		}
		(program != 0 ? g_SlSceneShaders_statMade : g_SlSceneShaders_statBroken) |= kStatBit;
		if (errors != 0)
		{
			OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
			errors->Release();
		}
		if (code != 0)
		{
			code->Release();
		}
		return program;
	}

	const D3DRENDERSTATETYPE kStates[] = { D3DRS_ALPHABLENDENABLE, D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_BLENDOP, D3DRS_ZWRITEENABLE,
		D3DRS_ALPHATESTENABLE, D3DRS_COLORWRITEENABLE };
	const DWORD kValues[] = { TRUE, D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA, D3DBLENDOP_ADD, FALSE, FALSE,
		D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE };

	// the batch drawn to the texture its rays go in
	void DrawRays(SlRenderContext& context, const WaterSimulationBatch* batch, IDirect3DTexture9* rays, IDirect3DPixelShader9* program)
	{
		IDirect3DDevice9* const device = context.m_pDevice;
		IDirect3DSurface9* scene = 0;
		IDirect3DSurface9* target = 0;
		D3DVIEWPORT9 viewport;
		if (device->GetRenderTarget(0, &scene) == D3D_OK && device->GetViewport(&viewport) == D3D_OK && rays->GetSurfaceLevel(0, &target) == D3D_OK)
		{
			device->SetRenderTarget(0, target);
			device->Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
			device->SetViewport(&viewport);
			device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
			device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);
			device->SetPixelShader(program);
			Water13Renderable_Platform_Render(context, batch);
			device->SetRenderTarget(0, scene);
			device->SetViewport(&viewport);
			for (unsigned int i = 0; i < sizeof(kStates) / sizeof(kStates[0]); ++i)
			{
				device->SetRenderState(kStates[i], kValues[i]);
			}
		}
		if (target != 0)
		{
			target->Release();
		}
		if (scene != 0)
		{
			scene->Release();
		}
	}
}

unsigned int WaterReflections::s_level = 0;

namespace
{
	bool g_WaterReflections_raysDrawn = false;  // for the batch
	unsigned int g_WaterReflections_shadowFrame = 0;  // when a view's water last had its shadows traced, and that view
	const SeWindowNode* g_WaterReflections_shadowView = 0;

	// what the programs take of the view
	void SetConstants(SlRenderContext& context, const SeInstanceCameraNode* camera, const SlTexture& colour)
	{
		// the screen's x, y and w for a point relative to the camera, as the vertices' are: the view's turn without its move
		const SlSimdMath::SlMatrix4& turn = context.m_viewProjection;
		const SlSimdMath::SlMatrix4& projection = context.m_projection;
		float constants[kConstants][4] = {
			{ turn.row[0].X(), turn.row[1].X(), turn.row[2].X(), projection.row[3].X() },
			{ turn.row[0].Y(), turn.row[1].Y(), turn.row[2].Y(), projection.row[3].Y() },
			{ turn.row[0].W(), turn.row[1].W(), turn.row[2].W(), projection.row[3].W() },
			{ 0.0f, 0.0f, kFarthest, kRipples },
			{ 0.5f / static_cast<float>(colour.m_width), 0.5f / static_cast<float>(colour.m_height), kStrength, kSmoother } };
		WaterUtils_DepthParams(camera, constants[3][0], constants[3][1]);
		context.m_pDevice->SetPixelShaderConstantF(kFirstConstant, constants[0], kConstants);
	}

	void PutBackStates(SlRenderContext& context)
	{
		for (unsigned int i = 0; i < sizeof(kStates) / sizeof(kStates[0]); ++i)
		{
			context.m_pDevice->SetRenderState(kStates[i], context.m_renderStates[kStates[i]]);
		}
	}
}

namespace
{
	// that program with the shadows it takes, of a picture so large
	void SetShadowed(IDirect3DDevice9* device, IDirect3DPixelShader9* program, IDirect3DTexture9* shadows, const SlTexture& picture)
	{
		const float width = static_cast<float>(picture.m_width);
		const float height = static_cast<float>(picture.m_height);
		const float scale[4] = { 1.0f / width, 1.0f / height, 0.5f / width, 0.5f / height };
		device->SetPixelShaderConstantF(kShadowConstant, scale, 1);
		device->SetTexture(kShadowStage, shadows);
		device->SetSamplerState(kShadowStage, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		device->SetSamplerState(kShadowStage, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		device->SetSamplerState(kShadowStage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(kShadowStage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		device->SetSamplerState(kShadowStage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		device->SetSamplerState(kShadowStage, D3DSAMP_SRGBTEXTURE, 0);
		device->SetPixelShader(program);
	}
}

void WaterReflections::BeginTrail(SlRenderContext& context)
{
	const SeWindowNode* const view = context.m_pWindow;
	if (view == 0 || g_WaterReflections_shadowFrame != SlDisplay::ms_uDisplayFrameID || g_WaterReflections_shadowView != view)
	{
		return;
	}
	const SlResPtr<SlTexture> colour(view->m_targets[4]);
	IDirect3DTexture9* const shadows = colour.Get() != 0 ? SlRayTracedLighting::GetWaterShadows(context, *colour.Get()) : 0;
	IDirect3DPixelShader9* const program = shadows != 0 ? GetShadowed(context.m_pDevice, context.m_pPixelShader) : 0;
	if (program != 0)
	{
		SetShadowed(context.m_pDevice, program, shadows, *colour.Get());
	}
}

void WaterReflections::EndTrail(SlRenderContext& context)
{
	context.m_pDevice->SetPixelShader(context.m_pPixelShader);
	context.m_pDevice->SetTexture(kShadowStage, 0);
}

void WaterReflections::DrawShadows(SlRenderContext& context, const WaterSimulationBatch* batch)
{
	g_WaterReflections_raysDrawn = false;
	SeWindowNode* const view = context.m_pWindow;
	if (SlRayTracedLighting::s_shadows == 0 || g_WaterReflections_kind == kind_None || view == 0 || view->m_pCamera == 0)
	{
		return;
	}
	IDirect3DDevice9* const device = context.m_pDevice;
	const SlResPtr<SlTexture> colour(view->m_targets[4]);
	IDirect3DTexture9* const rays = colour.Get() != 0 ? SlRayTracedLighting::GetRays(context, *colour.Get()) : 0;
	IDirect3DPixelShader9* const raysProgram = rays != 0 ? GetProgram(device, g_WaterReflections_kind, part_Rays) : 0;
	IDirect3DPixelShader9* const program = raysProgram != 0 ? GetShadowed(device, context.m_pPixelShader) : 0;
	if (program == 0)
	{
		return;
	}
	SetConstants(context, view->m_pCamera, *colour.Get());
	DrawRays(context, batch, rays, raysProgram);
	g_WaterReflections_raysDrawn = true;
	PutBackStates(context);
	const bool first = g_WaterReflections_shadowFrame != SlDisplay::ms_uDisplayFrameID || g_WaterReflections_shadowView != view;
	IDirect3DTexture9* const shadows = SlRayTracedLighting::DrawWater(context, *colour.Get(), first);
	if (shadows == 0)
	{
		device->SetPixelShader(context.m_pPixelShader);
		return;
	}
	SetShadowed(device, program, shadows, *colour.Get());
	g_WaterReflections_shadowFrame = SlDisplay::ms_uDisplayFrameID;
	g_WaterReflections_shadowView = view;
}

void WaterReflections::SetKind(Kind kind)
{
	g_WaterReflections_kind = kind;
}

void WaterReflections::Draw(SlRenderContext& context, const WaterSimulationBatch* batch)
{
	const Kind kind = g_WaterReflections_kind;
	g_WaterReflections_kind = kind_None;
	const bool raysDrawn = g_WaterReflections_raysDrawn;
	g_WaterReflections_raysDrawn = false;
	if (raysDrawn)
	{
		context.m_pDevice->SetPixelShader(context.m_pPixelShader);
		context.m_pDevice->SetTexture(kShadowStage, 0);
	}
	SeWindowNode* const view = context.m_pWindow;
	if (s_level == 0 || kind == kind_None || view == 0 || view->m_pCamera == 0)
	{
		return;
	}
	// the scene without the water, as the water shaders refract it
	const SlResPtr<SlTexture> colour(view->m_targets[4]);
	const SlResPtr<SlTexture> depth(view->m_targets[1]);
	IDirect3DDevice9* const device = context.m_pDevice;
	if (colour.Get() == 0 || depth.Get() == 0)
	{
		return;
	}
	IDirect3DTexture9* const rays = SlRayTracedLighting::s_reflections != 0 ? SlRayTracedLighting::GetRays(context, *colour.Get()) : 0;
	IDirect3DPixelShader9* const raysProgram = rays != 0 ? GetProgram(device, kind, part_Rays) : 0;
	IDirect3DPixelShader9* const program = GetProgram(device, kind, raysProgram != 0 ? part_Traced : part_Search);
	if (program == 0)
	{
		return;
	}

	SetConstants(context, view->m_pCamera, *colour.Get());
	const unsigned int count = sizeof(kStates) / sizeof(kStates[0]);
	for (unsigned int i = 0; i < count; ++i)
	{
		device->SetRenderState(kStates[i], kValues[i]);
	}
	IDirect3DBaseTexture9* textures[2] = { colour->m_platform.m_pTexture, depth->m_platform.m_pTexture };
	if (raysProgram != 0)
	{
		if (!raysDrawn)
		{
			DrawRays(context, batch, rays, raysProgram);
		}
		textures[0] = SlRayTracedLighting::DrawReflections(context, *colour.Get(), view->GetDeferredGiTask().Get());
	}
	const DWORD stages[2] = { kColourStage, kDepthStage };
	for (unsigned int i = 0; i < 2; ++i)
	{
		const DWORD filter = i == 0 ? D3DTEXF_LINEAR : D3DTEXF_POINT;
		device->SetTexture(stages[i], textures[i]);
		device->SetSamplerState(stages[i], D3DSAMP_MINFILTER, filter);
		device->SetSamplerState(stages[i], D3DSAMP_MAGFILTER, filter);
		device->SetSamplerState(stages[i], D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(stages[i], D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stages[i], D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stages[i], D3DSAMP_SRGBTEXTURE, 0);
	}
	if (textures[0] != 0)
	{
		device->SetPixelShader(program);
		Water13Renderable_Platform_Render(context, batch);
	}

	// what the engine had
	PutBackStates(context);
	device->SetPixelShader(context.m_pPixelShader);
	device->SetTexture(kColourStage, 0);
	device->SetTexture(kDepthStage, 0);
}
