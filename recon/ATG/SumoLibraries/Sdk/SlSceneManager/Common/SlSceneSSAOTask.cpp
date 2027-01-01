#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlSceneSSAOTask.h"
#include "SlRayTracedLighting.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResPtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlTexture.inl"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSamplerState.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlRender/PcDx9/SlDdsTexture_Platform.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlSceneDeferredShadingTask.h"
#include "SlScenePSSMTask.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <d3dcompiler.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// The screen space ambient occlusion task's targets: the work targets m_occlusion /
// m_occlusionSpare (half size, format 0xB, made together) and m_linearDepth (half size, format
// 0xF), and the targets handed in: the source, the output, the depth, the normals and the extra
// one. Before a resize every target is dropped (each takes the next, all ending empty).
// Guessed: the target names (from their use in the passes).

class SlSceneManager;

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;

	typedef SlResPtr<SlMaterial2> SsaoMaterialPtr;
	typedef SlResPtr<SlMaterialBinding> SsaoBindingPtr;

	// Not in the original game: the programs of the depth-aware blur (SlSceneSSAOTask::BlurDepthAware) and of quality 2's
	// occlusion (SlSceneSSAOTask::RenderHorizons). The stages are past the eight the context caches, so the engine's own
	// texture and sampler state is left as it was; what else the programs need comes with the corners.
	enum { kPassFirstStage = 13, kPassStages = 2 };
	enum { kPass_Blur3, kPass_Blur5, kPass_BlurTraced, kPass_Horizons, kPass_Count };
	IDirect3DVertexShader9* g_SlSSAOPass_vertexShader = 0;
	IDirect3DPixelShader9* g_SlSSAOPass_pixelShaders[kPass_Count] = { 0 };
	int g_SlSSAOPass_broken = 0;

	// The blur: the texels of the square the noise repeats over (so a flat surface's noise still averages away), each
	// weighed by how close its linear depth is to the centre's: 1 at the same depth, 0 at a fifth of it away. The original's
	// noise repeats over 3x3; quality 2's over 4x4, which 5x5 covers evenly with the outer texels at half weight.
	const char kBlurSource[] =
		"struct In { float4 at : TEXCOORD0; };\n"
		"sampler2D occlusion : register(s13);\n"
		"sampler2D depth : register(s14);\n"
		"float4 main(In i) : COLOR\n"
		"{\n"
		"	float centre = tex2D(depth, i.at.xy).r;\n"
		"	float scale = 5.0 / max(abs(centre), 1e-4);\n"
		"	float sum = 0;\n"
		"	float weights = 0;\n"
		"	[unroll] for (int y = -REACH; y <= REACH; ++y)\n"
		"	{\n"
		"		[unroll] for (int x = -REACH; x <= REACH; ++x)\n"
		"		{\n"
		"			float2 at = i.at.xy + float2(x, y) * i.at.zw;\n"
		"			float w = saturate(1.0 - abs(tex2D(depth, at).r - centre) * scale) + 1e-4;\n"
		"#if REACH == 2\n"
		"			w *= (abs(x) == 2 ? 0.5 : 1) * (abs(y) == 2 ? 0.5 : 1);\n"
		"#endif\n"
		"			sum += tex2D(occlusion, at).r * w;\n"
		"			weights += w;\n"
		"		}\n"
		"	}\n"
		"#if TRACED\n"
		"	return sqrt(sum / weights);\n"
		"#else\n"
		"	return sum / weights;\n"
		"#endif\n"
		"}\n";

	// The ground truth ambient occlusion of Jimenez et al. (2016): through each pixel some slices at evenly spread angles
	// (turned from pixel to pixel over 4x4), in each the highest horizon either way among a few depths within the radius,
	// and from the two the share of the light over the surface's normal that gets past, exactly. Far things count less, so
	// nothing pops at the radius. Its square root, as the composite squares it.
	const char kHorizonsSource[] =
		"struct In { float4 at : TEXCOORD0; float4 projection : TEXCOORD1; float4 size : TEXCOORD2; float2 pixel : VPOS; };\n"
		"sampler2D depth : register(s13);\n"
		"sampler2D normals : register(s14);\n"
		"#define SLICES 3\n"
		"#define STEPS 3\n"
		"float3 View(float2 uv, float4 projection)\n"
		"{\n"
		"	float z = tex2Dlod(depth, float4(uv, 0, 0)).r;\n"
		"	return float3((float2(uv.x * 2 - 1, 1 - uv.y * 2) + projection.zw) * projection.xy * -z, z);\n"
		"}\n"
		"float Horizon(float lowest, float3 from, float3 to, float3 toEye, float radius)\n"
		"{\n"
		"	float3 delta = to - from;\n"
		"	float far = length(delta);\n"
		"	float cosine = dot(delta, toEye) / max(far, 1e-5);\n"
		"	return max(lowest, lerp(lowest, cosine, saturate(1.2 - 1.2 * far / radius)));\n"
		"}\n"
		"float4 main(In i) : COLOR\n"
		"{\n"
		"	float3 p = View(i.at.xy, i.projection);\n"
		"	float3 toEye = normalize(-p);\n"
		"	float3 normal = normalize(tex2Dlod(normals, float4(i.at.xy, 0, 0)).xyz * 2 - 1);\n"
		"	p += toEye * -p.z * 0.0005;\n"
		"	float radius = i.size.x;\n"
		"	float2 reach = radius * i.size.zw / -p.z;\n"
		"	float pixels = reach.y / i.at.w;\n"
		"	reach *= min(1, i.size.y / reach.y);\n"
		"	float2 cell = fmod(floor(i.pixel), 4);\n"
		"	float turn = (fmod(cell.x + cell.y, 4) * 4 + cell.x) / 16;\n"
		"	float start = fmod(cell.y - cell.x + 4, 4) / 4;\n"
		"	float closest = 1.3 / max(reach.y / i.at.w, 1);\n"
		"	float seen = 0;\n"
		"	[loop] for (int slice = 0; slice < SLICES; ++slice)\n"
		"	{\n"
		"		float2 along;\n"
		"		sincos((slice + turn) * (3.14159265 / SLICES), along.y, along.x);\n"
		"		float3 direction = float3(along, 0);\n"
		"		float3 across = direction - dot(direction, toEye) * toEye;\n"
		"		float3 axis = normalize(cross(across, toEye));\n"
		"		float3 flat = normal - axis * dot(normal, axis);\n"
		"		float size = max(length(flat), 1e-4);\n"
		"		float tilt = acos(saturate(dot(flat, toEye) / size)) * (dot(across, flat) < 0 ? -1 : 1);\n"
		"		float low = sin(tilt);\n"
		"		float ahead = -low;\n"
		"		float behind = low;\n"
		"		[unroll] for (int s = 0; s < STEPS; ++s)\n"
		"		{\n"
		"			float t = (s + start) / STEPS;\n"
		"			float2 offset = float2(along.x, -along.y) * reach * (t * t + closest);\n"
		"			ahead = Horizon(ahead, p, View(i.at.xy + offset, i.projection), toEye, radius);\n"
		"			behind = Horizon(behind, p, View(i.at.xy - offset, i.projection), toEye, radius);\n"
		"		}\n"
		"		float2 edge = float2(-acos(clamp(behind, -1, 1)), acos(clamp(ahead, -1, 1)));\n"
		"		float2 arc = cos(tilt) + 2 * edge * low - cos(2 * edge - tilt);\n"
		"		seen += size * (arc.x + arc.y) * 0.25;\n"
		"	}\n"
		"	seen = saturate(seen / SLICES);\n"
		"	return pixels < 1.5 ? 1 : sqrt(seen);\n"
		"}\n";

	// the programs for a pass made, false when they can't be
	bool SlSSAOPass_Create(IDirect3DDevice9* device, unsigned int pass)
	{
		if (g_SlSSAOPass_pixelShaders[pass] != 0)
		{
			return true;
		}
		if ((g_SlSSAOPass_broken & (1 << pass)) != 0)
		{
			return false;
		}
		static const char kVertexSource[] =
			"struct Vertex { float4 pos : POSITION; float4 at : TEXCOORD0; float4 a : TEXCOORD1; float4 b : TEXCOORD2; };\n"
			"Vertex main(Vertex i)\n"
			"{\n"
			"	return i;\n"
			"}\n";
		ID3DBlob* code = 0;
		ID3DBlob* errors = 0;
		if (g_SlSSAOPass_vertexShader == 0 && D3DCompile(kVertexSource, sizeof(kVertexSource) - 1, 0, 0, 0, "main", "vs_3_0", 0, 0, &code, 0) == S_OK)
		{
			if (device->CreateVertexShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_SlSSAOPass_vertexShader) != D3D_OK)
			{
				g_SlSSAOPass_vertexShader = 0;
			}
			code->Release();
			code = 0;
		}
		const D3D_SHADER_MACRO macros[] = { { "REACH", pass == kPass_Blur3 ? "1" : "2" }, { "TRACED", pass == kPass_BlurTraced ? "1" : "0" }, { 0, 0 } };
		const char* const source = pass == kPass_Horizons ? kHorizonsSource : kBlurSource;
		const size_t length = pass == kPass_Horizons ? sizeof(kHorizonsSource) - 1 : sizeof(kBlurSource) - 1;
		if (g_SlSSAOPass_vertexShader == 0 || D3DCompile(source, length, 0, macros, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
			device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_SlSSAOPass_pixelShaders[pass]) != D3D_OK)
		{
			g_SlSSAOPass_pixelShaders[pass] = 0;
			g_SlSSAOPass_broken |= 1 << pass;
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
		const bool made = g_SlSSAOPass_pixelShaders[pass] != 0;
		(made ? g_SlSceneShaders_statMade : g_SlSceneShaders_statBroken) |= pass == kPass_Horizons ? 32 : 1;
		return made;
	}

	// a render state set on the device for the blur when the engine's last value differs, and put back after
	void SlSSAOBlur_SetState(SlRenderContext& context, D3DRENDERSTATETYPE state, DWORD value)
	{
		if (context.m_renderStates[state] != value)
		{
			context.m_pDevice->SetRenderState(state, value);
		}
	}

	void SlSSAOBlur_RestoreState(SlRenderContext& context, D3DRENDERSTATETYPE state, DWORD value)
	{
		if (context.m_renderStates[state] != value)
		{
			context.m_pDevice->SetRenderState(state, context.m_renderStates[state]);
		}
	}

	// quality 2's radius, in the world's units, and the most of the screen's height it covers close up
	const float kHorizonsRadius = 2.5f;
	const float kHorizonsMostScreen = 0.12f;

	const D3DRENDERSTATETYPE kBlurStates[] = { D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_ALPHATESTENABLE,
		D3DRS_ALPHABLENDENABLE, D3DRS_CULLMODE, D3DRS_FILLMODE, D3DRS_COLORWRITEENABLE, D3DRS_SRGBWRITEENABLE };
	const DWORD kBlurValues[] = { D3DZB_FALSE, FALSE, FALSE, FALSE, FALSE, D3DCULL_NONE, D3DFILL_SOLID, 0xF, FALSE };
}

