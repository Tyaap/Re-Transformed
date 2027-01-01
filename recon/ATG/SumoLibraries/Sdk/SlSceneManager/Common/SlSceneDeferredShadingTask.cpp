#include "SlSceneDeferredShadingTask.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/PcDx9/SlMaterialBinding_Platform.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlResPtr.h"
#include "SlSamplerState.h"
#include "SlSceneManager.inl"
#include "SlRender/Common/SlTexture.inl"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlSceneLight.h"
#include "SlSceneCamera.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlLight.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlSceneSortList.h"
#include "SlSceneEntity.h"
#include "SlSceneSphereTree.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlSceneTask.h"
#include "SlRayTracedLighting.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "SlSceneManager/PcDx9/SlTextureFormat.h"
#include <new>
#include <math.h>

// The deferred lighting task: the target and depth, the viewport over the target, and three light materials made on
// first use (directional bound to the scene's full screen declaration, point bound to the sphere primitive, spot
// bound to the cone primitive), each reading the g-buffers; the directional one also the shadow mask (a white 1x1
// texture when there is none). The depth the point and spot lights read is the alternative depth when given.

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;
	typedef SlResPtr<SlMaterial2> MaterialPtr;
	typedef SlResPtr<SlMaterialBinding> BindingPtr;
	typedef SlResPtr<SlVertexDeclaration> DeclarationPtr;

	const float kLightShapeScale = 1.01f;
	const float kConeSegmentAngle = 0.62831855f;
	const float kSphereRingAngle = 0.31415927f;

	struct LightVertex
	{
		float x;
		float y;
		float z;
	};

	enum ELightType
	{
		kLight_Point = 3,
		kLight_Spot = 4
	};
}

// a new material binding (from the render allocator), handed back counted
SlResPtr<SlMaterialBinding> SlMaterialBinding_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlMaterialBinding_Platform), 16);
	SlMaterialBinding* binding = 0;
	if (memory != 0)
	{
		new (memory) SlMaterialBinding_Platform(*static_cast<SlMaterialBinding*>(memory));
		binding = static_cast<SlMaterialBinding*>(memory);
	}
	return SlResPtr<SlMaterialBinding>(binding);
}

// A point or spot light's shader constants (the material's first constant buffer): the light
// volume's local matrix times the light's world matrix, taken into view space (the world-view)
// and on through the projection; stored as the transposed world-view-projection and world-view,
// then the depth reconstruction terms (far / (far - near), -near * far / (far - near)), the
// tangents of the camera's half vertical and half stored field of view, the clip-to-texture scale
// (0.5, -0.5) and the half-texel offsets of the viewport (0.5 / size + 0.5).
void SlSceneDeferredShadingTask::SetLightConstants(SlRenderContext& context, const SlSceneLight* light, const SlSimdMath::SlMatrix4& local,
	const SlResPtr<SlMaterial2>& material)
{
	using namespace SlSimdMath;
	const SlMatN world(Transform(SlVec(local.row[0]), light->m_matrix), Transform(SlVec(local.row[1]), light->m_matrix),
		Transform(SlVec(local.row[2]), light->m_matrix), Transform(SlVec(local.row[3]), light->m_matrix));
	SlCamera* const camera = m_sceneCamera.Get()->m_pCamera.Get();
	const float tanHalfFovY = tanf(camera->GetFovY() * 0.5f);
	const float tanHalfFov = tanf(camera->m_fovY * 0.5f);
	const float cameraNear = camera->m_near;
	const float cameraFar = camera->m_far;
	const float depthScale = cameraFar / (cameraFar - cameraNear);
	const float depthOffset = -cameraNear * cameraFar / (cameraFar - cameraNear);
	SlConstantBuffer* const buffer = material.Get()->m_pConstantBuffers[0];
	float* data;
	if (buffer == 0)
	{
		data = 0;
	}
	else
	{
		data = buffer->Lock(context);
	}
	if (data != 0)  // not in the original: the test
	{
		const SlMatN worldView = MultiplyN(world, context.m_view);
		const SlMatN worldViewProjection = MultiplyN(worldView, context.m_projection);
		__m128 p0 = worldViewProjection.r0.m, p1 = worldViewProjection.r1.m, p2 = worldViewProjection.r2.m, p3 = worldViewProjection.r3.m;
		_MM_TRANSPOSE4_PS(p0, p1, p2, p3);
		_mm_store_ps(data, p0);
		_mm_store_ps(data + 4, p1);
		_mm_store_ps(data + 8, p2);
		_mm_store_ps(data + 12, p3);
		__m128 v0 = worldView.r0.m, v1 = worldView.r1.m, v2 = worldView.r2.m, v3 = worldView.r3.m;
		_MM_TRANSPOSE4_PS(v0, v1, v2, v3);
		_mm_store_ps(data + 16, v0);
		_mm_store_ps(data + 16 + 4, v1);
		_mm_store_ps(data + 16 + 8, v2);
		_mm_store_ps(data + 16 + 12, v3);
		data[32] = depthScale;
		data[33] = depthOffset;
		data[34] = tanHalfFovY;
		data[35] = tanHalfFov;
		data[36] = 0.5f;
		data[37] = -0.5f;
		data[38] = 0.5f / m_viewport.m_width + 0.5f;
		data[39] = 0.5f / m_viewport.m_height + 0.5f;
	}
	material.Get()->UnlockConstants(0);
}

