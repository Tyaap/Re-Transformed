#include "SlSceneCamera.h"
#include "SlScenePSSMMaskTask.h"
#include "SlScenePSSMTask.h"
#include "SlRayTracedLighting.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlMaths/Common/SlQuickRand32.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlResPtr.h"
#include "SlSamplerState.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlTexture.inl"
#include "SlMaths/Common/SlSoftwareHalf.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlScenePSSMMaskTask_Platform.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlSceneAllocator.h"
#include "SlModel/Common/SlCamera.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlSceneTask.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include <d3d9.h>
#include <d3dcompiler.h>
#include <math.h>
#include <string.h>
#include <new>

class SlSceneManager;

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;

	const unsigned int kSteps = 11;
	const float kTenthPi = 0.31415927f;

	typedef SlResPtr<SlMaterial2> MaterialPtr;

	// Not from the original game. The original's soft shadow is the mean of a few point samples turned by a random angle
	// at each pixel, which leaves grain. These programs draw the mask's three kinds of pass (a split, the band blended
	// with the next split, the band the last split fades out in) from the same constants and textures, but weigh every
	// shadow texel around the point (5 by 5, or 7 by 7 points further apart when the filter is wider) by its distance:
	// the same softness without the grain.
	enum { kSmooth_Split, kSmooth_Blend, kSmooth_Fade, kSmooth_Kinds };
	const unsigned int kSmoothPoints[2] = { 5, 7 };
	IDirect3DPixelShader9* g_SlShadowSmooth_programs[kSmooth_Kinds][2][2] = { { { 0 } } };
	int g_SlShadowSmooth_broken = 0;

	// the program for a kind of pass, the packed depth textures (1) or the plain ones, 5 (0) or 7 (1) points across; 0 when
	// it can't be made (the material's own is left)
	IDirect3DPixelShader9* SlShadowSmooth_Get(IDirect3DDevice9* device, unsigned int kind, unsigned int packed, unsigned int wide)
	{
		// (c9 to c12, the original's sample points, hold the two splits' filters)
		static const char kSource[] =
			"float4 gSampleOffset : register(c7);\n"
			"float4 filterA[2] : register(c9);\n"
			"float4 filterB[2] : register(c11);\n"
			"float4 gScaleOffset : register(c13);\n"
			"float4 gNearFarPlane : register(c14);\n"
			"float4 gShadowMatrix[3] : register(c16);\n"
			"float4 gShadowMatrixB[3] : register(c20);\n"
			"float4 gSphereCentre : register(c23);\n"
			"sampler2D depthMap : register(s0);\n"
			"sampler2D shadowMap : register(s2);\n"
			"float Read(sampler2D map, float2 uv)\n"
			"{\n"
			"	float4 texel = tex2D(map, uv);\n"
			"#if PACKED\n"
			"	return dot(texel.rgb, float3(1, 0.00392156886, 1.53787005e-005));\n"
			"#else\n"
			"	return texel.x;\n"
			"#endif\n"
			"}\n"
			"float ViewZ(float2 uv)\n"
			"{\n"
			"	return gNearFarPlane.y / (Read(depthMap, uv) - gNearFarPlane.x);\n"
			"}\n"
			// how the surface goes on beside the point, over a pixel: towards the neighbour nearer in depth
			"float3 Along(float3 position, float2 uv, float2 ray, float2 uvStep, float2 rayStep)\n"
			"{\n"
			"	float after = ViewZ(uv + uvStep);\n"
			"	float before = ViewZ(uv - uvStep);\n"
			"	return abs(after + position.z) < abs(before + position.z) ? float3((ray + rayStep) * after, -after) - position :\n"
			"		position - float3((ray - rayStep) * before, -before);\n"
			"}\n"
			"float Shadow(float4 position, float bias, float3 alongX, float3 alongY, float4 m[3], float4 f[2])\n"
			"{\n"
			"	float z = dot(m[2], position) - bias;\n"
			"	float2 centre = float2(dot(m[0], position), dot(m[1], position));\n"
			"	float2 at = centre * f[0].xy;\n"
			// the surface's depth over the shadow texture, to compare each texel with the surface there: with one depth for all,
			// a lit surface at a slant to the light shades itself, more in a split with larger texels, which shows as a seam
			"	float3 x = float3(dot(m[0].xyz, alongX), dot(m[1].xyz, alongX), dot(m[2].xyz, alongX));\n"
			"	float3 y = float3(dot(m[0].xyz, alongY), dot(m[1].xyz, alongY), dot(m[2].xyz, alongY));\n"
			"	float area = x.x * y.y - x.y * y.x;\n"
			"	float2 slope = float2(x.z * y.y - y.z * x.y, y.z * x.x - x.z * y.x) / (abs(area) < 1e-20 ? 1e-20 : area);\n"
			"	float2 steepest = 6 * length(m[2].xyz) / float2(length(m[0].xyz), length(m[1].xyz));\n"
			"	slope = clamp(slope, -steepest, steepest);\n"
			"	float4 x0 = floor(at.x) + 0.5 - (POINTS / 2) + float4(0, 1, 2, 3);\n"
			"	float4 w0 = x0 - at.x;\n"
			"	w0 = saturate(1 - w0 * w0 * f[1].x);\n"
			"	float3 x1 = x0.xyz + 4;\n"
			"	float3 w1 = x1 - at.x;\n"
			"	w1 = saturate(1 - w1 * w1 * f[1].x);\n"
			"#if POINTS == 5\n"
			"	w1.yz = 0;\n"
			"#endif\n"
			"	x0 *= f[0].z;\n"
			"	x1 *= f[0].z;\n"
			"	float4 z0 = z + (x0 - centre.x) * slope.x;\n"
			"	float3 z1 = z + (x1 - centre.x) * slope.x;\n"
			"	float top = floor(at.y) + 0.5 - (POINTS / 2);\n"
			"	float sum = 0;\n"
			"	float total = 0;\n"
			"	[unroll] for (int i = 0; i < POINTS; ++i)\n"
			"	{\n"
			"		float v = (top + i) * f[0].w;\n"
			"		float down = (v - centre.y) * slope.y;\n"
			"		float weight = top + i - at.y;\n"
			"		weight = saturate(1 - weight * weight * f[1].x);\n"
			"		float4 near = float4(Read(shadowMap, float2(x0.x, v)), Read(shadowMap, float2(x0.y, v)),\n"
			"			Read(shadowMap, float2(x0.z, v)), Read(shadowMap, float2(x0.w, v)));\n"
			"		float row = dot(near >= z0 + down, w0);\n"
			"#if POINTS == 5\n"
			"		row += (Read(shadowMap, float2(x1.x, v)) >= z1.x + down) * w1.x;\n"
			"#else\n"
			"		float3 next = float3(Read(shadowMap, float2(x1.x, v)), Read(shadowMap, float2(x1.y, v)), Read(shadowMap, float2(x1.z, v)));\n"
			"		row += dot(next >= z1 + down, w1);\n"
			"#endif\n"
			"		sum += row * weight;\n"
			"		total += weight;\n"
			"	}\n"
			"	return sum / (total * (dot(w0, 1) + dot(w1, 1)));\n"
			"}\n"
			"float4 main(float3 v0 : TEXCOORD0, float3 v1 : TEXCOORD1) : COLOR0\n"
			"{\n"
			"	float2 uv = v0.xy / v0.z * gSampleOffset.xy + gSampleOffset.zw;\n"
			"	float2 ray = v1.xy / -v1.z;\n"
			"	float viewZ = ViewZ(uv);\n"
			"	float4 position = float4(ray * viewZ, -viewZ, 1);\n"
			"	float3 alongX = Along(position.xyz, uv, ray, float2(ddx(uv.x), 0), float2(ddx(ray.x), 0));\n"
			"	float3 alongY = Along(position.xyz, uv, ray, float2(0, ddy(uv.y)), float2(0, ddy(ray.y)));\n"
			"	float bias = pow(abs(position.z), gScaleOffset.z) * gScaleOffset.x + gScaleOffset.y;\n"
			"	float a = Shadow(position, bias, alongX, alongY, gShadowMatrix, filterA);\n"
			"#if KIND == 0\n"
			"	return a;\n"
			"#else\n"
			"	float inside = saturate((gNearFarPlane.z - length(position.xyz - gSphereCentre.xyz)) / gNearFarPlane.w);\n"
			"#if KIND == 1\n"
			"	return lerp(Shadow(position, bias, alongX, alongY, gShadowMatrixB, filterB), a, inside);\n"
			"#else\n"
			"	return float4(lerp(1, a, inside).xxx, a);\n"
			"#endif\n"
			"#endif\n"
			"}\n";
		if (g_SlShadowSmooth_broken != 0)
		{
			return 0;
		}
		IDirect3DPixelShader9*& program = g_SlShadowSmooth_programs[kind][packed][wide];
		if (program == 0)
		{
			const char* const digits[] = { "0", "1", "2" };
			const D3D_SHADER_MACRO macros[] = { { "KIND", digits[kind] }, { "PACKED", digits[packed] }, { "POINTS", wide != 0 ? "7" : "5" }, { 0, 0 } };
			ID3DBlob* code = 0;
			ID3DBlob* errors = 0;
			if (D3DCompile(kSource, sizeof(kSource) - 1, 0, macros, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
				device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &program) != D3D_OK)
			{
				program = 0;
				g_SlShadowSmooth_broken = 1;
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
			(g_SlShadowSmooth_broken != 0 ? g_SlSceneShaders_statBroken : g_SlSceneShaders_statMade) |= 16;
		}
		return program;
	}

	// The smooth program in place of the one the material has just set, from shadow quality 1. `scales` is the split's filter
	// scale, followed by the next split's for the blended band.
	void SlShadowSmooth_Set(SlRenderContext& context, unsigned int kind, bool packed, const SlTexture& shadow, const SlSimdMath::SlVector4* scales)
	{
		if (SlScenePSSMTask::s_quality == 0)
		{
			return;
		}
		const float width = static_cast<float>(shadow.m_width);
		const float height = static_cast<float>(shadow.m_height);
		const unsigned int filters = kind == kSmooth_Blend ? 2 : 1;
		// the reach in texels that spreads the weights as far as the original's points, at least enough to blend two texels
		float reach[2];
		unsigned int wide = 0;
		for (unsigned int i = 0; i < filters; ++i)
		{
			const float wanted = scales[i][0] * width * 1.25f;
			// (without blur only the nearest texel counts)
			const float least = SlScenePSSMMaskTask::s_blur == 0.0f ? 0.51f : 1.5f;
			reach[i] = wanted < least ? least : wanted;
			if (reach[i] > kSmoothPoints[0] * 0.5f)
			{
				wide = 1;
			}
		}
		IDirect3DPixelShader9* const program = SlShadowSmooth_Get(context.m_pDevice, kind, packed ? 1 : 0, wide);
		if (program == 0)
		{
			return;
		}
		float constants[16] = { 0.0f };
		for (unsigned int i = 0; i < filters; ++i)
		{
			const float half = kSmoothPoints[wide] * 0.5f;
			const float apart = reach[i] > half ? reach[i] / half : 1.0f;
			float* const filter = constants + i * 8;
			filter[0] = width / apart;
			filter[1] = height / apart;
			filter[2] = apart / width;
			filter[3] = apart / height;
			filter[4] = (apart / reach[i]) * (apart / reach[i]);
		}
		context.m_pDevice->SetPixelShaderConstantF(9, constants, filters * 2);
		context.m_pDevice->SetPixelShader(program);
	}
}

