#include "SlRender/Common/SlDisplay.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlGIDeferredShadingTask.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include "SlSceneManager/Common/SlScreenShine.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlSceneManager/Common/SlSceneTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlMaths/Common/SlAABB_MinMax.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <new>
#include <xmmintrin.h>
#include <math.h>

// The deferred global-illumination shading task lights the scene's GI into its target with its material and three GI textures. GI is
// drawn while enabled, with two vectors, the GI volume's box (min and max) and a third vector; three values start at 1.
// The task is named "GI" and keeps the scene manager it renders. Set up: the target and second target, the viewport and
// scissor over the target, the render state (depth bits 0x20000000 under the mask 0x3C000000, clear flags 0x20, and the
// values 1 and 8) and an instance of "deferredgilight.material" with its six textures (0 the normal buffer, or the
// depth when there is none; 1 .. 3 the light buffer; 4 / 5 the two G-buffer textures) and samplers (0, 4, 5 point; 1 ..
// 3 linear). SetTargets keeps an existing material and only sets its textures again. RenderGiLight fills the material's
// constant buffer with the inverses of the context's view and projection matrices (transposed), the GI box's minimum
// and reciprocal size, the camera position (the view inverse's last row), and the two GI vectors (the second one's w
// times 64), then draws a full screen quad (offset half a pixel) with the scene manager's vertex declaration, pass 5 (0
// when the renderer flag is set), depth and stencil off.

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;
	typedef SlResPtr<SlMaterial2> MaterialPtr;

	// the material's six textures, written out at the one call that sets them. The name is a guess
	void SetTextures(SlMaterial2* material, SlRenderContext& context, const TexturePtr& gbuffer0, const TexturePtr& gbuffer1, const TexturePtr& normal,
		const TexturePtr& depth, const TexturePtr& light)
	{
		material->SetTexture(context, 0, normal.Get() != 0 ? &normal : &depth);
		material->SetTexture(context, 1, &light);
		material->SetTexture(context, 2, &light);
		material->SetTexture(context, 3, &light);
		material->SetTexture(context, 4, &gbuffer0);
		material->SetTexture(context, 5, &gbuffer1);
	}
}

extern const SlSimdConst::Vec4 g_SlSceneDeferredGIShadingTask_BoxA = { { -512.0f, -512.0f, -512.0f, -1.0f } };  // 0x009EEDB0
extern const SlSimdConst::Vec4 g_SlSceneDeferredGIShadingTask_BoxB = { { 512.0f, 512.0f, 512.0f, 1.0f } };  // 0x009EEDC0
extern const SlSimdConst::Vec4 g_SlSceneDeferredGIShadingTask_Zero = { { 0.0f, 0.0f, 0.0f, 0.0f } };  // 0x009EEDD0

void SlSceneDeferredGIShadingTask::SetEnableGi(unsigned int enable)
{
	m_giEnabled = enable;
}

// GI on or off with its parameters (the box as given, min and max taken per component)
void SlSceneDeferredGIShadingTask::SetEnableGi(unsigned int enable, const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlAABB_MinMax& box,
	const SlSimdMath::SlVector4& c)
{
	m_giEnabled = enable;
	m_vectorA = a;
	m_vectorB = b;
	const SlSimdMath::SlVec boxMin(box.m_min);
	const SlSimdMath::SlVec boxMax(box.m_max);
	SlSimdMath::Min(boxMin, boxMax).Store(m_box.m_min);
	SlSimdMath::Max(boxMin, boxMax).Store(m_box.m_max);
	m_vectorC = c;
}

SlSceneDeferredGIShadingTask::SlSceneDeferredGIShadingTask()
{
	m_unknown140 = 1.0f;
	m_unknown148 = 1.0f;
	m_giEnabled = 0;
	m_unknown14C = 1.0f;
	const SlSimdMath::SlVec boxA = SlSimdMath::ConstantAt(&g_SlSceneDeferredGIShadingTask_BoxA);
	const SlSimdMath::SlVec boxB = SlSimdMath::ConstantAt(&g_SlSceneDeferredGIShadingTask_BoxB);
	SlSimdMath::Min(boxA, boxB).Store(m_box.m_min);
	SlSimdMath::Max(boxA, boxB).Store(m_box.m_max);
	SlSimdMath::ConstantAt(&g_SlSceneDeferredGIShadingTask_Zero).Store(m_vectorC);
	m_name = "GI";
}

int SlSceneDeferredGIShadingTask::Id() const
{
	return SlSceneDeferredGIShadingTask::ClassId();
}

int SlSceneDeferredGIShadingTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneDeferredGIShadingTask::ClassId()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// the material and the GI textures are dropped
void SlSceneDeferredGIShadingTask::OnRefCount0()
{
	m_material.Reset();
	m_giTexture0.Reset();
	m_giTexture1.Reset();
	m_giTexture2.Reset();
}

// the three GI textures (taken by value)
void SlSceneDeferredGIShadingTask::SetGiTexture(TexturePtr first, TexturePtr second, TexturePtr third)
{
	m_giTexture2 = third;
	m_giTexture1 = second;
	m_giTexture0 = first;
}

// the task's targets and material are dropped
void SlSceneDeferredGIShadingTask::ReleaseRenderTargetsForResize()
{
	m_renderTarget.m_colour[0].m_texture.Reset();
	m_renderTarget.m_depth.Reset();
	m_material.Reset();
}

void SlSceneDeferredGIShadingTask::RenderGiLight(SlRenderContext& context, SlSceneManager* scene)
{
	if (m_material.Get() == 0)
	{
		return;
	}
	m_material.Get()->SetTexture(context, 1, &m_giTexture0);
	m_material.Get()->SetTexture(context, 2, &m_giTexture1);
	m_material.Get()->SetTexture(context, 3, &m_giTexture2);
	SlModelLibrary::SetWorldMatrix(context, sSlMatrix4Identity);
	// 1 / the box's size (w 1)
	const SlSimdMath::SlVector4 boxScale = SlSimdMath::Recip(SlSimdMath::SetW(SlSimdMath::SlVec(m_box.m_max) - SlSimdMath::SlVec(m_box.m_min), SlSimdMath::SlVec::Splat(1.0f)));
	const SlSimdMath::SlMat viewInverse = SlSimdMath::Inverse(SlSimdMath::SlMat(context.m_viewProjection));
	const SlSimdMath::SlMat projectionInverse = SlSimdMath::Inverse(SlSimdMath::SlMat(context.m_view));
	const SlSimdMath::SlVector4 projectionRow3 = projectionInverse.r[3];
	SlSimdMath::ConstantAt(&g_SlSceneDeferredGIShadingTask_Zero).Store(m_vectorC);
	float* const constants = m_material->LockConstants(context, 0);
	SlSimdMath::Transpose(viewInverse).Store(constants);
	SlSimdMath::Transpose(projectionInverse).Store(constants + 16);
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[32 + i] = (&m_box.m_min.X())[i];
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[36 + i] = (&boxScale.X())[i];
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[40 + i] = (&m_vectorC.X())[i];
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[44 + i] = (&projectionRow3.X())[i];
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[48 + i] = (&m_vectorA.X())[i];
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		constants[52 + i] = (&m_vectorB.X())[i];
	}
	constants[55] = constants[55] * 64.0f;
	m_material->UnlockConstants(0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullEnable = 0;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
	SlRenderStateManager::PushState(context, state, 1);
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_material = m_material;
	params.m_pass = SlRenderer_IsDeferredShading() != 0 ? 0 : 5;
	params.m_declaration = scene->m_vertexDeclaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	float* vertices;
	unsigned short* indices;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	const float u = 1.0f / static_cast<float>(m_viewport.m_width);
	const float v = 1.0f / static_cast<float>(m_viewport.m_height);
	const float corners[4][5] = {
		{ -1.0f - u, v - 1.0f, 0.0f, 0.0f, 1.0f },
		{ -1.0f - u, v + 1.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f - u, v + 1.0f, 0.0f, 1.0f, 0.0f },
		{ 1.0f - u, v - 1.0f, 0.0f, 1.0f, 1.0f },
	};
	for (unsigned int i = 0; i < 20; ++i)
	{
		vertices[i] = corners[i / 5][i % 5];
	}
	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 2;
	indices[4] = 3;
	indices[5] = 0;
	platform->End(context);
	SlRenderStateManager::PopState(context, 1);
}

// the GI light under a state that writes colour only (no depth test or write)
void SlSceneDeferredGIShadingTask::RenderLights(SlRenderContext& context, SlSceneManager* scene)
{
	SlRenderState state;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_One;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_destBlend = SlBlendFactor_One;
	state.m_bits2.m_destBlend = 0;
	m_pSceneManager = scene;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend;
	SlRenderStateManager::PushState(context, state, 1);
	if (m_giEnabled != 0)
	{
		RenderGiLight(context, scene);
	}
	SlRenderStateManager::PopState(context, 1);
}