int SlSceneSSAOTask::s_bMultiViewportLowQualityEnabled;  // 0x00BC6A78
int SlSceneSSAOTask::s_quality = 1;

namespace
{
	// Not in the original game: SART_SSAODUMP=<folder> saves the occlusion of every 600th frame (four times) as
	// <folder>\ssao<n>_raw.png, _box.png (the original's blur) and _aware.png (quality 1's), all from the same frame.
	void SlSSAODump_Save(SlRenderContext& context, const SlResPtr<SlTexture>& texture, const char* folder, int index, const char* name)
	{
		IDirect3DTexture9* const source = static_cast<IDirect3DTexture9*>(texture.Get()->m_platform.m_pTexture);
		IDirect3DSurface9* surface = 0;
		if (source == 0 || source->GetSurfaceLevel(0, &surface) != D3D_OK)
		{
			return;
		}
		D3DSURFACE_DESC desc;
		surface->GetDesc(&desc);
		IDirect3DSurface9* copy = 0;
		if (context.m_pDevice->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &copy, 0) == D3D_OK)
		{
			if (context.m_pDevice->GetRenderTargetData(surface, copy) == D3D_OK)
			{
				char path[MAX_PATH];
				sprintf_s(path, "%s\\ssao%d_%s.png", folder, index, name);
				SlDdsTexture_SaveSurface(context.m_pDevice, copy, path, kSlImageFile_Png);
			}
			copy->Release();
		}
		surface->Release();
	}

	const char* SlSSAODump_Folder()
	{
		static char s_folder[MAX_PATH];
		static int s_read = 0;
		if (s_read == 0)
		{
			s_read = 1;
			if (GetEnvironmentVariableA("SART_SSAODUMP", s_folder, sizeof(s_folder)) == 0)
			{
				s_folder[0] = 0;
			}
		}
		return s_folder[0] != 0 ? s_folder : 0;
	}
}