// The task is named DeferredShading(Lights).
SlSceneDeferredShadingTask::SlSceneDeferredShadingTask()
{
	SlStringT<char>::IntAssign(m_name, "DeferredShading(Lights)", SlStringT<char>::IntGetLength("DeferredShading(Lights)"));
}

int SlSceneDeferredShadingTask::Id() const  // 0x00639070
{
	return ClassId();
}

int SlSceneDeferredShadingTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneDeferredShadingTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// The last reference is gone: everything made on first use is let go, in the order it was made.
void SlSceneDeferredShadingTask::OnRefCount0()
{
	m_directional = MaterialPtr();
	m_point = MaterialPtr();
	m_spot = MaterialPtr();
	m_sphere = SlResPtr<SlPrimitive>();
	m_cone = SlResPtr<SlPrimitive>();
}

void SlSceneDeferredShadingTask::RenderPointLight(SlRenderContext& context, SlSceneManager* scene, const SlSceneLight* light)
{
	if (!m_point.IsValid())
	{
		return;
	}
	{
		const float radius = light->m_light.Get()->m_params.Y() + light->m_light.Get()->m_params.X();
		const SlSimdMath::SlVector4 size = SlSimdMath::SlVec(radius, radius, radius, 1.0f);
		SlSimdMath::SlMatrix4A scale;
		SlSimdMath::SlVec(size.X(), 0.0f, 0.0f, 0.0f).Store(scale.r0);
		SlSimdMath::SlVec(0.0f, size.Y(), 0.0f, 0.0f).Store(scale.r1);
		SlSimdMath::SlVec(0.0f, 0.0f, size.Z(), 0.0f).Store(scale.r2);
		SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, size.W()).Store(scale.r3);
		SetLightConstants(context, light, scale.AsMatrix4(), m_point);
	}
	SlModelLibrary::SetLight(context, light->m_matrix, 0, light->m_light.Get());

	// pass 1: mark the sphere's covered pixels in the stencil (depth tested, no colour writes)
	SlRenderState state;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_cullCounterClockwise = 0;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthFunc = SlCompareFunc_LessEqual;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_colourWriteMask = 0;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilRef = 1;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 1;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Zero;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[1] = SlRenderStateMask1_DepthFunc | SlRenderStateMask1_ColourWriteMask;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	SlRenderStateManager::PushState(context, state, 1);
	m_point->Set(context, 0, 0);
	m_sphere->Draw(context);
	m_point->Unset(context);
	SlRenderStateManager::PopState(context, 1);

	// pass 2: light the marked pixels behind the sphere's back faces
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthFunc = SlCompareFunc_Greater;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilRef = 0;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Zero;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[1] = SlRenderStateMask1_DepthFunc;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	SlRenderStateManager::PushState(context, state, 1);
	unsigned int technique = 1;
	if (!(light->m_light.Get()->m_colour.W() > 0.0f))
	{
		technique = 2;
	}
	if (SlRenderer_IsDeferredShading() == 0)
	{
		technique += 2;
	}
	m_point->Set(context, technique, 0);
	m_sphere->Draw(context);
	m_point->Unset(context);
	SlRenderStateManager::PopState(context, 1);
}