SlPrimitive* spHemiSpherePrim;  // 0x00BC6AA0
float SlScenePSSMMaskTask::s_blur = 0.12f;
static const float kLeastBlur = 1.6f;  // texels

float g_SlScenePSSMMaskTask_ForwardDepthBias;  // 0x00BC6AA4

// The mask material's constants (the target and shadow texture mappings, the filter taps, the
// softness, the depth reconstruction) and per split the matrix from the camera's view space
// into its band of the shadow texture and the filter's texel scale.
void SlScenePSSMMaskTask::SetupShadowConstantsAndMatrices(SlRenderContext& context, const TexturePtr& target, SlSimdMath::SlMatrix4* matrices, SlSimdMath::SlVector4* scales)
{
	const SlScenePSSMTask* const shadowTask = m_shadowTask.Get();
	const SlCamera* const camera = m_sceneCamera->m_pCamera.Get();
	const float cameraNear = camera->m_near;
	const float cameraFar = camera->m_far;
	const float range = cameraFar - cameraNear;
	const float depthScale = cameraFar / range;
	const float depthOffset = (-cameraNear * cameraFar) / range;
	const unsigned int splits = shadowTask->m_cascadeCount;
	// not in the original (one column of m_maxCascades rows): the shadow task's grid of splits
	const float columns = static_cast<float>(shadowTask->m_columns);
	const float rows = static_cast<float>(shadowTask->m_rows);
	const TexturePtr& shadow = SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture;
	const float texelX = 1.0f / static_cast<float>(shadow->m_width);
	const float texelY = 1.0f / static_cast<float>(shadow->m_height);
	SlMaterial2* const material = m_shadowsMaterial.Get();
	float* constants = material->LockConstants(context, 0);
	constants[28] = 0.5f;
	constants[29] = -0.5f;
	constants[30] = 0.5f / static_cast<float>(target->m_width) + 0.5f;
	constants[31] = 0.5f / static_cast<float>(target->m_height) + 0.5f;
	constants[32] = static_cast<float>((SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget
		: shadowTask->m_shadowTexture)->m_width) / columns / static_cast<float>(m_rotations->m_width);
	constants[33] = (static_cast<float>((SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget
		: shadowTask->m_shadowTexture)->m_height) / rows) / static_cast<float>(m_rotations->m_height);
	constants[34] = 0.0f;
	constants[35] = 0.0f;
	constants[36] = 0.0f;
	constants[37] = 0.0f;
	// the filter taps
	constants[38] = 0.527837f;
	constants[39] = -0.085868f;
	constants[40] = -0.040088f;
	constants[41] = 0.536087f;
	constants[42] = -0.670445f;
	constants[43] = -0.179949f;
	constants[44] = -0.419418f;
	constants[45] = -0.616039f;
	constants[46] = 0.440453f;
	constants[47] = -0.639399f;
	constants[48] = -0.757088f;
	constants[49] = 0.349334f;
	constants[50] = 0.574619f;
	constants[51] = 0.685879f;
	const float extent = shadowTask->m_reach * 2.0f;
	constants[52] = m_softNear / extent;
	constants[53] = m_softFar / extent;
	constants[54] = m_softness;
	if (SlRenderer_IsDeferredShading() == 0)
	{
		constants[53] -= g_SlScenePSSMMaskTask_ForwardDepthBias;
	}
	material->UnlockConstants(0);
	float* depth = material->LockConstants(context, 1);
	depth[0] = depthScale;
	depth[1] = depthOffset;
	depth[40] = static_cast<float>(shadow->m_width);
	depth[41] = static_cast<float>(shadow->m_height);
	material->UnlockConstants(1);
	for (unsigned int i = 0; i < splits; ++i)
	{
		SlSimdMath::SlMatrixStack::PushUnitMatrix();
		unsigned int column;
		unsigned int row;
		shadowTask->GetCell(i, column, row);
		const SlSimdMath::SlVector4 offset(SlSimdMath::SlVec(0.5f / static_cast<float>(shadow->m_width) + (static_cast<float>(column) + 0.5f) / columns,
			0.5f / static_cast<float>(shadow->m_height) + (static_cast<float>(row) + 0.5f) / rows, 0.0f, 0.0f));
		SlSimdMath::SlMatrixStack::TranslateV(offset);
		SlSimdMath::SlMatrixStack::Scale(0.5f / columns, -0.5f / rows, 1.0f);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_shadowTask.Get()->m_splitProjections[i]);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_shadowTask.Get()->m_splitViews[i]);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_sceneCamera->m_worldMatrix);
		SlSimdMath::SlMatrixStack::GetMatrix(&matrices[i]);
		SlSimdMath::SlMatrixStack::PopMatrix();
		// not in the original (each split's own number of texels, from the track, wider on the ground with each split): every
		// split's shadows as soft on the ground, so none begins with a step in the blur; no less than it takes to hide the
		// map's texels
		const float texel = 2.0f * shadowTask->m_viewSpheres[i].W() / static_cast<float>(shadowTask->m_size);
		float blur = s_blur / texel;
		blur = blur > kLeastBlur || s_blur == 0.0f ? blur : kLeastBlur;
		SlSimdMath::SlVector4& scale = scales[i];
		scale[0] = blur * texelX;
		scale[1] = texelY * blur;
		scale[3] = texelY * blur;
		scale[2] = blur * texelX;
	}
}