float cos45;  // 0x00BC6A84 (a function's static)
unsigned int g_SlSceneSSAOTask_Cos45Guard;  // 0x00BC6A88

// the nine samples of a 3x3 box filter around a texel (offsets and equal weights of 0.1111, not quite 1 / 9)
void SlSceneSSAOTask::SSAOBlurWeightAndOffsets(unsigned int width, unsigned int height, float* out)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	for (int y = 0; y < 3; ++y)
	{
		for (int x = 0; x < 3; ++x)
		{
			out[(y * 3 + x) * 4] = (static_cast<float>(x) - 1.0f) * tu;
			out[(y * 3 + x) * 4 + 1] = (static_cast<float>(y) - 1.0f) * tv;
			out[(y * 3 + x) * 4 + 2] = 0.1111f;
		}
	}
}

// No post-blur Gaussian, every resource empty, the task named "SSAO".
SlSceneSSAOTask::SlSceneSSAOTask() : m_postBlurGaussEnabled(0)
{
	SlStringT<char>::IntAssign(m_name, "SSAO", SlStringT<char>::IntGetLength("SSAO"));
}

int SlSceneSSAOTask::Id() const  // 0x0063E560
{
	return ClassId();
}

int SlSceneSSAOTask::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneSSAOTask::Id()) || id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

void SlSceneSSAOTask::ReleaseRenderTargetsForResize()
{
	m_linearDepth = TexturePtr();
	m_occlusionSpare = m_linearDepth;
	m_occlusion = m_occlusionSpare;
	m_output = m_occlusion;
	m_extra = m_output;
	m_normals = m_extra;
	m_depth = m_normals;
	m_source = m_depth;
}