// A spot light: the cone stretched to the light's range (inner + outer radius) and widened to its
// spot angle (clamped to [0, 3.1]) carries the light's constants. Drawn twice with the spot
// material: first with technique 0 under a stencil-marking state (no colour writes), then lit as
// the point light's second pass.
void SlSceneDeferredShadingTask::RenderSpotLight(SlRenderContext& context, SlSceneManager* scene, const SlSceneLight* light)
{
	if (!m_spot.IsValid())
	{
		return;
	}
	{
		const SlLight* const params = light->m_light.Get();
		const float spotAngle = params->m_spotAngle;
		const float angle = spotAngle < 0.0f ? 0.0f : (spotAngle > 3.1f ? 3.1f : spotAngle);
		const float halfAngle = angle * 0.5f;
		const float tanHalfAngle = tan(halfAngle);
		const float length = params->m_params.Y() + params->m_params.X();
		const float width = length * tanHalfAngle;
		const SlSimdMath::SlVector4 size = SlSimdMath::SlVec(width, width, length, 1.0f);
		SlSimdMath::SlMatrix4A scale;
		SlSimdMath::SlVec(size.X(), 0.0f, 0.0f, 0.0f).Store(scale.r0);
		SlSimdMath::SlVec(0.0f, size.Y(), 0.0f, 0.0f).Store(scale.r1);
		SlSimdMath::SlVec(0.0f, 0.0f, size.Z(), 0.0f).Store(scale.r2);
		SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, size.W()).Store(scale.r3);
		SetLightConstants(context, light, scale.AsMatrix4(), m_spot);
	}
	SlModelLibrary::SetLight(context, light->m_matrix, 0, light->m_light.Get());

	// pass 1: mark the cone's covered pixels in the stencil (depth tested, no colour writes)
	SlRenderState state;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_cullCounterClockwise = 0;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthFunc = SlCompareFunc_LessEqual;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_colourWriteMask = 0;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Keep;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilRef = 0;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_IncrSat;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Keep;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[1] = SlRenderStateMask1_DepthFunc | SlRenderStateMask1_ColourWriteMask;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	SlRenderStateManager::PushState(context, state, 1);
	m_spot->Set(context, 0, 0);
	m_cone->Draw(context);
	m_spot->Unset(context);
	SlRenderStateManager::PopState(context, 1);
	// pass 2: light the marked pixels behind the cone's back faces
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthFunc = SlCompareFunc_Greater;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilRef = 0;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Zero;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[1] = SlRenderStateMask1_DepthFunc;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilRef | SlRenderStateMask2_StencilWriteMask |
		SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	SlRenderStateManager::PushState(context, state, 1);
	unsigned int technique = 1;
	if (!(light->m_light.Get()->m_colour.W() > 0.0f))
	{
		technique = 2;
	}
	if (SlRenderer_IsDeferredShading() == 0)
	{
		technique += 2;
	}
	m_spot->Set(context, technique, 0);
	m_cone->Draw(context);
	m_spot->Unset(context);
	SlRenderStateManager::PopState(context, 1);
}

// Before a resize the light materials, which read the targets, and the target and depth are let go.
void SlSceneDeferredShadingTask::ReleaseRenderTargetsForResize()
{
	m_directional = MaterialPtr();
	m_spot = MaterialPtr();
	m_point = MaterialPtr();
	m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>();
	m_renderTarget.m_depth = SlResPtr<SlTexture>();
}

