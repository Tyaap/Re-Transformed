// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "Libraries/Water/Common/WaterTrailDefinition.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SePtrBase.h"

#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "WaterShaderUtils.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlSampler.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/AfterburnerWaterShaderDefinition.h"
#include "Libraries/Water/Common/WaterShaderData.h"

class SeMenu;

void WaterTrailDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiDiffTexHash", &m_diffuseTextureHash);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormTexHash", &m_normalTextureHash);
	attributes->AddChild("UvScales", SeDataType(16, 0, 0x7FFFFFFF), &m_uvScales, 1, -1, -1, 0);
	attributes->AddChild("UvVelocity", SeDataType(16, 0, 0x7FFFFFFF), &m_uvVelocity, 1, -1, -1, 0);
	attributes->AddChild("Shadow", SeDataType(7, 0, 0x7FFFFFFF), &m_shadow, 1, -1, -1, 0);
	attributes->AddChild("LightScale", SeDataType(7, 0, 0x7FFFFFFF), &m_lightScale, 1, -1, -1, 0);
	attributes->AddChild("LifeSpan", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_lifeSpan, 1, -1, -1, 0);
	attributes->AddChild("Version", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_version, 1, -1, -1, 0);
}

// Deleting the trail definition drops its two node pointers, then the definition
// node finishes.
int WaterTrailDefinitionNode::OnScheduledForDeletion()
{
	m_diffuseTexture = static_cast<SeDefinitionTextureNode*>(0);
	m_normalTexture = static_cast<SeDefinitionTextureNode*>(0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

// the material every trail's own material instances
SlResPtr<SlMaterial2> g_WaterTrailDefinition_Material;                 // 0x00EC0030

// registers the shader's data and finds the material: alpha blending, wrapping samplers
void WaterTrailDefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_WaterTrail_StaticData, g_WaterTrail_StaticDataSize, g_WaterTrail_StaticData2, g_WaterTrail_StaticData2Size, &context, 0);
	g_WaterTrailDefinition_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<26>::Calc("watertrailshader.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	if (g_WaterTrailDefinition_Material.Get() != 0)
	{
		SlRenderState state;
		SlSamplerState sampler;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_bits.m_blendEnable = 1;
		state.m_bits2.m_blendEnable = 0;
		state.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
		state.m_bits2.m_srcBlend = 0;
		state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
		state.m_bits2.m_destBlend = 0;
		state.m_masks[0] = 0x8000FFF;
		if (g_WaterTrailDefinition_Material->m_stateCount != 0)
		{
			g_WaterTrailDefinition_Material->m_pStates->Set(state);
		}
		sampler.SetAddressU(2);
		sampler.SetAddressV(0);
		g_WaterTrailDefinition_Material->SetSamplerState(context, 0, sampler);
		sampler.SetSrgb(0);
		g_WaterTrailDefinition_Material->SetSamplerState(context, 1, sampler);
	}
}

void WaterTrailDefinitionNode::OnDestroyStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_UnregisterData(g_WaterTrail_StaticData, g_WaterTrail_StaticDataSize, g_WaterTrail_StaticData2, g_WaterTrail_StaticData2Size, &context, 0);
	g_WaterTrailDefinition_Material = SlResPtr<SlMaterial2>();
}

// (the object in ESI)
WaterTrailDefinitionNode::WaterTrailDefinitionNode()
	: m_shadow(0.5f),
	m_lightScale(0.5f),
	m_version(0),
	m_normalTextureHash(0),
	m_diffuseTextureHash(0),
	m_debugFlags(0)
{
	m_unknown80 = _mm_set_ps(0.8f, 1.0f, 1.0f, 1.0f);
	m_uvScales = _mm_set_ps(0.232323f, 1.0f, 0.1f, 1.0f);
	m_uvVelocity = _mm_set_ps(0.123124f, 0.0f, 0.4f, 0.0f);
	m_lifeSpan = _mm_set_ps(0.4f, 3.0f, 0.2f, 3.5f);
}

WaterTrailDefinitionNode::~WaterTrailDefinitionNode()
{
}

int WaterTrailDefinitionNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	const int diffuse = WaterUtils_TextureReady(m_diffuseTexture, m_diffuseTextureHash);
	return WaterUtils_TextureReady(m_normalTexture, m_normalTextureHash) & diffuse;
}

// (definition in EAX, material in EDI) the definition's constants and textures
void WaterTrailDefinition_WriteConstants(const WaterTrailDefinitionNode* definition, SlResPtr<SlMaterial2>& material, SlRenderContext& context)
{
	if (material.Get() != 0)
	{
		float* const constants = WaterUtils_BeginConstants(material.Get());
		constants[0] = definition->m_uvScales.m128_f32[0];
		constants[1] = definition->m_uvScales.m128_f32[1];
		constants[2] = definition->m_uvScales.m128_f32[2];
		constants[3] = definition->m_uvScales.m128_f32[3];
		constants[4] = definition->m_uvVelocity.m128_f32[0];
		constants[5] = definition->m_uvVelocity.m128_f32[1];
		constants[6] = definition->m_uvVelocity.m128_f32[2];
		constants[7] = definition->m_uvVelocity.m128_f32[3];
		constants[8] = definition->m_lifeSpan.m128_f32[0];
		constants[9] = 1.0f / definition->m_lifeSpan.m128_f32[1];
		constants[10] = 1.0f / definition->m_lifeSpan.m128_f32[2];
		constants[12] = definition->m_shadow;
		constants[13] = 1.0f - definition->m_shadow;
		WaterUtils_EndConstants(material.Get());
		WaterUtils_SetMaterialTexture(definition->m_diffuseTexture, context, material, 0);
		WaterUtils_SetMaterialTexture(definition->m_normalTexture, context, material, 1);
	}
}

// (the reference in ECX) a new material for a trail, instanced from the shared one
void __fastcall WaterTrailDefinition_InstanceMaterial(SlResPtr<SlMaterial2>& material, int, const WaterTrailDefinitionNode* definition, SlRenderContext& context)
{
	material = SlMaterial2_Allocate();
	material->Instance(context, g_WaterTrailDefinition_Material);
	WaterTrailDefinition_WriteConstants(definition, material, context);
}

SE_RTTI* WaterTrailDefinitionNode::GetSE_RTTI() const  // 0x004574F0
{
	return &WaterTrailDefinitionNode::m_SE_RTTI;
}

SE_RTTI* WaterTrailDefinitionNode::GetSE_RTTIPtr() const
{
	return &WaterTrailDefinitionNode::m_SE_RTTI;
}

SeManagerBase* WaterTrailDefinitionNode::GetManager() const  // 0x00457500
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int WaterTrailDefinitionNode::GetManagerListVisible()  // 0x00457520
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WaterTrailDefinitionNode::GetMetaFileSerialise() const  // 0x00457530
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaterTrailDefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00457540
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