// the work targets at half the source's size (not in the original game: at its size from quality 1)
void SlSceneSSAOTask::CreateRenderTargets(SlRenderContext& context, const TexturePtr& source)
{
	const unsigned int shift = s_quality != 0 ? 0 : 1;
	const unsigned int width = source.Get()->m_width >> shift;
	const unsigned int height = source.Get()->m_height >> shift;
	SlSceneTaskHelper::TextureCreationParams creation[4];
	for (unsigned int i = 0; i < 4; ++i)
	{
		creation[i].m_width = width;
		creation[i].m_height = height;
		creation[i].m_format = 11;
	}
	TexturePtr made[4];
	SlSceneTaskHelper_Platform::CreateRenderTargets(context, 2, creation, made, 0);
	m_occlusion = made[0];
	m_occlusionSpare = made[1];
	const TexturePtr blur = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_R32F, 1, 0);
	m_linearDepth = blur;
}

// both references end on the second texture
void SlSceneSSAOTask::AssignBoth(TexturePtr& first, TexturePtr& second)
{
	if (&first != &second)
	{
		first = second;
		second = first;
	}
}

void SlSceneSSAOTask::SetTargets(SlRenderContext& context, const TexturePtr& source, const TexturePtr& second, const TexturePtr& third, const TexturePtr& fourth,
	const TexturePtr& fifth)
{
	m_source = source;
	m_depth = second;
	m_normals = third;
	m_extra = fourth;
	m_output = fifth;
	CreateRenderTargets(context, source);
}

// a random number between two bounds
float rand_FloatRange(float low, float high)
{
	return rand() / 32767.0f * (high - low) + low;
}

void SlSceneSSAOTask::SetupViewport(const TexturePtr& texture, SlViewport& viewport)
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

// a quad over the target, its corners moved by half a texel, with optional texture coordinates
void SlSceneSSAOTask::DrawFullScreenQuadOff(SlRenderContext& context, const TexturePtr& target, const FloatRect* rectangle)
{
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_declaration = m_declaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	FloatRect rect;
	if (rectangle != 0)
	{
		rect = *rectangle;
	}
	else
	{
		rect.m_u0 = 0.0f;
		rect.m_v0 = 0.0f;
		rect.m_u1 = 1.0f;
		rect.m_v1 = 1.0f;
	}
	float* vertices;
	unsigned short* indices;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	const SlTexture* const texture = target.Get();
	vertices[0] = -1.0f - 0.5f / static_cast<float>(texture->m_width);
	vertices[1] = 0.5f / static_cast<float>(texture->m_height) + 1.0f;
	vertices[2] = rect.m_u0;
	vertices[3] = rect.m_v0;
	vertices[4] = -1.0f - 0.5f / static_cast<float>(texture->m_width);
	vertices[5] = 0.5f / static_cast<float>(texture->m_height) - 1.0f;
	vertices[6] = rect.m_u0;
	vertices[7] = rect.m_v1;
	vertices[8] = 1.0f - 0.5f / static_cast<float>(texture->m_width);
	vertices[9] = 0.5f / static_cast<float>(texture->m_height) + 1.0f;
	vertices[10] = rect.m_u1;
	vertices[11] = rect.m_v0;
	vertices[12] = 1.0f - 0.5f / static_cast<float>(texture->m_width);
	vertices[13] = 0.5f / static_cast<float>(texture->m_height) - 1.0f;
	vertices[14] = rect.m_u1;
	vertices[15] = rect.m_v1;
	indices[0] = 2;
	indices[1] = 1;
	indices[2] = 0;
	indices[3] = 3;
	indices[4] = 1;
	indices[5] = 2;
	platform->End(context);
}

// a quad over the target, its corners moved by a texel, with optional texture coordinates
void SlSceneSSAOTask::DrawFullScreenQuad(SlRenderContext& context, const TexturePtr& target, const FloatRect* rectangle)
{
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_declaration = m_declaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	FloatRect rect;
	if (rectangle != 0)
	{
		rect = *rectangle;
	}
	else
	{
		rect.m_u0 = 0.0f;
		rect.m_v0 = 0.0f;
		rect.m_u1 = 1.0f;
		rect.m_v1 = 1.0f;
	}
	float* vertices;
	unsigned short* indices;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	const SlTexture* const texture = target.Get();
	vertices[0] = -1.0f - 1.0f / static_cast<float>(texture->m_width);
	vertices[1] = 1.0f / static_cast<float>(texture->m_height) + 1.0f;
	vertices[2] = rect.m_u0;
	vertices[3] = rect.m_v0;
	vertices[4] = -1.0f - 1.0f / static_cast<float>(texture->m_width);
	vertices[5] = 1.0f / static_cast<float>(texture->m_height) - 1.0f;
	vertices[6] = rect.m_u0;
	vertices[7] = rect.m_v1;
	vertices[8] = 1.0f - 1.0f / static_cast<float>(texture->m_width);
	vertices[9] = 1.0f / static_cast<float>(texture->m_height) + 1.0f;
	vertices[10] = rect.m_u1;
	vertices[11] = rect.m_v0;
	vertices[12] = 1.0f - 1.0f / static_cast<float>(texture->m_width);
	vertices[13] = 1.0f / static_cast<float>(texture->m_height) - 1.0f;
	vertices[14] = rect.m_u1;
	vertices[15] = rect.m_v1;
	indices[0] = 2;
	indices[1] = 1;
	indices[2] = 0;
	indices[3] = 3;
	indices[4] = 1;
	indices[5] = 2;
	platform->End(context);
}