// the identity world matrix; the ambient as the sum of the scene's ambient lights in the camera's gather mask; the
// directional lights (shadow casters first) as model library lights; the directional material's constants (the view
// projection and view transposed, the depth scale/offset and the half field of view tangents); then the full screen
// quad (its corners moved half a texel) drawn with the pass for the light count (at most 8), only where the stencil
// is not 1.
void SlSceneDeferredShadingTask::RenderDirectionalLights(SlRenderContext& context, SlSceneManager* scene)
{
	using namespace SlSimdMath;
	SlModelLibrary::SetWorldMatrix(context, sSlMatrix4Identity);

	SlVector4 ambient;
	ambient = g_SlVector4_Zero;
	for (unsigned int i = 0; i < scene->GetType1LightCount(); ++i)
	{
		const SlSceneRef<SlSceneLight> light = scene->m_type1Lights[i];
		const unsigned int mask = m_sceneCamera.Get()->m_gatherMask;
		if ((m_modelMask & light->m_passFlags) != 0 && mask != 0 && (light->m_layerMask & mask) != 0)
		{
			(SlVec(light->m_light.Get()->m_colour) + SlVec(ambient)).Store(ambient);
		}
	}
	SlModelLibrary::SetAmbient(context, ambient);

	SlVector4 sun = g_SlVector4_Zero;  // not in the original: for SlRayTracedLighting, the first light that casts shadows
	unsigned int lightsUsed = 0;  // (the limit is not in the original: the lighting buffer has room for eight)
	for (unsigned int i = 0; i < scene->GetLightCount() && lightsUsed < SlModelLibrary::kMaxLights; ++i)
	{
		const SlSceneRef<SlSceneLight> light = scene->m_lights[i];
		const unsigned int mask = m_sceneCamera.Get()->m_gatherMask;
		if ((m_modelMask & light->m_passFlags) != 0 && mask != 0 && (light->m_layerMask & mask) != 0 && light->m_castShadows != 0)
		{
			if (lightsUsed == 0)
			{
				sun = light->m_light.Get()->m_colour;
			}
			SlModelLibrary::SetLight(context, light->m_matrix, lightsUsed, light->m_light.Get());
			++lightsUsed;
		}
	}
	for (unsigned int i = 0; i < scene->GetLightCount() && lightsUsed < SlModelLibrary::kMaxLights; ++i)
	{
		const SlSceneRef<SlSceneLight> light = scene->m_lights[i];
		const unsigned int mask = m_sceneCamera.Get()->m_gatherMask;
		if ((m_modelMask & light->m_passFlags) != 0 && mask != 0 && (light->m_layerMask & mask) != 0 && light->m_castShadows == 0)
		{
			SlModelLibrary::SetLight(context, light->m_matrix, lightsUsed, light->m_light.Get());
			++lightsUsed;
		}
	}

	SlRayTracedLighting::SetLights(*this, ambient, sun);

	SlCamera* const camera = m_sceneCamera.Get()->m_pCamera.Get();
	const float tanHalfFovY = tanf(camera->GetFovY() * 0.5f);
	const float tanHalfFov = tanf(camera->m_fovY * 0.5f);
	const float cameraNear = camera->m_near;
	const float cameraFar = camera->m_far;
	const float depthScale = cameraFar / (cameraFar - cameraNear);
	const float depthOffset = -cameraNear * cameraFar / (cameraFar - cameraNear);
	SlConstantBuffer* const buffer = m_directional.Get()->m_pConstantBuffers[0];
	float* data;
	if (buffer == 0)
	{
		data = 0;
	}
	else
	{
		data = buffer->Lock(context);
	}
	if (data != 0)  // not in the original: the test
	{
		const SlMatrix4& viewProjection = context.m_worldViewProjection;
		const SlMatrix4& view = context.m_worldView;
		__m128 p0 = SlVec(viewProjection.row[0]).m, p1 = SlVec(viewProjection.row[1]).m, p2 = SlVec(viewProjection.row[2]).m, p3 = SlVec(viewProjection.row[3]).m;
		_MM_TRANSPOSE4_PS(p0, p1, p2, p3);
		_mm_store_ps(data, p0);
		_mm_store_ps(data + 4, p1);
		_mm_store_ps(data + 8, p2);
		_mm_store_ps(data + 12, p3);
		__m128 v0 = SlVec(view.row[0]).m, v1 = SlVec(view.row[1]).m, v2 = SlVec(view.row[2]).m, v3 = SlVec(view.row[3]).m;
		_MM_TRANSPOSE4_PS(v0, v1, v2, v3);
		_mm_store_ps(data + 16, v0);
		_mm_store_ps(data + 16 + 4, v1);
		_mm_store_ps(data + 16 + 8, v2);
		_mm_store_ps(data + 16 + 12, v3);
		data[32] = depthScale;
		data[33] = depthOffset;
		data[34] = tanHalfFovY;
		data[35] = tanHalfFov;
	}
	m_directional.Get()->UnlockConstants(0);
	if (lightsUsed > 8)
	{
		lightsUsed = 8;
	}

	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_material = m_directional;
	params.m_pass = m_renderMode + lightsUsed;
	params.m_declaration = scene->m_vertexDeclaration;
	SlTempPrimitive primitive;
	SlRenderState state;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Zero;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Zero;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable | SlRenderStateMask2_StencilWriteMask | SlRenderStateMask2_StencilFunc | SlRenderStateMask2_StencilFail;
	state.m_masks[3] = SlRenderStateMask3_StencilDepthFail | SlRenderStateMask3_StencilPass;
	SlRenderStateManager::PushState(context, state, 1);
	primitive.Create(context, params);
	float* vertices;
	unsigned short* indices;
	primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	vertices[0] = -1.0f - 1.0f / m_viewport.m_width;
	vertices[1] = 1.0f / m_viewport.m_height + 1.0f;
	vertices[2] = 0.0f;
	vertices[3] = 0.0f;
	vertices[4] = 0.0f;
	vertices[5] = -1.0f - 1.0f / m_viewport.m_width;
	vertices[6] = 1.0f / m_viewport.m_height - 1.0f;
	vertices[7] = 0.0f;
	vertices[8] = 0.0f;
	vertices[9] = 1.0f;
	vertices[10] = 1.0f - 1.0f / m_viewport.m_width;
	vertices[11] = 1.0f / m_viewport.m_height + 1.0f;
	vertices[12] = 0.0f;
	vertices[13] = 1.0f;
	vertices[14] = 0.0f;
	vertices[15] = 1.0f - 1.0f / m_viewport.m_width;
	vertices[16] = 1.0f / m_viewport.m_height - 1.0f;
	vertices[17] = 0.0f;
	vertices[18] = 1.0f;
	vertices[19] = 1.0f;
	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 2;
	indices[4] = 1;
	indices[5] = 3;
	primitive.m_platform.End(context);
	SlRenderStateManager::PopState(context, 1);
}