// a scene task named "ShadowMaskTask" with nothing made yet; the blur and softness defaults
SlScenePSSMMaskTask::SlScenePSSMMaskTask()
{
	m_fade = 0.8f;
	m_mode = 0;
	m_pSelf = this;
	m_name = "ShadowMaskTask";
	m_filterScale[0] = 2.0f;
	m_filterScale[1] = 2.0f;
	m_filterScale[2] = 4.0f;
	m_filterScale[3] = 8.0f;
	m_softNear = 0.01f;
	m_softFar = 0.1f;
	m_softness = 1.0f;
}

int SlScenePSSMMaskTask::Id() const  // 0x00645010
{
	return ClassId();
}

int SlScenePSSMMaskTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlScenePSSMMaskTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// everything the task holds dropped when the last reference goes
void SlScenePSSMMaskTask::OnRefCount0()
{
	m_shadowTask.Reset();
	m_downscaleMaterial.Reset();
	m_shadowsMaterial.Reset();
	m_depth.Reset();
	m_rotations.Reset();
	m_hemiSphere.Reset();
	m_box.Reset();
	m_screenQuad.Reset();
	m_halfColour.Reset();
	m_quarter.Reset();
}

// Not in the original: the radius within which a split is drawn unblended, about the split's own centre. The shader measures
// the blend with the next split from there, from 1 at the faded radius to 0 at the sphere's edge; the original instead moves
// the whole sphere towards the camera, which meets the blend only straight ahead, so to the sides the blend began part way:
// a circular seam. No smaller than what holds the previous split's sphere, which the blended band is not to draw over, nor
// than what covers the picture's corners from the split's centre: the sphere is drawn as its far half only.
static float SlScenePSSMMaskTask_InnerRadius(const SlScenePSSMTask& task, unsigned int split, float fade)
{
	const SlSimdMath::SlVector4& sphere = task.m_viewSpheres[split];
	const float radius = sphere[3];
	float inner = fade * radius;
	const SlResPtr<SlCamera> camera = task.m_sceneCamera->m_pCamera;
	const float tanY = tanf(camera->GetFovY() * 0.5f);
	const float tanX = tanf(camera->m_fovY * 0.5f);
	const float covers = fabsf(sphere[2]) * sqrtf(tanX * tanX + tanY * tanY) * 1.04f;  // (a little more: the mesh's flat sides)
	inner = covers > inner ? covers : inner;
	if (split != 0)
	{
		const SlSimdMath::SlVector4& previous = task.m_viewSpheres[split - 1];
		const float x = sphere[0] - previous[0];
		const float y = sphere[1] - previous[1];
		const float z = sphere[2] - previous[2];
		const float held = sqrtf(x * x + y * y + z * z) + previous[3];
		inner = held > inner ? held : inner;
	}
	const float most = 0.95f * radius;
	return inner < most ? inner : most;
}

// Not in the original: the fourth split, of the whole world, is drawn in all of its map, not in the sphere round the casters.
// Ground and walls reach past that sphere, and were lit there though the shadow of what is in it falls on them. Sets the
// world matrix to the map's box; false when the split is not the world's, or its box reaches past the camera's far plane.
bool SlScenePSSMMaskTask::SetWorldBox(SlRenderContext& context, unsigned int split)
{
	const SlScenePSSMTask& task = *m_shadowTask.Get();
	if (task.m_worldDepth == 0.0f || task.m_useWorldSphere[split] == 0 || m_box.Get() == 0)
	{
		return false;
	}
	const SlSimdMath::SlVector4& sphere = task.m_worldSpheres[split];
	const float radius = sqrtf(sphere[3]);
	const SlSimdMath::SlVector4* const light = task.m_lightMatrix.row;
	const SlSimdMath::SlMatrix4& camera = m_sceneCamera->m_worldMatrix;
	// (within the filter's reach of the edge it would read the next split's cell)
	const float side = radius * (1.0f - 16.0f / static_cast<float>(task.m_size));
	// how far along the camera's view the box's near end and each unit of its depth go
	float nearEnd = 0.0f;
	float across = 0.0f;
	float deeper = 0.0f;
	float wide[2] = { 0.0f, 0.0f };
	for (int axis = 0; axis < 3; ++axis)
	{
		nearEnd -= (sphere[axis] + light[2][axis] * radius - camera.row[3][axis]) * camera.row[2][axis];
		deeper += light[2][axis] * camera.row[2][axis];
		wide[0] += light[0][axis] * camera.row[2][axis];
		wide[1] += light[1][axis] * camera.row[2][axis];
	}
	across = (fabsf(wide[0]) + fabsf(wide[1])) * side;
	const float most = 0.99f * m_sceneCamera->m_pCamera->m_far - nearEnd - across;
	float depth = task.m_worldDepth;
	if (deeper > 0.0f && depth * deeper > most)
	{
		depth = most / deeper;
	}
	if (most <= 0.0f || depth < 2.0f * radius)
	{
		return false;
	}
	SlSimdMath::SlMatrix4 world;
	for (int axis = 0; axis < 3; ++axis)
	{
		world.row[0][axis] = light[0][axis] * side;
		world.row[1][axis] = light[1][axis] * side;
		world.row[2][axis] = light[2][axis] * depth * 0.5f;
		world.row[3][axis] = sphere[axis] + light[2][axis] * (radius - depth * 0.5f);
		world.row[axis][3] = 0.0f;
	}
	world.row[3][3] = 1.0f;
	SlModelLibrary::SetWorldMatrix(context, world);
	float* constants = m_shadowsMaterial->LockConstants(context, 0);
	SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
	SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
	m_shadowsMaterial->UnlockConstants(0);
	return true;
}