// The occlusion composited onto the scene: the source, the blurred occlusion, the colour and
// the depth read; the depth reconstruction constants and the final parameters, and for height
// fog the inverse view-projection; the pass (8, or 6 / 7 with the final flag).
void SlSceneSSAOTask::SSAOMultiply(SlRenderContext& context, const TexturePtr& occlusion, const TexturePtr& source, const TexturePtr& target, unsigned int final)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	SlViewport viewport;
	SetupViewport(target, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlMaterial2* const material = m_material.Get();
	material->SetTexture(context, 0, &source);
	material->SetTexture(context, 1, &m_extra);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 0, sampler);
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 1, sampler);
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Linear);
		sampler.SetMagFilter(SlTextureFilter_Linear);
		sampler.SetMipFilter(SlTextureFilter_Point);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 2, sampler);
	}
	material->SetTexture(context, 2, &occlusion);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 3, sampler);
	}
	material->SetTexture(context, 3, &m_depth);
	SlCamera* const camera = m_sceneCamera->m_pCamera.Get();
	const float tanY = tanf(camera->GetFovY() * 0.5f);
	const float tanX = tanf(camera->m_fovY * 0.5f);
	const float cameraFar = camera->m_far;
	const float range = cameraFar - camera->m_near;
	float* constants = material->LockConstants(context, 0);
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[36 + i] = m_settings.m_tintColour[i];
	}
	constants[76] = cameraFar / range;
	constants[77] = (-camera->m_near * cameraFar) / range;
	constants[78] = tanY;
	constants[79] = tanX;
	bool heightFog = false;
	if (context.m_groundFog.Z() > 1e-06f)
	{
		heightFog = true;
		SlSimdMath::Transpose(SlSimdMath::Inverse(SlSimdMath::SlMat(context.m_viewProjection))).Store(constants + 88);
	}
	material->UnlockConstants(0);
	material->Set(context, final == 0 ? 8 : (heightFog ? 7 : 6), 0);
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
	material->Unset(context);
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// The occlusion at half size: the depth, the noise and the linear depth read; the projection
// and its inverse, the noise tiling and the eight sample vectors (four at the near radius and
// strength, four at the far), each strength scaled by the mean length of the eight vectors.
void SlSceneSSAOTask::SSAO2(SlRenderContext& context, const TexturePtr& depth, const TexturePtr& linearDepth, const TexturePtr&, const TexturePtr& target)
{
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	SlViewport viewport;
	SetupViewport(target, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlMaterial2* const material = m_material.Get();
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 0, sampler);
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Wrap);
		sampler.SetAddressV(SlTextureAddress_Wrap);
		material->SetSamplerState(context, 1, sampler);
	}
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 2, sampler);
	}
	material->SetTexture(context, 0, &depth);
	material->SetTexture(context, 1, &m_noise);
	material->SetTexture(context, 2, &linearDepth);
	if ((g_SlSceneSSAOTask_Cos45Guard & 1) == 0)
	{
		g_SlSceneSSAOTask_Cos45Guard |= 1;
		cos45 = cosf(kQuarterPi);
	}
	const float c = cos45;
	const float nearA = m_settings.m_radius1 * c;
	const float nearB = -c * m_settings.m_radius1;
	const float nearW = m_settings.m_falloffMul1;
	const float farA = m_settings.m_radius2 * c;
	const float farB = -c * m_settings.m_radius2;
	const float farW = m_settings.m_falloffMul2;
	float kernel[8][4] = { { nearA, nearB, nearB, nearW },{ nearB, nearB, nearB, nearW },
								{ nearB, nearB, nearA, nearW },{ nearA, nearB, nearA, nearW },
								{ farA, farA, farB, farW },{ farB, farA, farB, farW },
								{ farB, farA, farA, farW },{ farA, farA, farA, farW } };
	float total = 0.0f;
	for (int i = 0; i < 8; ++i)
	{
		total += sqrtf(kernel[i][2] * kernel[i][2] + kernel[i][0] * kernel[i][0] + kernel[i][1] * kernel[i][1]);
	}
	total = total * 0.125f;
	const float nearScale = total * nearW;
	kernel[0][3] = nearScale;
	kernel[1][3] = nearScale;
	kernel[2][3] = nearScale;
	kernel[3][3] = nearScale;
	const float farScale = total * farW;
	kernel[4][3] = farScale;
	kernel[5][3] = farScale;
	kernel[6][3] = farScale;
	kernel[7][3] = farScale;
	float* constants = material->LockConstants(context, 0);
	for (int i = 0; i < 4; ++i)
	{
		constants[80 + i] = nearScale;
		constants[84 + i] = farScale;
	}
	// the projection as it is, then its inverse
	const SlSimdMath::SlMat projection(context.m_projection);
	projection.Store(constants + 4);
	SlSimdMath::Inverse(projection).Store(constants + 20);
	constants[40] = static_cast<float>(linearDepth.Get()->m_width) / static_cast<float>(m_noise.Get()->m_width);
	constants[41] = static_cast<float>(linearDepth.Get()->m_height) / static_cast<float>(m_noise.Get()->m_height);
	constants[42] = 0.0f;
	constants[43] = 0.0f;
	for (int i = 0; i < 8; ++i)
	{
		for (int c4 = 0; c4 < 4; ++c4)
		{
			constants[44 + i * 4 + c4] = kernel[i][c4];
		}
	}
	material->UnlockConstants(0);
	material->Set(context, 3, 0);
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
	DrawFullScreenQuadOff(context, target, 0);
	SlRenderStateManager::PopState(context, 1);
	material->Unset(context);
	SlRenderer::PopViewport(context);
}