void SlSceneDeferredShadingTask::RenderLights(SlRenderContext& context, SlSceneManager* scene)
{
	m_pSceneManager = scene;
	if (scene->SetCullMatrix(&context.m_vpFrustum) != 0)
	{
		scene->m_pSphereTreeFactory->FrustumTest(context, context.m_vpFrustum, this);
	}
	scene->GatherRenderables(context, m_sceneCamera.Get()->m_gatherMask, m_modelMask, m_gatherFlags, 0);
	SlSceneSortList* const list = scene->m_pSortList;
	if (list->m_count == 0 || SlScene_GetGiState() != 0)
	{
		return;
	}
	SlRenderState state;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_One;
	state.m_bits2.m_destBlend = 0;
	state.m_bits.m_destBlend = SlBlendFactor_One;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend;
	SlRenderStateManager::PushState(context, state, 1);
	const bool shadowed = SlRayTracedLighting::BeginLamps(context, *this);  // not in the original
	for (unsigned int i = 0; i < list->m_count; ++i)
	{
		SlSceneEntity* const entity = list->GetEntry(i)->m_pEntity;
		if (entity->Is(SlSceneLight::ClassId()) != 0)
		{
			SlSceneLight* const light = static_cast<SlSceneLight*>(entity);
			const unsigned int type = light->m_light.Get()->m_type;
			if (shadowed && (type == kLight_Point || type == kLight_Spot))
			{
				SlRayTracedLighting::AddLitLamp(*light);
			}
			if (type == kLight_Point)
			{
				RenderPointLight(context, scene, light);
			}
			else if (type == kLight_Spot)
			{
				RenderSpotLight(context, scene, light);
			}
		}
	}
	if (shadowed)
	{
		SlRayTracedLighting::DrawLamps(context, *this);
	}
	SlRenderStateManager::PopState(context, 1);
}

// a vertex of three floats of position alone
void SlSceneDeferredShadingTask::CreatePosOnlyVertexDeclaration(SlRenderContext& context, SlResPtr<SlVertexDeclaration>& declaration)
{
	declaration = SlVertexDeclaration_Create();
	SlVertexAttribute* const elements = declaration->Open(context, 1);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	declaration->Close(context);
}