// The shadow mask, split by split: each split's sphere is marked in the stencil (its faded
// edge, and the previous split's sphere taken away), then the mask is drawn where marked with
// that split's shadow matrix; between splits the faded band is drawn again blending both
// splits, and after the last split the band fades out.
void SlScenePSSMMaskTask::RenderSplits(SlRenderContext& context)
{
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	SlSimdMath::SlMatrix4 matrices[4];
	SlSimdMath::SlVector4 scales[4];
	SetupShadowConstantsAndMatrices(context, m_depth, matrices, scales);
	const SlScenePSSMTask* const shadowTask = m_shadowTask.Get();
	const unsigned int splits = shadowTask->m_cascadeCount;
	const float fade = m_fade;
	// (not in the original: for the smooth filter)
	const SlTexture& shadowMap = *(SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture).Get();
	// (the two states start as the stack leaves them; only the bits under their masks are used)
	SlRenderState stencil;
	SlRenderState mask;
	for (unsigned int i = 0; i < splits; ++i)
	{
		const SlSimdMath::SlVector4 sphere = shadowTask->m_viewSpheres[i];
		const unsigned int first = i == 0;
		const float radius = sphere[3];
		const float inner = SlScenePSSMMaskTask_InnerRadius(*shadowTask, i, fade);  // not in the original: see there
		const bool box = SetWorldBox(context, i);  // not in the original: see there
		const SlResPtr<SlPrimitive>& shape = box ? m_box : m_hemiSphere;
		if (!box)
		{
			SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
			const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
			SlSimdMath::SlMatrixStack::TranslateV(centre);
			const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(inner, inner, inner, inner);
			SlSimdMath::SlMatrixStack::ScaleV(radius);
			SlSimdMath::SlMatrix4 world;
			SlSimdMath::SlMatrixStack::GetMatrix(&world);
			SlSimdMath::SlMatrixStack::PopMatrix();
			SlModelLibrary::SetWorldMatrix(context, world);
			float* constants = m_shadowsMaterial->LockConstants(context, 0);
			SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
			SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
			m_shadowsMaterial->UnlockConstants(0);
		}
		{
			stencil.m_bits.m_depthEnable = 1;
			stencil.m_bits2.m_depthEnable = 0;
			stencil.m_bits.m_depthWriteEnable = 0;
			stencil.m_bits2.m_depthWriteEnable = 0;
			stencil.m_bits.m_cullEnable = 1;
			stencil.m_bits2.m_cullEnable = 0;
			stencil.m_bits.m_colourWriteMask = 0;
			stencil.m_bits2.m_colourWriteMask = 0;
			stencil.m_bits.m_stencilEnable = 1;
			stencil.m_bits2.m_stencilEnable = 0;
			stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
			stencil.m_bits2.m_stencilFunc = 0;
			stencil.m_bits.m_stencilRef = 1;
			stencil.m_bits2.m_stencilRef = 0;
			stencil.m_bits.m_stencilWriteMask = 0xFF;
			stencil.m_bits2.m_stencilWriteMask = 0;
			stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
			stencil.m_bits2.m_stencilDepthFail = 0;
			stencil.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
			stencil.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
			stencil.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
			stencil.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
			SlRenderStateManager::PushState(context, stencil, 1);
			SlMaterial2* const material = m_shadowsMaterial.Get();
			material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
			shape->Draw(context);
			if (box)
			{
				// not in the original: what is in front of the box (the camera can be outside it) is taken away again
				SlRenderState front;
				front.m_bits.m_cullCounterClockwise = 0;
				front.m_bits2.m_cullCounterClockwise = 0;
				front.m_masks[0] = SlRenderStateMask0_CullCounterClockwise;
				front.m_bits.m_stencilRef = 0;
				front.m_bits2.m_stencilRef = 0;
				front.m_masks[2] = SlRenderStateMask2_StencilRef;
				SlRenderStateManager::PushState(context, front, 1);
				shape->Draw(context);
				SlRenderStateManager::PopState(context, 1);
			}
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
		if (i != 0)
		{
			const SlSimdMath::SlVector4& previous = shadowTask->m_viewSpheres[i - 1];
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(previous.X(), previous.Y(), previous[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(previous.W(), previous.W(), previous.W(), previous.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 0;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
				stencil.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
				stencil.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
				stencil.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			if (!box || !SetWorldBox(context, i))
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
		}
		mask.m_bits.m_depthEnable = 0;
		mask.m_bits2.m_depthEnable = 0;
		mask.m_bits.m_depthWriteEnable = 0;
		mask.m_bits2.m_depthWriteEnable = 0;
		mask.m_bits.m_cullEnable = 1;
		mask.m_bits2.m_cullEnable = 0;
		mask.m_bits.m_stencilEnable = 1;
		mask.m_bits2.m_stencilEnable = 0;
		mask.m_bits.m_stencilRef = 1;
		mask.m_bits2.m_stencilRef = 0;
		mask.m_bits.m_stencilWriteMask = 0;
		mask.m_bits2.m_stencilWriteMask = 0;
		mask.m_bits.m_stencilFunc = SlCompareFunc_Equal;
		mask.m_bits2.m_stencilFunc = 0;
		mask.m_masks[1] = 0;
		mask.m_masks[3] = 0;
		mask.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
		mask.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
		SlRenderStateManager::PushState(context, mask, 1);
		float* constants = m_shadowsMaterial->LockConstants(context, 1);
		constants[4] = scales[i][0];
		constants[5] = scales[i][1];
		constants[6] = scales[i][2];
		constants[7] = scales[i][3];
		SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
		m_shadowsMaterial->UnlockConstants(1);
		const void* const shadowTexture = &(SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture);
		{
			SlMaterial2* const material = m_shadowsMaterial.Get();
			SlSamplerState sampler;
			sampler.SetMinFilter(SlTextureFilter_Point);
			sampler.SetMagFilter(SlTextureFilter_Point);
			sampler.SetMipFilter(SlTextureFilter_Point);
			sampler.SetAddressU(SlTextureAddress_Clamp);
			sampler.SetAddressV(SlTextureAddress_Clamp);
			material->SetSamplerState(context, 0, sampler);
			material->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
			material->SetSamplerState(context, 2, sampler);
			material->SetTexture(context, 2, shadowTexture);
			sampler.SetMinFilter(SlTextureFilter_Point);
			sampler.SetMagFilter(SlTextureFilter_Point);
			sampler.SetAddressU(SlTextureAddress_Wrap);
			sampler.SetAddressV(SlTextureAddress_Wrap);
			material->SetSamplerState(context, 1, sampler);
			material->SetTexture(context, 1, &m_rotations);
		}
		SlMaterial2* const material = m_shadowsMaterial.Get();
		material->Set(context, m_altDepth.Get() != 0 ? first * 2 + 17 : first * 2 + 2, 0);
		SlShadowSmooth_Set(context, kSmooth_Split, m_altDepth.Get() != 0, shadowMap, &scales[i]);
		shape->Draw(context);
		material->Unset(context);
		SlRenderStateManager::PopState(context, 1);
		if (box)
		{
			continue;  // (drawn to its edges)
		}
		// the faded band: the sphere marked, its faded part taken away, then the band drawn
		if (i < splits - 1)
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 1;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
				stencil.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
				stencil.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
				stencil.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(inner, inner, inner, inner);
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 0;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
				stencil.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
				stencil.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
				stencil.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			mask.m_bits.m_depthEnable = 0;
			mask.m_bits2.m_depthEnable = 0;
			mask.m_bits.m_depthWriteEnable = 0;
			mask.m_bits2.m_depthWriteEnable = 0;
			mask.m_bits.m_cullEnable = 1;
			mask.m_bits2.m_cullEnable = 0;
			mask.m_bits.m_stencilEnable = 1;
			mask.m_bits2.m_stencilEnable = 0;
			mask.m_bits.m_stencilRef = 1;
			mask.m_bits2.m_stencilRef = 0;
			mask.m_bits.m_stencilWriteMask = 0;
			mask.m_bits2.m_stencilWriteMask = 0;
			mask.m_bits.m_stencilFunc = SlCompareFunc_Equal;
			mask.m_bits2.m_stencilFunc = 0;
			mask.m_masks[1] = 0;
			mask.m_masks[3] = 0;
			mask.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
			mask.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
			SlRenderStateManager::PushState(context, mask, 1);
			constants = m_shadowsMaterial->LockConstants(context, 1);
			constants[2] = radius;
			constants[3] = radius - inner;
			constants[4] = scales[i][0];
			constants[5] = scales[i][1];
			constants[6] = scales[i][2];
			constants[7] = scales[i][3];
			SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
			memcpy(constants + 20, &scales[i + 1], sizeof(float) * 4);
			SlMatrix4_StoreTransposed3x4(constants + 24, matrices[i + 1]);
			memcpy(constants + 36, &sphere, sizeof(float) * 4);
			m_shadowsMaterial->UnlockConstants(1);
			{
				SlMaterial2* const material = m_shadowsMaterial.Get();
				SlSamplerState sampler;
				sampler.SetMinFilter(SlTextureFilter_Point);
				sampler.SetMagFilter(SlTextureFilter_Point);
				sampler.SetMipFilter(SlTextureFilter_Point);
				sampler.SetAddressU(SlTextureAddress_Clamp);
				sampler.SetAddressV(SlTextureAddress_Clamp);
				material->SetSamplerState(context, 0, sampler);
				material->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
				material->SetSamplerState(context, 2, sampler);
				material->SetTexture(context, 2, shadowTexture);
				sampler.SetMinFilter(SlTextureFilter_Point);
				sampler.SetMagFilter(SlTextureFilter_Point);
				sampler.SetAddressU(SlTextureAddress_Wrap);
				sampler.SetAddressV(SlTextureAddress_Wrap);
				material->SetSamplerState(context, 1, sampler);
				material->SetTexture(context, 1, &m_rotations);
			}
			material->Set(context, m_altDepth.Get() != 0 ? first + 20 : first + 5, 0);
			SlShadowSmooth_Set(context, kSmooth_Blend, m_altDepth.Get() != 0, shadowMap, &scales[i]);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
		else
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 1;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
				stencil.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
				stencil.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
				stencil.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(inner, inner, inner, inner);
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 0;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
				stencil.m_masks[3] = SlRenderStateMask3_StencilDepthFail;
				stencil.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
				stencil.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			mask.m_bits.m_depthEnable = 0;
			mask.m_bits2.m_depthEnable = 0;
			mask.m_bits.m_depthWriteEnable = 0;
			mask.m_bits2.m_depthWriteEnable = 0;
			mask.m_bits.m_cullEnable = 1;
			mask.m_bits2.m_cullEnable = 0;
			mask.m_bits.m_stencilEnable = 1;
			mask.m_bits2.m_stencilEnable = 0;
			mask.m_bits.m_stencilRef = 1;
			mask.m_bits2.m_stencilRef = 0;
			mask.m_bits.m_stencilWriteMask = 0;
			mask.m_bits2.m_stencilWriteMask = 0;
			mask.m_bits.m_stencilFunc = SlCompareFunc_Equal;
			mask.m_bits2.m_stencilFunc = 0;
			mask.m_masks[1] = 0;
			mask.m_masks[3] = 0;
			mask.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
			mask.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
			SlRenderStateManager::PushState(context, mask, 1);
			constants = m_shadowsMaterial->LockConstants(context, 1);
			constants[2] = radius;
			constants[3] = radius - inner;
			constants[4] = scales[i][0];
			constants[5] = scales[i][1];
			constants[6] = scales[i][2];
			constants[7] = scales[i][3];
			SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
			memcpy(constants + 36, &sphere, sizeof(float) * 4);
			m_shadowsMaterial->UnlockConstants(1);
			{
				SlMaterial2* const material = m_shadowsMaterial.Get();
				SlSamplerState sampler;
				sampler.SetMinFilter(SlTextureFilter_Point);
				sampler.SetMagFilter(SlTextureFilter_Point);
				sampler.SetMipFilter(SlTextureFilter_Point);
				sampler.SetAddressU(SlTextureAddress_Clamp);
				sampler.SetAddressV(SlTextureAddress_Clamp);
				material->SetSamplerState(context, 0, sampler);
				material->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
				material->SetSamplerState(context, 2, sampler);
				material->SetTexture(context, 2, shadowTexture);
				sampler.SetMinFilter(SlTextureFilter_Point);
				sampler.SetMagFilter(SlTextureFilter_Point);
				sampler.SetAddressU(SlTextureAddress_Wrap);
				sampler.SetAddressV(SlTextureAddress_Wrap);
				material->SetSamplerState(context, 1, sampler);
				material->SetTexture(context, 1, &m_rotations);
			}
			unsigned int pass;
			if (m_altDepth.Get() == 0)
			{
				pass = shadowTask->m_useWorldSphere[i] != 0 ? first * 2 + 2 : first * 2 + 9;
			}
			else
			{
				pass = shadowTask->m_useWorldSphere[i] != 0 ? first * 2 + 17 : first * 2 + 24;
			}
			material->Set(context, pass, 0);
			SlShadowSmooth_Set(context, shadowTask->m_useWorldSphere[i] != 0 ? kSmooth_Split : kSmooth_Fade, m_altDepth.Get() != 0, shadowMap, &scales[i]);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
	}
	SlRenderer::PopViewport(context);
}

// the hemisphere primitive dropped (the shared one forgotten when this was its last reference)
void SlScenePSSMMaskTask::ReleaseHemiSphere()
{
	SlPrimitive* const hemisphere = m_hemiSphere.Get();
	if (hemisphere != 0 && InterlockedExchangeAdd(&hemisphere->m_refCount, 0) == 1)
	{
		spHemiSpherePrim = 0;
	}
	m_hemiSphere.Reset();
}

SlScenePSSMMaskTask::~SlScenePSSMMaskTask()
{
	ReleaseHemiSphere();
}

void SlScenePSSMMaskTask::ReleaseRenderTargetsForResize()
{
	m_quarter = TexturePtr();
	m_altDepth = m_quarter;
	m_halfColour = m_altDepth;
	m_halfDepth = m_halfColour;
	m_depth = m_halfDepth;
	m_normals = m_depth;  // not in the original
	m_renderTarget.m_colour[0].m_texture = TexturePtr();
	m_renderTarget.m_depth = TexturePtr();
}

void SlScenePSSMMaskTask::SetTargets(SlRenderContext& context, const TexturePtr& target, const TexturePtr& depth, const TexturePtr& third)
{
	bool resized = false;
	if (m_depth.Get() != 0)
	{
		resized = m_depth->m_width != depth->m_width || m_depth->m_height != depth->m_height;
	}
	if (m_halfDepth.Get() == 0 || resized)
	{
		if (SlRenderer_IsDeferredShading() != 0)
		{
			m_halfDepth = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_INTZ, 1, 0);
			const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
			m_halfColour = halfB;
		}
		else
		{
			m_halfDepth = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_D24S8, 1, 0);
			const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
			m_halfColour = halfB;
		}
		const TexturePtr quarter = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 2, depth->m_height >> 2, SlTextureFormat_A8R8G8B8, 1, 0);
		m_quarter = quarter;
	}
	m_depth = depth;
	m_altDepth = third;
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_depth = depth;
}

// Not in the original: the box SetWorldBox places
static void CreateBox(SlRenderContext& context, SlResPtr<SlPrimitive>& box)
{
	if (box.Get() != 0)
	{
		return;
	}
	SlResPtr<SlVertexDeclaration> declaration = SlVertexDeclaration_Create();
	SlVertexAttribute* const elements = declaration.Get()->Open(context, 1);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	declaration.Get()->Close(context);
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 8;
	vertexParams.stride = declaration.Get()->GetStride(0);
	vertexParams.dynamic = 0;
	const SlResPtr<SlVertexStream> vertexStream = SlVertexStream_Create();
	vertexStream.Get()->Create(context, &vertexParams);
	SlVertexLock vertexLock = { vertexStream.Get()->m_stride, 0 };
	vertexStream.Get()->m_platform.Lock(context, 0, 0, &vertexLock);
	float* const vertex = static_cast<float*>(vertexLock.data);
	for (unsigned int i = 0; i < 8; ++i)
	{
		for (unsigned int axis = 0; axis < 3; ++axis)
		{
			vertex[i * 3 + axis] = (i >> axis & 1) != 0 ? 1.0f : -1.0f;
		}
	}
	vertexStream.Get()->m_platform.Unlock(context);
	// each side's corners, anticlockwise from outside like the hemisphere's
	static const unsigned short kSides[6][4] = { { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 }, { 4, 5, 7, 6 }, { 0, 2, 3, 1 } };
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 36;
	indexParams.dynamic = 0;
	const SlResPtr<SlIndexStream> indexStream = SlIndexStream_Create();
	indexStream.Get()->Create(context, &indexParams);
	SlIndexLock indexLock = { indexStream.Get()->m_indexSize, 0 };
	indexStream.Get()->m_platform.Lock(context, 0, 0, &indexLock);
	unsigned short* index = static_cast<unsigned short*>(indexLock.data);
	for (unsigned int side = 0; side < 6; ++side)
	{
		static const unsigned int kCorners[6] = { 0, 1, 2, 0, 2, 3 };
		for (unsigned int i = 0; i < 6; ++i)
		{
			*index++ = kSides[side][kCorners[i]];
		}
	}
	indexStream.Get()->m_platform.Unlock(context);
	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = SlResPtr<SlMaterial2>();
	params.m_declaration = declaration;
	params.m_indices = indexStream;
	params.m_streams[0] = vertexStream;
	box = SlPrimitive_Create();
	box.Get()->Create(context, &params);
}

void SlScenePSSMMaskTask_Platform::Init(SlRenderContext& context)
{
	CreateBox(context, m_box);  // not in the original
	if (spHemiSpherePrim != 0)
	{
		m_hemiSphere = SlResPtr<SlPrimitive>(spHemiSpherePrim);
	}
	if (m_hemiSphere.Get() != 0)
	{
		return;
	}
	SlResPtr<SlVertexDeclaration> declaration = SlVertexDeclaration_Create();
	SlVertexAttribute* const elements = declaration.Get()->Open(context, 1);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);  // the position: three floats
	declaration.Get()->Close(context);
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = kSteps * kSteps;
	vertexParams.stride = declaration.Get()->GetStride(0);
	vertexParams.dynamic = 0;
	const SlResPtr<SlVertexStream> vertexStream = SlVertexStream_Create();
	vertexStream.Get()->Create(context, &vertexParams);
	SlVertexLock vertexLock = { vertexStream.Get()->m_stride, 0 };
	vertexStream.Get()->m_platform.Lock(context, 0, 0, &vertexLock);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = (kSteps - 1) * kSteps * 6;
	indexParams.dynamic = 0;
	const SlResPtr<SlIndexStream> indexStream = SlIndexStream_Create();
	indexStream.Get()->Create(context, &indexParams);
	SlIndexLock indexLock = { indexStream.Get()->m_indexSize, 0 };
	indexStream.Get()->m_platform.Lock(context, 0, 0, &indexLock);
	float* vertex = static_cast<float*>(vertexLock.data);
	unsigned short* index = static_cast<unsigned short*>(indexLock.data);
	unsigned short corner = 0;
	for (unsigned int ring = 0; ring <= kSteps - 1; ++ring)
	{
		const float latitude = static_cast<float>(ring) * kTenthPi;
		const float radius = sinf(latitude);
		const float height = cosf(latitude);
		for (unsigned int step = 0; step <= kSteps - 1; ++step)
		{
			const float longitude = static_cast<float>(step) * kTenthPi;
			const float x = cosf(longitude) * radius;
			const float z = sinf(longitude) * -radius;
			vertex += 3;
			vertex[-3] = x;
			vertex[-2] = height;
			vertex[-1] = z;
			if (ring != kSteps - 1)
			{
				const unsigned short below = corner + kSteps;
				index[0] = below;
				index[1] = corner;
				index[2] = below - 1;
				index[3] = below;
				index[4] = below - 10;
				index[5] = corner;
				index += 6;
				++corner;
			}
		}
	}
	vertexStream.Get()->m_platform.Unlock(context);
	indexStream.Get()->m_platform.Unlock(context);
	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = SlResPtr<SlMaterial2>();
	params.m_declaration = declaration;
	params.m_indices = indexStream;
	params.m_streams[0] = vertexStream;
	m_hemiSphere = SlPrimitive_Create();
	m_hemiSphere.Get()->Create(context, &params);
	spHemiSpherePrim = m_hemiSphere.Get();
}