void SlSceneDeferredGIShadingTask::Process(SlRenderContext& context, SlSceneManager* scene)
{
	if (SlRayTracedLighting::DrawBounced(context, *this))  // not in the original
	{
		SlRayTracedLighting::DrawShine(context, *this);
		SlScreenShine::Draw(context, *this);
		return;
	}
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	RenderLights(context, scene);
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
	SlRayTracedLighting::DrawShine(context, *this);  // not in the original
	SlScreenShine::Draw(context, *this);
	// the material's texture 4 is fetched and dropped.
	TexturePtr unused = m_material->GetTexture(context, 4);
}

void SlSceneDeferredGIShadingTask::Init(SlRenderContext& context, const TexturePtr&, const TexturePtr& gbuffer0, const TexturePtr& gbuffer1, const TexturePtr& normal,
	const TexturePtr& depth, const TexturePtr& target, const TexturePtr&, const TexturePtr& light)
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
	m_clear.m_flags = kClear_Stencil;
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
	const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<25>::Calc("deferredgilight.material",
		kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	const MaterialPtr made = SlMaterial2_Allocate();
	made.Get()->Instance(context, found);
	SlSamplerState point;
	point.SetAddressU(SlTextureAddress_Clamp);
	point.SetAddressV(SlTextureAddress_Clamp);
	point.SetAddressW(SlTextureAddress_Clamp);
	point.SetMinFilter(SlTextureFilter_Point);
	point.SetMagFilter(SlTextureFilter_Point);
	point.SetMipFilter(SlTextureFilter_Point);
	SlSamplerState linear;
	linear.SetAddressU(SlTextureAddress_Clamp);
	linear.SetAddressV(SlTextureAddress_Clamp);
	linear.SetAddressW(SlTextureAddress_Clamp);
	linear.SetMinFilter(SlTextureFilter_Linear);
	linear.SetMagFilter(SlTextureFilter_Linear);
	linear.SetMipFilter(SlTextureFilter_Linear);
	SetTextures(made.Get(), context, gbuffer0, gbuffer1, normal, depth, light);
	made.Get()->SetSamplerState(context, 0, point);
	made.Get()->SetSamplerState(context, 1, linear);
	made.Get()->SetSamplerState(context, 2, linear);
	made.Get()->SetSamplerState(context, 3, linear);
	made.Get()->SetSamplerState(context, 4, point);
	made.Get()->SetSamplerState(context, 5, point);
	m_material = made;
}

void SlSceneDeferredGIShadingTask::SetTargets(SlRenderContext& context, const TexturePtr&, const TexturePtr& gbuffer0, const TexturePtr& gbuffer1, const TexturePtr& normal,
	const TexturePtr& depth, const TexturePtr& target, const TexturePtr&, const TexturePtr& light)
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
	MaterialPtr& material = m_material;
	if (material.Get() == 0)
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<25>::Calc("deferredgilight.material",
			kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		const MaterialPtr made = SlMaterial2_Allocate();
		made.Get()->Instance(context, found);
		SlSamplerState point;
		point.SetAddressU(SlTextureAddress_Clamp);
		point.SetAddressV(SlTextureAddress_Clamp);
		point.SetAddressW(SlTextureAddress_Clamp);
		point.SetMinFilter(SlTextureFilter_Point);
		point.SetMagFilter(SlTextureFilter_Point);
		point.SetMipFilter(SlTextureFilter_Point);
		SlSamplerState linear;
		linear.SetAddressU(SlTextureAddress_Clamp);
		linear.SetAddressV(SlTextureAddress_Clamp);
		linear.SetAddressW(SlTextureAddress_Clamp);
		linear.SetMinFilter(SlTextureFilter_Linear);
		linear.SetMagFilter(SlTextureFilter_Linear);
		linear.SetMipFilter(SlTextureFilter_Linear);
		SetTextures(made.Get(), context, gbuffer0, gbuffer1, normal, depth, light);
		made.Get()->SetSamplerState(context, 0, point);
		made.Get()->SetSamplerState(context, 1, linear);
		made.Get()->SetSamplerState(context, 2, linear);
		made.Get()->SetSamplerState(context, 3, linear);
		made.Get()->SetSamplerState(context, 4, point);
		made.Get()->SetSamplerState(context, 5, point);
		material = made;
	}
	SetTextures(material.Get(), context, gbuffer0, gbuffer1, normal, depth, light);
}