void SlSceneDeferredShadingTask::CreateSpherePrim(SlRenderContext& context, const SlResPtr<SlVertexDeclaration>& declaration)
{
	const unsigned int kSegments = 10;

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = (kSegments + 1) * (kSegments + 1);
	vertexParams.stride = declaration->GetStride(0);
	vertexParams.dynamic = 0;
	const SlResPtr<SlVertexStream> vertexStream = SlVertexStream_Create();
	vertexStream->Create(context, &vertexParams);
	SlVertexLock vertexLock;
	vertexLock.stride = vertexStream->m_stride;
	vertexStream->m_platform.Lock(context, 0, 0, &vertexLock);
	LightVertex* vertex = static_cast<LightVertex*>(vertexLock.data);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 660;
	indexParams.dynamic = 0;
	const SlResPtr<SlIndexStream> indexStream = SlIndexStream_Create();
	indexStream->Create(context, &indexParams);
	SlIndexLock indexLock;
	indexLock.indexSize = indexStream->m_indexSize;
	indexStream->m_platform.Lock(context, 0, 0, &indexLock);
	unsigned short* index = static_cast<unsigned short*>(indexLock.data);
	unsigned short current = 0;
	for (unsigned int ring = 0; ring <= kSegments; ++ring)
	{
		const float ringAngle = static_cast<float>(ring) * kSphereRingAngle;
		const float ringRadius = sinf(ringAngle);
		const float y = cosf(ringAngle) * kLightShapeScale;
		unsigned short below = current + kSegments + 1;
		for (unsigned int i = 0; i <= kSegments; ++i)
		{
			const float angle = static_cast<float>(i) * kConeSegmentAngle;
			const float x = sinf(angle) * ringRadius;
			const float z = cosf(angle) * ringRadius;
			vertex->x = x * kLightShapeScale;
			vertex->y = y;
			vertex->z = z * kLightShapeScale;
			++vertex;
			if (ring != kSegments)
			{
				index[0] = below;
				index[1] = current;
				index[2] = below - 1;
				index[3] = below;
				index[4] = below - kSegments;
				index[5] = current;
				index += 6;
				++current;
				++below;
			}
		}
	}
	vertexStream->m_platform.Unlock(context);
	indexStream->m_platform.Unlock(context);

	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = SlResPtr<SlMaterial2>();
	params.m_declaration = declaration;
	params.m_indices = indexStream;
	params.m_streams[0] = vertexStream;
	m_sphere = SlPrimitive_Create();
	m_sphere->Create(context, &params);
}

void SlSceneDeferredShadingTask::CreateConePrim(SlRenderContext& context, const SlResPtr<SlVertexDeclaration>& declaration)
{
	const unsigned int kRimSegments = 10;   // (eleven rim vertices, the last repeating the first)
	const unsigned short kTipVertex = 11;
	const unsigned short kCapCentreVertex = 12;

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 13;
	vertexParams.stride = declaration->GetStride(0);
	vertexParams.dynamic = 0;
	const SlResPtr<SlVertexStream> vertexStream = SlVertexStream_Create();
	vertexStream->Create(context, &vertexParams);
	SlVertexLock vertexLock;
	vertexLock.stride = vertexStream->m_stride;
	vertexStream->m_platform.Lock(context, 0, 0, &vertexLock);
	LightVertex* vertex = static_cast<LightVertex*>(vertexLock.data);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 60;
	indexParams.dynamic = 0;
	const SlResPtr<SlIndexStream> indexStream = SlIndexStream_Create();
	indexStream->Create(context, &indexParams);
	SlIndexLock indexLock;
	indexLock.indexSize = indexStream->m_indexSize;
	indexStream->m_platform.Lock(context, 0, 0, &indexLock);
	unsigned short* index = static_cast<unsigned short*>(indexLock.data);
	for (unsigned int i = 0; i <= kRimSegments; ++i)
	{
		const float angle = static_cast<float>(i) * kConeSegmentAngle;
		const float s = sinf(angle);
		const float c = cosf(angle);
		vertex->x = s * kLightShapeScale;
		vertex->y = c * kLightShapeScale;
		vertex->z = kLightShapeScale;
		++vertex;
		if (i < kRimSegments)
		{
			const unsigned short rim = static_cast<unsigned short>(i);
			index[0] = rim + 1;
			index[1] = kTipVertex;
			index[2] = rim;
			index[3] = rim;
			index[4] = kCapCentreVertex;
			index[5] = rim + 1;
			index += 6;
		}
	}
	vertex[0].x = 0.0f;
	vertex[0].y = 0.0f;
	vertex[0].z = 0.0f;
	vertex[1].x = 0.0f;
	vertex[1].y = 0.0f;
	vertex[1].z = kLightShapeScale;
	vertexStream->m_platform.Unlock(context);
	indexStream->m_platform.Unlock(context);

	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = SlResPtr<SlMaterial2>();
	params.m_declaration = declaration;
	params.m_indices = indexStream;
	params.m_streams[0] = vertexStream;
	m_cone = SlPrimitive_Create();
	m_cone->Create(context, &params);
}