// The depth as linear view depth at half size (the inverse projection in the constants).
void SlSceneSSAOTask::LinearDepth(SlRenderContext& context, const TexturePtr&, const TexturePtr& target)
{
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	SlViewport viewport;
	SetupViewport(target, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlMaterial2* const material = m_material.Get();
	material->SetTexture(context, 0, &m_depth);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 0, sampler);
	}
	float* constants = material->LockConstants(context, 0);
	SlSimdMath::Inverse(SlSimdMath::SlMat(context.m_projection)).Store(constants + 20);
	material->UnlockConstants(0);
	material->Set(context, 2, 0);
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
	DrawFullScreenQuadOff(context, target, 0);
	SlRenderStateManager::PopState(context, 1);
	material->Unset(context);
	SlRenderer::PopViewport(context);
}

// a 3x3 box blur of the occlusion into the other target (the post material, pass 0xC)
void SlSceneSSAOTask::SSAOBlur(SlRenderContext& context, const TexturePtr& source, const TexturePtr& target)
{
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	SlViewport viewport;
	SetupViewport(target, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlMaterial2* const material = m_postMaterial.Get();
	material->SetTexture(context, 0, &source);
	{
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_None);
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		material->SetSamplerState(context, 0, sampler);
	}
	float* constants = material->LockConstants(context, 0);
	SSAOBlurWeightAndOffsets(source.Get()->m_width, source.Get()->m_height, constants + 16);
	material->UnlockConstants(0);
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
	material->Set(context, 12, 0);
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, target, 0);
	SlRenderStateManager::PopState(context, 1);
	material->Unset(context);
	SlRenderer::PopViewport(context);
}

// Not in the original game: one of its own programs drawn over the target, reading two textures by point, with eight
// values for the program. False when the program can't be made.
bool SlSceneSSAOTask::DrawPass(SlRenderContext& context, unsigned int pass, const TexturePtr& first, const TexturePtr& second, const TexturePtr& target,
	const float* values)
{
	IDirect3DDevice9* const device = context.m_pDevice;
	if (!SlSSAOPass_Create(device, pass))
	{
		return false;
	}
	SlRenderTarget renderTarget;
	renderTarget.m_colour[0].m_texture = target;
	SlRenderer::SetRenderTarget(context, renderTarget, 0, 0);
	SlViewport viewport;
	SetupViewport(target, viewport);
	SlRenderer::PushViewport(context, viewport);

	const unsigned int count = sizeof(kBlurStates) / sizeof(kBlurStates[0]);
	for (unsigned int i = 0; i < count; ++i)
	{
		SlSSAOBlur_SetState(context, kBlurStates[i], kBlurValues[i]);
	}
	device->SetVertexShader(g_SlSSAOPass_vertexShader);
	device->SetPixelShader(g_SlSSAOPass_pixelShaders[pass]);
	device->SetFVF(D3DFVF_XYZW | D3DFVF_TEX3 | D3DFVF_TEXCOORDSIZE4(0) | D3DFVF_TEXCOORDSIZE4(1) | D3DFVF_TEXCOORDSIZE4(2));
	const TexturePtr* const textures[kPassStages] = { &first, &second };
	for (unsigned int i = 0; i < kPassStages; ++i)
	{
		const DWORD stage = kPassFirstStage + i;
		device->SetTexture(stage, textures[i]->Get()->m_platform.m_pTexture);
		device->SetSamplerState(stage, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		device->SetSamplerState(stage, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		device->SetSamplerState(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, 0);
	}
	struct Vertex
	{
		float x, y, z, w, u, v, texelU, texelV;
		float values[8];
	};
	// the corners moved by half a pixel, so each pixel reads its own texel (Direct3D 9's pixel centres)
	const float halfX = 1.0f / static_cast<float>(target.Get()->m_width);
	const float halfY = 1.0f / static_cast<float>(target.Get()->m_height);
	Vertex quad[4];
	for (unsigned int i = 0; i < 4; ++i)
	{
		const float u = (i & 1) != 0 ? 1.0f : 0.0f;
		const float v = (i & 2) != 0 ? 1.0f : 0.0f;
		const Vertex corner = { u * 2.0f - 1.0f - halfX, 1.0f - v * 2.0f + halfY, 0.0f, 1.0f, u, v, halfX, halfY };
		quad[i] = corner;
		for (unsigned int j = 0; j < 8 && values != 0; ++j)
		{
			quad[i].values[j] = values[j];
		}
	}
	device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));

	// what the engine had (its later draws set their declaration and streams themselves)
	for (unsigned int i = 0; i < kPassStages; ++i)
	{
		device->SetTexture(kPassFirstStage + i, 0);
	}
	device->SetVertexShader(context.m_pVertexShader);
	device->SetPixelShader(context.m_pPixelShader);
	for (unsigned int i = 0; i < count; ++i)
	{
		SlSSAOBlur_RestoreState(context, kBlurStates[i], kBlurValues[i]);
	}
	SlRenderer::PopViewport(context);
	return true;
}