void SlScenePSSMMaskTask::SetupViewport(const TexturePtr& texture, SlViewport& viewport)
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

// Guessed: name. The split's shadow constants (buffer 1 of the shadow material): its scale and its matrix (with
// twoSplits the next split's as well) and, with fadeSphere, the sphere's fade depths and the sphere itself.
static inline void RenderSplits2_SetShadowConstants(SlRenderContext& context, SlMaterial2* material,
	const SlSimdMath::SlVector4& sphere, float fade, const SlSimdMath::SlVector4* scales,
	const SlSimdMath::SlMatrix4* matrices, unsigned int i, bool fadeSphere, bool twoSplits)
{
	float* constants = material->LockConstants(context, 1);
	if (fadeSphere)
	{
		constants[2] = sphere[3];
		constants[3] = sphere[3] - fade * sphere[3];
	}
	memcpy(constants + 4, &scales[i], sizeof(float) * 4);
	if (twoSplits)
	{
		memcpy(constants + 20, &scales[i + 1], sizeof(float) * 4);
	}
	SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
	if (twoSplits)
	{
		SlMatrix4_StoreTransposed3x4(constants + 24, matrices[i + 1]);
	}
	if (fadeSphere)
	{
		memcpy(constants + 36, &sphere, sizeof(float) * 4);
	}
	material->UnlockConstants(1);
}