// the target (cleared), the viewport and render state over it; the directional pass then
// the point and spot lights. The directional material's texture 3 is fetched and dropped after.
void SlSceneDeferredShadingTask::Process(SlRenderContext& context, SlSceneManager* scene)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	RenderDirectionalLights(context, scene);
	RenderLights(context, scene);
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
	m_directional.Get()->GetTexture(context, 3);
}

void SlSceneDeferredShadingTask::Init(SlRenderContext& context, SlSceneManager* manager, const TexturePtr& shadowMask, const TexturePtr& gbuffer0,
	const TexturePtr& gbuffer1, const TexturePtr& depthAlternative, const TexturePtr& depth,
	const TexturePtr& target, const TexturePtr& lightMask)
{
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_depth = depth;
	m_renderTarget.m_depthFlags = kDepthFlag_ReadOnly;
	m_modelMask = SlScenePass_Light;
	m_renderState.m_masks[0] |= SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_bits.m_depthEnable = 0;
	m_renderState.m_bits2.m_depthEnable = 0;
	m_renderState.m_bits.m_depthWriteEnable = 0;
	m_renderState.m_bits2.m_depthWriteEnable = 0;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits2.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_clear.m_flags = 0;
	const unsigned int width = target->m_width;
	const unsigned int height = target->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);

	TexturePtr mask = lightMask;
	if (mask.Get() == 0)
	{
		// a white 1x1 texture (L8)
		SlTextureCreationParams params;
		params.m_width = 1;
		params.m_height = 1;
		params.m_format = SlTextureFormat_L8;
		mask = SlTexture_Create();
		mask->Create(context, params);
		SlTextureLock lock;
		SlTexture_Platform* const platform = &mask->m_platform;
		platform->Lock(context, &lock, 0, 0, 2);
		*lock.m_pBits = '\xFF';
		platform->Unlock(context, &lock, 0, 0);
	}
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<34>::Calc("deferreddirectionallight.material",
			kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		const BindingPtr binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made.Get()->GetShader(context);
			binding.Get()->Create(context, shader, manager->m_vertexDeclaration);
		}
		made.Get()->m_binding = binding;
		made.Get()->SetTexture(context, 0, &shadowMask);
		made.Get()->SetTexture(context, 1, &gbuffer0);
		made.Get()->SetTexture(context, 2, &gbuffer1);
		made.Get()->SetTexture(context, 3, &mask);
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		made.Get()->SetSamplerState(context, 0, sampler);
		made.Get()->SetSamplerState(context, 1, sampler);
		made.Get()->SetSamplerState(context, 2, sampler);
		made.Get()->SetSamplerState(context, 3, sampler);
		m_directional = made;
	}
	{
		DeclarationPtr declaration;
		CreatePosOnlyVertexDeclaration(context, declaration);
		CreateConePrim(context, declaration);
		CreateSpherePrim(context, declaration);
	}
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<28>::Calc("deferredpointlight.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		const BindingPtr binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made.Get()->GetShader(context);
			binding.Get()->Create(context, shader, m_sphere->m_declaration);
		}
		made.Get()->m_binding = binding;
		made.Get()->SetTexture(context, 0, &gbuffer0);
		made.Get()->SetTexture(context, 1, &gbuffer1);
		made.Get()->SetTexture(context, 2, depthAlternative.Get() != 0 ? &depthAlternative : &depth);
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		made.Get()->SetSamplerState(context, 0, sampler);
		made.Get()->SetSamplerState(context, 1, sampler);
		made.Get()->SetSamplerState(context, 2, sampler);
		m_point = made;
	}
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<27>::Calc("deferredspotlight.material",
			kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		const BindingPtr binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made.Get()->GetShader(context);
			binding.Get()->Create(context, shader, m_cone->m_declaration);
		}
		made.Get()->m_binding = binding;
		made.Get()->SetTexture(context, 0, &gbuffer0);
		made.Get()->SetTexture(context, 1, &gbuffer1);
		made.Get()->SetTexture(context, 2, depthAlternative.Get() != 0 ? &depthAlternative : &depth);
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		made.Get()->SetSamplerState(context, 0, sampler);
		made.Get()->SetSamplerState(context, 1, sampler);
		made.Get()->SetSamplerState(context, 2, sampler);
		m_spot = made;
	}
}

