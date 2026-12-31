#include "SeMaterial.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlRender/Common/SlRenderCommand.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlRender/Common/SlRenderState.h"
#include "SeTexture.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeMaterialShaders.h"

// Render thread: the four user default materials OnCreateObjects_RT_Task registered go again, in
// the opposite order, and the two debug materials are dropped.
void SeMaterialManager::OnDeleteObjects_RT_Task(SlRenderContext& context, void*)
{
	SlMaterialRegistration::UnRegisterUserDefaultMaterial(context, _sesimplecolour_material_cpu_ptr, _sesimplecolour_material_cpu_size,
		_sesimplecolour_material_gpu_ptr, _sesimplecolour_material_gpu_size);
	SlMaterialRegistration::UnRegisterUserDefaultMaterial(context, _sesimpletex_alphatest_material_cpu_ptr, _sesimpletex_alphatest_material_cpu_size,
		_sesimpletex_alphatest_material_gpu_ptr, _sesimpletex_alphatest_material_gpu_size);
	SlMaterialRegistration::UnRegisterUserDefaultMaterial(context, _sesimpletex_material_cpu_ptr, _sesimpletex_material_cpu_size,
		_sesimpletex_material_gpu_ptr, _sesimpletex_material_gpu_size);
	SlMaterialRegistration::UnRegisterUserDefaultMaterial(context, _sesimple_material_cpu_ptr, _sesimple_material_cpu_size,
		_sesimple_material_gpu_ptr, _sesimple_material_gpu_size);
	m_pDebugTextureMaterialDef = static_cast<SeDefinitionMaterialNode*>(0);
	m_pDebug_PosColMaterialDef = static_cast<SeDefinitionMaterialNode*>(0);
}

// Render thread: the four user default materials registered; the debug material instanced from
// "sesimpletex.material" with point-filtered sampling and a blended, unculled first pass, the
// pos/col debug material "sesimple.material" with the same first pass.
void SeMaterialManager::OnCreateObjects_RT_Task(SlRenderContext& context, void*)
{
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, _sesimple_material_cpu_ptr, _sesimple_material_cpu_size,
		_sesimple_material_gpu_ptr, _sesimple_material_gpu_size);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, _sesimpletex_material_cpu_ptr, _sesimpletex_material_cpu_size,
		_sesimpletex_material_gpu_ptr, _sesimpletex_material_gpu_size);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, _sesimpletex_alphatest_material_cpu_ptr, _sesimpletex_alphatest_material_cpu_size,
		_sesimpletex_alphatest_material_gpu_ptr, _sesimpletex_alphatest_material_gpu_size);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, _sesimplecolour_material_cpu_ptr, _sesimplecolour_material_cpu_size,
		_sesimplecolour_material_gpu_ptr, _sesimplecolour_material_gpu_size);

	SlSamplerState sampler;
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	sampler.SetMaxAnisotropy(0);

	SlRenderState state;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	state.m_bits2.m_destBlend = 0;
	state.m_bits.m_cullEnable = 0;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_CullEnable;

	SlResPtr<SlMaterial2> source;
	SlResPtr<SlMaterial2> material;
	source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<21>::Calc("sesimpletex.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	material = SlMaterial2_Allocate();
	material->Instance(context, source);
	m_pDebugTextureMaterialDef->SetMaterial(material);
	if (material->m_stateCount != 0)
	{
		material->m_pStates[0].Set(state);
	}
	if (material->m_stateCount != 0)
	{
		material->m_pStates[0].Set(state);
	}
	material->SetSamplerState(context, 0, sampler);

	material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<18>::Calc("sesimple.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	if (material.Get() != 0)
	{
		if (material->m_stateCount != 0)
		{
			material->m_pStates[0].Set(state);
		}
		m_pDebug_PosColMaterialDef->SetMaterial(material);
	}
}