// Not in the original game (quality 1 and up): the occlusion blurred into the other target over the square the noise
// repeats over, each texel weighed by how near its linear depth is to the centre's, so the occlusion does not bleed across
// edges. The traced one gets its square root here, as the composite squares it. False when the programs cannot be made (the
// box blur is used instead).
bool SlSceneSSAOTask::BlurDepthAware(SlRenderContext& context, const TexturePtr& source, const TexturePtr& target, bool traced)
{
	return DrawPass(context, traced ? kPass_BlurTraced : (s_quality >= 2 ? kPass_Blur5 : kPass_Blur3), source, m_linearDepth, target, 0);
}

// Not in the original game (quality 2): the occlusion from the horizons around each pixel. False when its program can't be
// made (the original's is used instead).
bool SlSceneSSAOTask::RenderHorizons(SlRenderContext& context, const TexturePtr& linearDepth, const TexturePtr& normals, const TexturePtr& target)
{
	// the projection's scales and offsets, inverted for going from the screen to the view; the radius in the world's units,
	// the most of the screen's height it covers, and half the scales
	const SlSimdMath::SlMatrix4& projection = context.m_projection;
	const float scaleX = projection.row[0].X();
	const float scaleY = projection.row[1].Y();
	const float values[8] = { 1.0f / scaleX, 1.0f / scaleY, projection.row[2].X(), projection.row[2].Y(),
		kHorizonsRadius, kHorizonsMostScreen, scaleX * 0.5f, scaleY * 0.5f };
	return DrawPass(context, kPass_Horizons, linearDepth, normals, target, values);
}

void SlSceneSSAOTask::Finalise(SlRenderContext& context, unsigned int final)
{
	SSAOMultiply(context, m_result, m_source, m_output, final);
}

// the linear depth, the occlusion, its blur when enabled, and the result kept for Finalise
void SlSceneSSAOTask::Process(SlRenderContext& context, SlSceneManager*)
{
	if (m_enabled == 0)
	{
		return;
	}
	SlDisplay::BeginScene(context, 0);
	LinearDepth(context, m_depth, m_linearDepth);
	const bool traced = SlRayTracedLighting::DrawOcclusion(context, *m_normals.Get(), *m_occlusion.Get());  // not in the original
	if (!traced && (s_quality < 2 || !RenderHorizons(context, m_linearDepth, m_normals, m_occlusion)))
	{
		SSAO2(context, m_depth, m_linearDepth, m_normals, m_occlusion);
	}
	{
		TexturePtr occlusion = m_occlusion;
		TexturePtr spare = m_occlusionSpare;
		static int s_dumpFrame = 0;
		const char* const dumpFolder = SlSSAODump_Folder();
		if (dumpFolder != 0 && ++s_dumpFrame % 600 == 0 && s_dumpFrame <= 2400)
		{
			const int index = s_dumpFrame / 600;
			SlSSAODump_Save(context, occlusion, dumpFolder, index, "raw");
			SSAOBlur(context, occlusion, spare);
			SlSSAODump_Save(context, spare, dumpFolder, index, "box");
			if (BlurDepthAware(context, occlusion, spare, traced))
			{
				SlSSAODump_Save(context, spare, dumpFolder, index, "aware");
			}
		}
		if (m_blurEnabled != 0)
		{
			if (s_quality == 0 || !BlurDepthAware(context, occlusion, spare, traced))
			{
				SSAOBlur(context, occlusion, spare);
			}
			AssignBoth(occlusion, spare);
		}
		m_result = occlusion;
	}
	SlDisplay::EndScene(context, 0);
}