void SlSceneDeferredShadingTask::SetTargets(SlRenderContext& context, SlSceneManager* manager, const TexturePtr& shadowMask, const TexturePtr& gbuffer0,
	const TexturePtr& gbuffer1, const TexturePtr& depthAlternative, const TexturePtr& depth,
	const TexturePtr& target, const TexturePtr& lightMask)
{
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_depth = depth;
	const unsigned int width = target->m_width;
	const unsigned int height = target->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
	if (m_directional.Get() == 0)
	{
		TexturePtr mask = lightMask;
		if (mask.Get() == 0)
		{
			// a white 1x1 texture (L8)
			SlTextureCreationParams params;
			params.m_width = 1;
			params.m_height = 1;
			params.m_format = SlTextureFormat_L8;
			mask = SlTexture_Create();
			mask->Create(context, params);
			SlTextureLock lock;
			SlTexture_Platform* const platform = &mask->m_platform;
			platform->Lock(context, &lock, 0, 0, 2);
			*lock.m_pBits = '\xFF';
			platform->Unlock(context, &lock, 0, 0);
		}
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<34>::Calc("deferreddirectionallight.material",
			kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		const BindingPtr binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made.Get()->GetShader(context);
			binding.Get()->Create(context, shader, manager->m_vertexDeclaration);
		}
		made.Get()->m_binding = binding;
		made.Get()->SetTexture(context, 0, &shadowMask);
		made.Get()->SetTexture(context, 1, &gbuffer0);
		made.Get()->SetTexture(context, 2, &gbuffer1);
		made.Get()->SetTexture(context, 3, &mask);
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		made.Get()->SetSamplerState(context, 0, sampler);
		made.Get()->SetSamplerState(context, 1, sampler);
		made.Get()->SetSamplerState(context, 2, sampler);
		made.Get()->SetSamplerState(context, 3, sampler);
		m_directional = made;
	}
	m_directional.Get()->SetTexture(context, 0, &shadowMask);
	m_directional.Get()->SetTexture(context, 1, &gbuffer0);
	m_directional.Get()->SetTexture(context, 2, &gbuffer1);
	if (lightMask.Get() != 0)
	{
		m_directional.Get()->SetTexture(context, 3, &lightMask);
	}
	const TexturePtr& lightDepth = depthAlternative.Get() != 0 ? depthAlternative : depth;
	if (m_point.Get() == 0)
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<28>::Calc("deferredpointlight.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		const BindingPtr binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made.Get()->GetShader(context);
			binding.Get()->Create(context, shader, m_sphere->m_declaration);
		}
		made.Get()->m_binding = binding;
		made.Get()->SetTexture(context, 0, &gbuffer0);
		made.Get()->SetTexture(context, 1, &gbuffer1);
		made.Get()->SetTexture(context, 2, &lightDepth);
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		made.Get()->SetSamplerState(context, 0, sampler);
		made.Get()->SetSamplerState(context, 1, sampler);
		made.Get()->SetSamplerState(context, 2, sampler);
		m_point = made;
	}
	if (m_spot.Get() == 0)
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<27>::Calc("deferredspotlight.material",
			kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		const BindingPtr binding = SlMaterialBinding_Create();
		{
			const SlResPtr<SlShader> shader = made.Get()->GetShader(context);
			binding.Get()->Create(context, shader, m_cone->m_declaration);
		}
		made.Get()->m_binding = binding;
		made.Get()->SetTexture(context, 0, &gbuffer0);
		made.Get()->SetTexture(context, 1, &gbuffer1);
		made.Get()->SetTexture(context, 2, &lightDepth);
		SlSamplerState sampler;
		sampler.SetMinFilter(SlTextureFilter_Point);
		sampler.SetMagFilter(SlTextureFilter_Point);
		sampler.SetMipFilter(SlTextureFilter_Point);
		made.Get()->SetSamplerState(context, 0, sampler);
		made.Get()->SetSamplerState(context, 1, sampler);
		made.Get()->SetSamplerState(context, 2, sampler);
		m_spot = made;
	}
	m_point.Get()->SetTexture(context, 0, &gbuffer0);
	m_point.Get()->SetTexture(context, 1, &gbuffer1);
	m_point.Get()->SetTexture(context, 2, &lightDepth);
	m_spot.Get()->SetTexture(context, 0, &gbuffer0);
	m_spot.Get()->SetTexture(context, 1, &gbuffer1);
	m_spot.Get()->SetTexture(context, 2, &lightDepth);
}
