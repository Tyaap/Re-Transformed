// SeMaterial_Tasks.cpp: split from SeMaterial.cpp (the Wii U object SeMaterial_Tasks holds these functions).
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeMaterial.h"

#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderCommand.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlRender/Common/SlRenderState.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeMaterialShaders.h"

// Render thread: the four user default materials OnCreateObjects_RT_Task registered go again, in
// the opposite order, and the two debug materials are dropped.
void SeMaterialManager::OnDeleteObjects_RT_Task(SlRenderContext& context, void*)
{
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SeUserDefaultMaterial3_Data, g_SeUserDefaultMaterial3_Size,
		g_SeUserDefaultMaterial3_Data2, g_SeUserDefaultMaterial3_Size2);
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SeUserDefaultMaterial2_Data, g_SeUserDefaultMaterial2_Size,
		g_SeUserDefaultMaterial2_Data2, g_SeUserDefaultMaterial2_Size2);
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SeUserDefaultMaterial1_Data, g_SeUserDefaultMaterial1_Size,
		g_SeUserDefaultMaterial1_Data2, g_SeUserDefaultMaterial1_Size2);
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SeUserDefaultMaterial0_Data, g_SeUserDefaultMaterial0_Size,
		g_SeUserDefaultMaterial0_Data2, g_SeUserDefaultMaterial0_Size2);
	g_SeMaterialManager_DebugMaterial = static_cast<SeDefinitionMaterialNode*>(0);
	g_SeMaterialManager_DebugPosColMaterial = static_cast<SeDefinitionMaterialNode*>(0);
}

// Render thread: the four user default materials registered; the debug material instanced from
// "sesimpletex.material" with point-filtered sampling and a blended, unculled first pass, the
// pos/col debug material "sesimple.material" with the same first pass.
void SeMaterialManager::OnCreateObjects_RT_Task(SlRenderContext& context, void*)
{
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeUserDefaultMaterial0_Data, g_SeUserDefaultMaterial0_Size,
		g_SeUserDefaultMaterial0_Data2, g_SeUserDefaultMaterial0_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeUserDefaultMaterial1_Data, g_SeUserDefaultMaterial1_Size,
		g_SeUserDefaultMaterial1_Data2, g_SeUserDefaultMaterial1_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeUserDefaultMaterial2_Data, g_SeUserDefaultMaterial2_Size,
		g_SeUserDefaultMaterial2_Data2, g_SeUserDefaultMaterial2_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeUserDefaultMaterial3_Data, g_SeUserDefaultMaterial3_Size,
		g_SeUserDefaultMaterial3_Data2, g_SeUserDefaultMaterial3_Size2);

	SlSamplerState sampler;
	sampler.SetMagFilter(1);
	sampler.SetMinFilter(1);
	sampler.SetMipFilter(1);
	sampler.SetMaxAnisotropy(0);

	SlRenderState state;
	state.m_bits.m_blendEnable = 1;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	state.m_bits2.m_destBlend = 0;
	state.m_bits.m_cullEnable = 0;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] = 0x20000FFF;

	SlResPtr<SlMaterial2> source;
	SlResPtr<SlMaterial2> material;
	source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<21>::Calc("sesimpletex.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	material = SlMaterial2_Allocate();
	material->Instance(context, source);
	g_SeMaterialManager_DebugMaterial->SetMaterial(material);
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
		g_SeMaterialManager_DebugPosColMaterial->SetMaterial(material);
	}
}
