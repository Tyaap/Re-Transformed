#include "WaterReflections.h"
#include "WaterShaderUtils.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "WaterSimulationBatch.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include <d3d9.h>
#include <d3dcompiler.h>
#include <stdlib.h>

namespace
{
	enum { kStatBit = 64 };          // its bit in g_SlSceneShaders_statMade and _statBroken
	enum { kColourStage = 13, kDepthStage = 14 };  // past the eight the context caches
	enum { kFirstConstant = 10, kConstants = 5 };  // between the water materials' own

	IDirect3DPixelShader9* g_WaterReflections_programs[WaterReflections::kind_Count] = { 0 };
	unsigned int g_WaterReflections_broken = 0;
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
		"	float4 from4 = float4(i.at, 1);\n"
		"	float3 from = float3(dot(toClipX, from4), dot(toClipY, from4), dot(toClipW, from4));\n"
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
		"}\n";

	IDirect3DPixelShader9* GetProgram(IDirect3DDevice9* device, unsigned int kind)
	{
		IDirect3DPixelShader9*& program = g_WaterReflections_programs[kind];
		if (program != 0 || (g_WaterReflections_broken & (1 << kind)) != 0)
		{
			return program;
		}
		char name[12];
		_itoa_s(kind, name, 10);
		const D3D_SHADER_MACRO macros[] = { { "WATER", name }, { 0, 0 } };
		ID3DBlob* code = 0;
		ID3DBlob* errors = 0;
		if (D3DCompile(kSource, sizeof(kSource) - 1, 0, macros, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
			device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &program) != D3D_OK)
		{
			program = 0;
			g_WaterReflections_broken |= 1 << kind;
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
}

unsigned int WaterReflections::s_level = 0;

void WaterReflections::SetKind(Kind kind)
{
	g_WaterReflections_kind = kind;
}

void WaterReflections::Draw(SlRenderContext& context, const WaterSimulationBatch* batch)
{
	const Kind kind = g_WaterReflections_kind;
	g_WaterReflections_kind = kind_None;
	SeWindowNode* const view = context.m_pWindow;
	if (s_level == 0 || kind == kind_None || view == 0 || view->m_pCamera == 0)
	{
		return;
	}
	// the scene without the water, as the water shaders refract it
	const SlResPtr<SlTexture> colour(view->m_targets[4]);
	const SlResPtr<SlTexture> depth(view->m_targets[1]);
	IDirect3DDevice9* const device = context.m_pDevice;
	IDirect3DPixelShader9* const program = colour.Get() != 0 && depth.Get() != 0 ? GetProgram(device, kind) : 0;
	if (program == 0)
	{
		return;
	}

	// the screen's x, y and w for a point relative to the camera, as the vertices' are: the view's turn without its move
	const SlSimdMath::SlMatrix4& turn = context.m_viewProjection;
	const SlSimdMath::SlMatrix4& projection = context.m_projection;
	float constants[kConstants][4] = {
		{ turn.row[0].X(), turn.row[1].X(), turn.row[2].X(), projection.row[3].X() },
		{ turn.row[0].Y(), turn.row[1].Y(), turn.row[2].Y(), projection.row[3].Y() },
		{ turn.row[0].W(), turn.row[1].W(), turn.row[2].W(), projection.row[3].W() },
		{ 0.0f, 0.0f, kFarthest, kRipples },
		{ 0.5f / static_cast<float>(colour->m_width), 0.5f / static_cast<float>(colour->m_height), kStrength, kSmoother } };
	WaterUtils_DepthParams(view->m_pCamera, constants[3][0], constants[3][1]);
	device->SetPixelShaderConstantF(kFirstConstant, constants[0], kConstants);

	const DWORD stages[2] = { kColourStage, kDepthStage };
	const SlTexture* const textures[2] = { colour.Get(), depth.Get() };
	for (unsigned int i = 0; i < 2; ++i)
	{
		const DWORD filter = i == 0 ? D3DTEXF_LINEAR : D3DTEXF_POINT;
		device->SetTexture(stages[i], textures[i]->m_platform.m_pTexture);
		device->SetSamplerState(stages[i], D3DSAMP_MINFILTER, filter);
		device->SetSamplerState(stages[i], D3DSAMP_MAGFILTER, filter);
		device->SetSamplerState(stages[i], D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(stages[i], D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stages[i], D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stages[i], D3DSAMP_SRGBTEXTURE, 0);
	}
	const unsigned int count = sizeof(kStates) / sizeof(kStates[0]);
	for (unsigned int i = 0; i < count; ++i)
	{
		device->SetRenderState(kStates[i], kValues[i]);
	}
	device->SetPixelShader(program);
	Water13Renderable_Platform_Render(context, batch);

	// what the engine had
	for (unsigned int i = 0; i < count; ++i)
	{
		device->SetRenderState(kStates[i], context.m_renderStates[kStates[i]]);
	}
	device->SetPixelShader(context.m_pPixelShader);
	device->SetTexture(kColourStage, 0);
	device->SetTexture(kDepthStage, 0);
}