// The soft shadow mask: the depth is reduced to half size, the splits' masks are drawn there,
// blurred down to a quarter, and then composited at full size, where each split's edges and
// faded bands are drawn again at full resolution.
void SlScenePSSMMaskTask::RenderSplits2(SlRenderContext& context)
{
	const SlScenePSSMTask* const shadowTask = m_shadowTask.Get();
	const unsigned int splits = shadowTask->m_cascadeCount;
	const void* const shadowTexture = &(SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture);
	SlViewport viewport;
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	SlMaterial2* const mask = m_shadowsMaterial.Get();
	SlMaterial2* const filter = m_downscaleMaterial.Get();
	SlSamplerState pointSampler;
	pointSampler.SetAddressU(SlTextureAddress_Clamp);
	pointSampler.SetAddressV(SlTextureAddress_Clamp);
	pointSampler.SetMinFilter(SlTextureFilter_Point);
	pointSampler.SetMagFilter(SlTextureFilter_Point);
	SlSamplerState blurSampler;
	blurSampler.SetAddressU(SlTextureAddress_Clamp);
	blurSampler.SetAddressV(SlTextureAddress_Clamp);
	blurSampler.SetMinFilter(SlTextureFilter_Linear);
	blurSampler.SetMagFilter(SlTextureFilter_Linear);
	SlSamplerState softSampler;
	softSampler.SetAddressU(SlTextureAddress_Wrap);
	softSampler.SetAddressV(SlTextureAddress_Wrap);
	softSampler.SetMinFilter(SlTextureFilter_Point);
	softSampler.SetMagFilter(SlTextureFilter_Point);
	mask->SetSamplerState(context, 3, blurSampler);
	mask->SetTexture(context, 3, &m_quarter);
	mask->SetSamplerState(context, 0, pointSampler);
	mask->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
	mask->SetTexture(context, 2, shadowTexture);
	mask->SetSamplerState(context, 2, pointSampler);
	mask->SetSamplerState(context, 1, softSampler);
	mask->SetTexture(context, 1, &m_rotations);
	// the depth reduced to half size: the farthest of each 2x2 block
	SlRenderState state;
	{
		SlRenderTarget target;
		target.m_depth = m_halfDepth;
		target.m_colour[0].m_texture = m_halfColour;
		SlRenderer::SetRenderTarget(context, target, 0, 0);
		SlRenderer_Platform::ClearRenderTarget(context, m_clear);
		SetupViewport(m_halfDepth, viewport);
		SlRenderer::PushViewport(context, viewport);
	}
	{
		const float texelX = 1.0f / static_cast<float>(m_depth->m_width);
		const float texelY = 1.0f / static_cast<float>(m_depth->m_height);
		{
			float x0 = texelX * 0.5f;
			float y0 = texelY * 0.5f;
			float x1 = texelX * 1.5f;
			float y1 = texelY * 1.5f;
			SlConstantBuffer* const buffer = m_downscaleMaterial->m_pConstantBuffers[0];
			float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
			if (constants != 0)  // not in the original: the test
			{
				constants[0] = x0;
				constants[1] = y0;
				constants[4] = x1;
				constants[5] = y0;
				constants[8] = x0;
				constants[9] = y1;
				constants[12] = x1;
				constants[13] = y1;
			}
			if (buffer != 0)
			{
				buffer->Unlock();
			}
		}
	}
	state.m_bits.m_depthFunc = SlCompareFunc_Always;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_colourWriteMask = 0;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 1;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Replace;
	state.m_bits2.m_stencilPass = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilRef = 1;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilFail = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[1] = SlRenderStateMask1_DepthFunc | SlRenderStateMask1_ColourWriteMask;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	SlRenderStateManager::PushState(context, state, 0);
	filter->SetSamplerState(context, 0, pointSampler);
	filter->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
	{
		filter->Set(context, m_altDepth.Get() != 0 ? 6 : 2, 0);
		m_screenQuad->Draw(context);
		filter->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
	// the splits' masks at half size, the shadow scales doubled to match
	SlRenderState outer;
	outer.m_bits2.m_depthFunc = 0;
	outer.m_bits.m_depthFunc = SlCompareFunc_Greater;
	outer.m_masks[1] = SlRenderStateMask1_DepthFunc;
	SlRenderStateManager::PushState(context, outer, 1);
	SlSimdMath::SlMatrix4 halfMatrices[4];
	SlSimdMath::SlVector4 halfScales[4];
	SetupShadowConstantsAndMatrices(context, m_halfDepth, halfMatrices, halfScales);
	const SlSimdMath::SlVec two(2.0f, 2.0f, 2.0f, 2.0f);
	for (int i = 0; i < 4; ++i)
	{
		(SlSimdMath::SlVec(halfScales[i]) * two).Store(halfScales[i]);
	}
	SlRenderState firstSplit;
	SlRenderState laterSplit;
	SlRenderState edge;
	firstSplit.m_bits2.m_stencilDepthFail = 0;
	firstSplit.m_bits2.m_stencilPass = 0;
	firstSplit.m_bits.m_depthEnable = 1;
	firstSplit.m_bits2.m_depthEnable = 0;
	firstSplit.m_bits.m_depthWriteEnable = 0;
	firstSplit.m_bits2.m_depthWriteEnable = 0;
	firstSplit.m_bits.m_cullEnable = 1;
	firstSplit.m_bits2.m_cullEnable = 0;
	firstSplit.m_bits.m_stencilEnable = 1;
	firstSplit.m_bits2.m_stencilEnable = 0;
	firstSplit.m_bits.m_stencilRef = 0;
	firstSplit.m_bits2.m_stencilRef = 0;
	firstSplit.m_bits.m_stencilWriteMask = 0xFF;
	firstSplit.m_bits2.m_stencilWriteMask = 0;
	firstSplit.m_bits.m_stencilFunc = SlCompareFunc_Always;
	firstSplit.m_bits2.m_stencilFunc = 0;
	firstSplit.m_bits.m_stencilFail = SlStencilOp_Keep;
	firstSplit.m_bits2.m_stencilFail = 0;
	firstSplit.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	firstSplit.m_bits.m_stencilPass = SlStencilOp_Replace;
	firstSplit.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	firstSplit.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	firstSplit.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	laterSplit.m_bits.m_depthEnable = 1;
	laterSplit.m_bits2.m_depthEnable = 0;
	laterSplit.m_bits.m_depthWriteEnable = 0;
	laterSplit.m_bits2.m_depthWriteEnable = 0;
	laterSplit.m_bits.m_cullEnable = 1;
	laterSplit.m_bits2.m_cullEnable = 0;
	laterSplit.m_bits.m_stencilEnable = 1;
	laterSplit.m_bits2.m_stencilEnable = 0;
	laterSplit.m_bits.m_stencilRef = 1;
	laterSplit.m_bits2.m_stencilRef = 0;
	laterSplit.m_bits.m_stencilWriteMask = 0;
	laterSplit.m_bits2.m_stencilWriteMask = 0;
	laterSplit.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	laterSplit.m_bits2.m_stencilFunc = 0;
	laterSplit.m_bits.m_stencilFail = SlStencilOp_Keep;
	laterSplit.m_bits2.m_stencilFail = 0;
	laterSplit.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	laterSplit.m_bits2.m_stencilDepthFail = 0;
	laterSplit.m_bits.m_stencilPass = SlStencilOp_Keep;
	laterSplit.m_bits2.m_stencilPass = 0;
	laterSplit.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	laterSplit.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	laterSplit.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	edge.m_bits.m_colourWriteMask = 0;
	edge.m_bits2.m_colourWriteMask = 0;
	edge.m_bits.m_depthEnable = 1;
	edge.m_bits2.m_depthEnable = 0;
	edge.m_bits.m_depthWriteEnable = 0;
	edge.m_bits2.m_depthWriteEnable = 0;
	edge.m_bits.m_cullEnable = 1;
	edge.m_bits2.m_cullEnable = 0;
	edge.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	edge.m_bits2.m_stencilDepthFail = 0;
	edge.m_bits.m_stencilPass = SlStencilOp_Replace;
	edge.m_bits2.m_stencilPass = 0;
	edge.m_bits.m_stencilEnable = 1;
	edge.m_bits2.m_stencilEnable = 0;
	edge.m_bits.m_stencilRef = 0;
	edge.m_bits2.m_stencilRef = 0;
	edge.m_bits.m_stencilWriteMask = 0xFF;
	edge.m_bits2.m_stencilWriteMask = 0;
	edge.m_bits.m_stencilFunc = SlCompareFunc_Always;
	edge.m_bits2.m_stencilFunc = 0;
	edge.m_bits.m_stencilFail = SlStencilOp_Keep;
	edge.m_bits2.m_stencilFail = 0;
	edge.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	edge.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	edge.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
	edge.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc |
		SlRenderStateMask2_StencilFail;
	for (unsigned int i = 0; i < splits; ++i)
	{
		const SlSimdMath::SlVector4& sphere = shadowTask->m_viewSpheres[i];
		const bool last = i == splits - 1;
		{
			float depth = last ? sphere[2] : (1.0f - m_fade) * sphere[3] + sphere[2];
			SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
			const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), depth, 1.0f);
			SlSimdMath::SlMatrixStack::TranslateV(centre);
			const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
			SlSimdMath::SlMatrixStack::ScaleV(radius);
			SlSimdMath::SlMatrix4 world;
			SlSimdMath::SlMatrixStack::GetMatrix(&world);
			SlSimdMath::SlMatrixStack::PopMatrix();
			SlModelLibrary::SetWorldMatrix(context, world);
			float* constants = m_shadowsMaterial->LockConstants(context, 0);
			SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
			SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
			m_shadowsMaterial->UnlockConstants(0);
		}
		SlRenderStateManager::PushState(context, (i == 0 ? firstSplit : laterSplit), 0);
		float* constants = m_shadowsMaterial->LockConstants(context, 1);
		constants[4] = halfScales[i][0];
		constants[5] = halfScales[i][1];
		constants[6] = halfScales[i][2];
		constants[7] = halfScales[i][3];
		SlMatrix4_StoreTransposed3x4(constants + 8, halfMatrices[i]);
		if (last)
		{
			constants[2] = sphere[3];
			constants[3] = sphere[3] - m_fade * sphere[3];
			constants[36] = sphere[0];
			constants[37] = sphere[1];
			constants[38] = sphere[2];
			constants[39] = sphere[3];
			m_shadowsMaterial->UnlockConstants(1);
			mask->Set(context, m_altDepth.Get() != 0 ? 0x19 : 10, 0);
		}
		else
		{
			m_shadowsMaterial->UnlockConstants(1);
			mask->Set(context, m_altDepth.Get() != 0 ? 0x12 : 3, 0);
		}
		m_hemiSphere->Draw(context);
		mask->Unset(context);
		SlRenderStateManager::PopState(context, 1);
		if (i != 0 && !last)
		{
			{
				SlRenderStateManager::PushState(context, edge, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
		}
	}
	SlRenderer::PopViewport(context);
	// blurred down to a quarter
	{
		SlRenderTarget target;
		target.m_colour[0].m_texture = m_quarter;
		SlRenderer::SetRenderTarget(context, target, 0, 0);
		const unsigned int width = m_quarter->m_width;
		const unsigned int height = m_quarter->m_height;
		viewport.m_scissorWidth = width;
		viewport.m_width = width;
		viewport.m_height = height;
		viewport.m_scissorHeight = height;
		SlRenderer::PushViewport(context, viewport);
	}
	{
		const float texelX = 1.0f / static_cast<float>(m_halfColour->m_width);
		const float texelY = 1.0f / static_cast<float>(m_halfColour->m_height);
		{
			float x0 = texelX * -1.0f;
			float y0 = texelY * -1.0f;
			SlConstantBuffer* const buffer = m_downscaleMaterial->m_pConstantBuffers[0];
			float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
			if (constants != 0)  // not in the original: the test
			{
				constants[0] = x0;
				constants[1] = y0;
				constants[4] = texelX;
				constants[5] = y0;
				constants[8] = x0;
				constants[9] = texelY;
				constants[12] = texelX;
				constants[13] = texelY;
			}
			if (buffer != 0)
			{
				buffer->Unlock();
			}
		}
	}
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[1] = 0;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	SlRenderStateManager::PushState(context, state, 0);
	filter->SetSamplerState(context, 0, pointSampler);
	filter->SetTexture(context, 0, &m_halfColour);
	{
		filter->Set(context, m_altDepth.Get() != 0 ? 7 : 3, 0);
		m_screenQuad->Draw(context);
		filter->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	// composited at full size
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_alphaTestEnable = 1;
	state.m_bits2.m_alphaTestEnable = 0;
	state.m_bits.m_alphaRef = 0xFF;
	state.m_bits2.m_alphaRef = 0;
	state.m_bits.m_alphaFunc = SlCompareFunc_Equal;
	state.m_bits2.m_alphaFunc = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilRef = 0;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Replace;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[1] = SlRenderStateMask1_AlphaRef | SlRenderStateMask1_AlphaFunc;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise |
		SlRenderStateMask0_CullEnable | SlRenderStateMask0_AlphaTestEnable;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	SlRenderStateManager::PushState(context, state, 0);
	{
		mask->Set(context, m_altDepth.Get() != 0 ? 0x1C : 0xD, 0);
		m_screenQuad->Draw(context);
		mask->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
	// the splits' edges and bands at full resolution
	SlRenderState pass2;
	SlRenderState stencil2;
	SlRenderState pass3;
	pass2.m_bits.m_depthEnable = 1;
	pass2.m_bits2.m_depthEnable = 0;
	pass2.m_bits.m_depthWriteEnable = 0;
	pass2.m_bits2.m_depthWriteEnable = 0;
	pass2.m_bits.m_cullEnable = 1;
	pass2.m_bits2.m_cullEnable = 0;
	pass2.m_bits.m_stencilEnable = 1;
	pass2.m_bits2.m_stencilEnable = 0;
	pass2.m_bits.m_stencilRef = 1;
	pass2.m_bits2.m_stencilRef = 0;
	pass2.m_bits.m_stencilWriteMask = 0;
	pass2.m_bits2.m_stencilWriteMask = 0;
	pass2.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	pass2.m_bits2.m_stencilFunc = 0;
	pass2.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	pass2.m_masks[1] = 0;
	pass2.m_masks[3] = 0;
	pass2.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
	stencil2.m_bits2.m_stencilDepthFail = 0;
	stencil2.m_bits2.m_stencilPass = 0;
	stencil2.m_bits.m_colourWriteMask = 0;
	stencil2.m_bits2.m_colourWriteMask = 0;
	stencil2.m_bits.m_depthEnable = 1;
	stencil2.m_bits2.m_depthEnable = 0;
	stencil2.m_bits.m_depthWriteEnable = 0;
	stencil2.m_bits2.m_depthWriteEnable = 0;
	stencil2.m_bits.m_cullEnable = 1;
	stencil2.m_bits2.m_cullEnable = 0;
	stencil2.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	stencil2.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	stencil2.m_bits.m_stencilPass = SlStencilOp_Replace;
	stencil2.m_bits.m_stencilEnable = 1;
	stencil2.m_bits.m_stencilRef = 0;
	stencil2.m_bits.m_stencilWriteMask = 0xFF;
	stencil2.m_bits.m_stencilFunc = SlCompareFunc_NotEqual;
	stencil2.m_bits.m_stencilFail = SlStencilOp_Keep;
	stencil2.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	stencil2.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
	stencil2.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	stencil2.m_bits2.m_stencilEnable = 0;
	stencil2.m_bits2.m_stencilRef = 0;
	stencil2.m_bits2.m_stencilWriteMask = 0;
	stencil2.m_bits2.m_stencilFunc = 0;
	stencil2.m_bits2.m_stencilFail = 0;
	pass3.m_bits.m_depthEnable = 0;
	pass3.m_bits2.m_depthEnable = 0;
	pass3.m_bits.m_depthWriteEnable = 0;
	pass3.m_bits2.m_depthWriteEnable = 0;
	pass3.m_bits.m_cullEnable = 1;
	pass3.m_bits2.m_cullEnable = 0;
	pass3.m_bits.m_stencilEnable = 1;
	pass3.m_bits2.m_stencilEnable = 0;
	pass3.m_bits.m_stencilRef = 1;
	pass3.m_bits2.m_stencilRef = 0;
	pass3.m_bits.m_stencilWriteMask = 0;
	pass3.m_bits2.m_stencilWriteMask = 0;
	pass3.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	pass3.m_bits2.m_stencilFunc = 0;
	pass3.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	pass3.m_masks[1] = 0;
	pass3.m_masks[3] = 0;
	pass3.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc;
	SlSimdMath::SlMatrix4 matrices[4];
	SlSimdMath::SlVector4 scales[4];
	SetupShadowConstantsAndMatrices(context, m_depth, matrices, scales);
	for (unsigned int i = 0; i < splits; ++i)
	{
		const SlSimdMath::SlVector4& sphere = shadowTask->m_viewSpheres[i];
		const unsigned int first = i == 0;
		const float fadedDepth = (1.0f - m_fade) * sphere[3] + sphere[2];
		if (i == splits - 1)
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, true, false);
			{
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? first * 2 + 24 : first * 2 + 9, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlRenderStateManager::PushState(context, stencil2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			SlRenderStateManager::PushState(context, pass3, 1);
			{
				mask->Set(context, m_altDepth.Get() != 0 ? 0x1D : 0xE, 0);
				m_screenQuad->Draw(context);
				mask->Unset(context);
			}
			SlRenderStateManager::PopState(context, 1);
			continue;
		}
		if (i < 2)
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), fadedDepth, 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, false, false);
			{
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? first * 2 + 17 : first * 2 + 2, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlRenderStateManager::PushState(context, stencil2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, true, true);
			{
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? first + 20 : first + 5, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
		}
		else
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = m_shadowsMaterial->LockConstants(context, 0);
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 16, context.m_worldView);
				m_shadowsMaterial->UnlockConstants(0);
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, false, false);
			{
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x11 : 2, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
		}
		{
			SlRenderStateManager::PushState(context, stencil2, 1);
			SlMaterial2* const material = m_shadowsMaterial.Get();
			material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
	}
	SlRenderer::PopViewport(context);
	SlRenderStateManager::PopState(context, 1);
}

// the mask drawn between a scene's begin and end, the second way in mode 1
void SlScenePSSMMaskTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	if (SlRayTracedLighting::Draw(context, manager, *this))  // not in the original
	{
		return;
	}
	SlDisplay::BeginScene(context, 0);
	if (m_mode == 1)
	{
		RenderSplits2(context);
	}
	else
	{
		RenderSplits(context);
	}
	SlDisplay::EndScene(context, 0);
}