// The defaults (near / far radius 0.3, strength 4, 0.2, range 12000, 1.2, final 1, enabled
// off, blur on), the targets and work targets, the quad declaration, the downscale, post and
// occlusion materials ("mrssaodepth" for the forward renderer, else "mrssao"), and a 3x3 noise
// texture of random unit vectors.
void SlSceneSSAOTask::Init(SlRenderContext& context, const TexturePtr& source, const TexturePtr& depth, const TexturePtr& normals,
	const TexturePtr& extra, const TexturePtr& output)
{
	m_settings.m_radius1 = 0.3f;
	m_settings.m_falloffMul1 = 4.0f;
	m_settings.m_radius2 = 0.3f;
	m_settings.m_nearDistance = 0.2f;
	m_settings.m_falloffMul2 = 4.0f;
	m_settings.m_farDistance = 12000.0f;
	m_settings.m_unknown18[0] = 0.0f;
	m_settings.m_range = 1.2f;
	m_settings.m_unknown18[1] = 0.0f;
	m_settings.m_unknown24[0] = 0.0f;
	m_settings.m_unknown24[1] = 0.0f;
	m_settings.m_unknown24[2] = 0.0f;
	m_settings.m_tintColour[0] = 0.0f;
	m_settings.m_tintColour[1] = 0.0f;
	m_settings.m_tintColour[2] = 0.0f;
	m_settings.m_tintColour[3] = 1.0f;
	m_blurEnabled = 1;
	m_enabled = 0;
	m_showOnly = 0;
	m_postBlurGaussEnabled = 0;
	m_source = source;
	m_output = output;
	m_depth = depth;
	m_normals = normals;
	m_extra = extra;
	CreateRenderTargets(context, source);
	m_declaration = SlVertexDeclaration_Create();
	SlVertexAttribute* const elements = m_declaration->Open(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 2, SlVertexElementUsage_Position);
	elements[1].Set(0, 8, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	m_declaration->Close(context);
	{
		m_downscaleMaterial = SlMaterial2_Allocate();
		SlMaterial2* const material = m_downscaleMaterial.Get();
		{
			const SsaoMaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<19>::Calc("downscale.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			material->Instance(context, found);
		}
		const SsaoBindingPtr binding = SlMaterialBinding_Create();
		binding.Get()->Create(context, material->GetShader(context), m_declaration);
		material->m_binding = binding;
	}
	{
		m_postMaterial = SlMaterial2_Allocate();
		SlMaterial2* const material = m_postMaterial.Get();
		{
			const SsaoMaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<26>::Calc("scenepostprocess.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			material->Instance(context, found);
		}
		const SsaoBindingPtr binding = SlMaterialBinding_Create();
		binding.Get()->Create(context, material->GetShader(context), m_declaration);
		material->m_binding = binding;
	}
	{
		m_material = SlMaterial2_Allocate();
		SlMaterial2* const material = m_material.Get();
		if (SlRenderer_IsDeferredShading() != 0)
		{
			const SsaoMaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<16>::Calc("mrssao.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			material->Instance(context, found);
		}
		else
		{
			const SsaoMaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<21>::Calc("mrssaodepth.material",
				kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			material->Instance(context, found);
		}
		const SsaoBindingPtr binding = SlMaterialBinding_Create();
		binding.Get()->Create(context, material->GetShader(context), m_declaration);
		material->m_binding = binding;
	}
	// the noise: 3x3 random directions as colour bytes
	SlTextureCreationParams params;
	params.m_width = 3;
	params.m_height = 3;
	params.m_depth = 1;
	params.m_arraySize = 1;
	params.m_format = 1;
	params.m_renderTarget = 0;
	params.m_cubeMap = 0;
	m_noise = SlTexture_Create();
	SlTexture* const noise = m_noise.Get();
	noise->Create(context, params);
	SlTextureLock lock;
	SlTexture_Platform* const platform = &noise->m_platform;
	platform->Lock(context, &lock, 0, 0, 2);
	unsigned char* row = reinterpret_cast<unsigned char*>(lock.m_pBits);
	for (int y = 0; y < 3; ++y)
	{
		unsigned char* texel = row;
		for (int x = 0; x < 3; ++x)
		{
			const float dx = rand_FloatRange(0.0f, 2.0f) - 1.0f;
			const float dy = rand_FloatRange(0.0f, 2.0f) - 1.0f;
			const float dz = rand_FloatRange(0.0f, 2.0f) - 1.0f;
			texel[3] = 0xFF;
			const SlSimdMath::SlVector4 direction(SlSimdMath::Normalise3(SlSimdMath::SlVec(dx, dy, dz, 1.0f)));
			const float red = (direction.X() + 1.0f) * 0.5f;
			const float green = (direction.Y() + 1.0f) * 0.5f;
			const float blue = (direction.Z() + 1.0f) * 0.5f;
			texel[2] = static_cast<unsigned char>(red * 255.0f);
			texel[1] = static_cast<unsigned char>(green * 255.0f);
			texel[0] = static_cast<unsigned char>(blue * 255.0f);
			texel += 4;
		}
		row += lock.m_pitch;
	}
	platform->Unlock(context, &lock, 0, 0);
}