// The task over a shadow task's splits: the depth and its alternative, the random rotation
// texture of the soft filter (32x32 half-float rotations from a xorshift sequence), the mask and
// depth-reduction materials, the full screen quad, the render state and clear, the viewport over
// the target, and the half and quarter size targets.
void SlScenePSSMMaskTask::Init(SlRenderContext& context, const SlSceneRef<SlScenePSSMTask>& shadowTask, const TexturePtr& target, const TexturePtr& depth,
	const TexturePtr& depth118)
{
	m_shadowTask = shadowTask;
	m_depth = depth;
	m_altDepth = depth118;
	// the rotation texture
	SlTextureCreationParams params;
	params.m_width = 32;
	params.m_height = 32;
	params.m_format = 13;
	m_rotations = SlTexture_Create();
	m_rotations.Get()->Create(context, params);
	m_shadowsMaterial = SlMaterial2_Allocate();
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("sceneshadows.material")>::Calc("sceneshadows.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		m_shadowsMaterial.Get()->Instance(context, found);
	}
	m_downscaleMaterial = SlMaterial2_Allocate();
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("downscaledepthbuffer.material")>::Calc("downscaledepthbuffer.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		m_downscaleMaterial.Get()->Instance(context, found);
	}
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_downscaleMaterial.Get()->SetSamplerState(context, 0, sampler);
	m_screenQuad = CreateScreenQuad(context);
	m_renderState.m_masks[0] |= SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_bits.m_depthEnable = 0;
	m_renderState.m_bits2.m_depthEnable = 0;
	m_renderState.m_bits.m_depthWriteEnable = 0;
	m_renderState.m_bits2.m_depthWriteEnable = 0;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits2.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_depth = depth;
	const unsigned int width = target->m_width;
	const unsigned int height = target->m_height;
	m_viewport.m_height = height;
	m_viewport.m_scissorHeight = height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = width;
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = width;
	m_clear.m_colour[2] = 1.0f;
	m_clear.m_colour[1] = 1.0f;
	m_clear.m_colour[0] = 1.0f;
	m_clear.m_colour[3] = 0.5f;
	m_clear.m_flags = kClear_ColourMask;
	m_renderTarget.m_depthFlags = kDepthFlag_ReadOnly | kDepthFlag_StencilWrite;
	// each texel a random rotation (cos, sin, -sin, cos)
	SlTextureLock lock;
	m_rotations.Get()->m_platform.Lock(context, &lock, 0, 0, 2);
	SlQuickRand32 random;
	random.Seed(0x73DBC934);
	unsigned short* row = reinterpret_cast<unsigned short*>(lock.m_pBits);
	for (unsigned int y = 0; row != 0 && y < m_rotations.Get()->m_height; ++y)  // (not in the original: no row while the device is lost)
	{
		unsigned short* texel = row;
		for (unsigned int x = 0; x < m_rotations.Get()->m_width; ++x)
		{
			const float angle = (random.genrand_f32() * 2.0f - 1.0f) * kPi;
			const float c = cosf(angle);
			const float s = sinf(angle);
			texel[0] = half(c).m_bits;
			texel[1] = half(s).m_bits;
			texel[2] = half(-s).m_bits;
			texel[3] = half(c).m_bits;
			texel += 4;
		}
		row += lock.m_pitch >> 1;
	}
	m_rotations.Get()->m_platform.Unlock(context, &lock, 0, 0);
	// the half size depth (INTZ when deferred, else D24S8) and colour, the quarter size colour
	if (SlRenderer_IsDeferredShading() != 0)
	{
		m_halfDepth = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_INTZ, 1, 0);
		const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
		m_halfColour = halfB;
	}
	else
	{
		m_halfDepth = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_D24S8, 1, 0);
		const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
		m_halfColour = halfB;
	}
	m_quarter = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 2, depth->m_height >> 2, SlTextureFormat_A8R8G8B8, 1, 0);
	static_cast<SlScenePSSMMaskTask_Platform*>(this)->SlScenePSSMMaskTask_Platform::Init(context);
}
