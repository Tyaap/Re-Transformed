// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "LavaShader1Definition.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "WaterShaderUtils.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlTexture.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ShaderDefinitionBase.h"
#include "AfterburnerWaterShaderDefinition.h"
#include "WaterShaderData.h"
#include "SlPhysics/Common/Camera/SlSharedFloats.h"
#include <math.h>

class SeMenu;

SlResPtr<SlMaterial2> g_LavaShader1_Material;  // 0x00EC0040

void LavaShader1DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiRocks", &m_uiRocks);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormal", &m_uiNormal);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiGradient", &m_uiGradient);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFlowMap", &m_uiFlowMap);
	attributes->AddChild("FlowSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_flowSpeed, 1, -1, -1, 0);
	attributes->AddChild("Normal_Scale_X", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_normalScaleX, 1, -1, -1, 0);
	attributes->AddChild("Normal_Scale_Y", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_normalScaleY, 1, -1, -1, 0);
	attributes->AddChild("VelocityScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_velocityScale, 1, -1, -1, 0);
	attributes->AddChild("FogMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fogMul, 1, -1, -1, 0);
	attributes->AddChild("SpecularParams", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_specularParams, 1, -1, -1, 0);
	attributes->AddChild("TrailParams", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_trailParams, 1, -1, -1, 0);
	attributes->AddChild("ColourMul", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_colourMul, 1, -1, -1, 0);
}

int LavaShader1DefinitionNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	int ready = WaterUtils_TextureReady(m_pRocks, m_uiRocks);
	ready &= WaterUtils_TextureReady(m_pNormal, m_uiNormal);
	ready &= WaterUtils_TextureReady(m_pGradient, m_uiGradient);
	ready &= WaterUtils_TextureReady(m_pFlowMap, m_uiFlowMap);
	if (ready != 0)
	{
		SlRenderer::AddRenderTask(this, &LavaShader1DefinitionNode::OnCreateTask, 0, 0);
	}
	return ready;
}

int LavaShader1DefinitionNode::OnScheduledForDeletion()
{
	m_pRocks = static_cast<SeDefinitionTextureNode*>(0);
	m_pNormal = static_cast<SeDefinitionTextureNode*>(0);
	m_pGradient = static_cast<SeDefinitionTextureNode*>(0);
	m_pFlowMap = static_cast<SeDefinitionTextureNode*>(0);
	SlRenderer::AddRenderTask(this, &LavaShader1DefinitionNode::OnScheduledForDeletionTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

void LavaShader1DefinitionNode::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_pMaterial.Reset();
}

void LavaShader1DefinitionNode::OnCreateTask(SlRenderContext& context, void*)
{
	if (m_pMaterial.Get() == 0)
	{
		return;
	}
	float* const c = WaterUtils_BeginConstants(m_pMaterial.Get());
	for (int i = 0; i < 4; ++i)
	{
		c[0 + i] = m_specularParams[i];
	}
	c[20] = m_normalScaleX;
	c[21] = m_normalScaleY;
	c[16] = m_colourMul[0];
	c[17] = m_colourMul[1];
	c[18] = m_colourMul[2];
	for (int i = 0; i < 4; ++i)
	{
		c[4 + i] = m_trailParams[i];
	}
	c[24] = m_velocityScale;
	c[28] = m_fogMul;
	if (m_pFlowMap.Get() != 0)
	{
		const SlResPtr<SlTexture> texture = m_pFlowMap->GetTexture();
		if (texture.Get() != 0)
		{
			WaterUtils_WriteTextureSize(c + 8, texture.Get());
		}
	}
	WaterUtils_SetMaterialTexture(m_pRocks, context, m_pMaterial, 3);
	WaterUtils_SetMaterialTexture(m_pNormal, context, m_pMaterial, 0);
	WaterUtils_SetMaterialTexture(m_pGradient, context, m_pMaterial, 2);
	WaterUtils_SetMaterialTexture(m_pFlowMap, context, m_pMaterial, 1);
	WaterUtils_EndConstants(m_pMaterial.Get());
}

void LavaShader1DefinitionNode::SetColourShader(SlRenderContext& context)
{
	OnCreateTask(context, 0);
	SlMaterial2* const material = m_pMaterial.Get();
	float* const c = WaterUtils_BeginPixelConstants(material);
	const float time = WaterUtils_MaterialTime()[0] * m_flowSpeed;
	const float phase = fmodf(time, 0.5f);
	c[0] = phase;
	c[1] = phase + 0.5f;
	c[2] = fabsf(0.5f - phase) + fabsf(0.5f - phase);
	WaterUtils_EndPixelConstants(material);
	material->Set(context, 0, 0);
}

LavaShader1DefinitionNode::LavaShader1DefinitionNode()
{
	m_flowSpeed = g_SlSharedFloat_0_3;
	m_uiRocks = 0;
	m_normalScaleX = 3.0f;
	m_uiGradient = 0;
	m_normalScaleY = 3.0f;
	m_uiNormal = 0;
	m_uiFlowMap = 0;
	m_velocityScale = 1.0f;
	m_fogMul = 1.0f;
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_specularParams);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f)).Store(m_colourMul);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_trailParams);
}

LavaShader1DefinitionNode::~LavaShader1DefinitionNode()
{
}

// The shared material: its data is registered and the material found and given its pass and
// sampler states when the first node of the class is made.
void LavaShader1DefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_LavaShader1_StaticData, g_LavaShader1_StaticDataSize, g_LavaShader1_StaticData2, g_LavaShader1_StaticData2Size, &context, 0);
	g_LavaShader1_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<21>::Calc("lavashader1.material",
		kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlRenderState state;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 1;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_values[0] &= ~SlRenderStateMask0_BlendEnable;
	state.m_values2[0] &= ~SlRenderStateMask0_BlendEnable;
	state.m_bits.m_alphaTestEnable = 0;
	state.m_bits2.m_alphaTestEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_AlphaTestEnable;
	if (g_LavaShader1_Material->m_stateCount > 1)
	{
		g_LavaShader1_Material->m_pStates[1].Set(state);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(SlTextureAddress_Wrap);
		change.SetAddressV(SlTextureAddress_Wrap);
		change.SetMinFilter(SlTextureFilter_Linear);
		change.SetMagFilter(SlTextureFilter_Linear);
		change.SetMipFilter(SlTextureFilter_Linear);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[0], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(SlTextureAddress_Wrap);
		change.SetAddressV(SlTextureAddress_Wrap);
		change.SetMinFilter(SlTextureFilter_Linear);
		change.SetMagFilter(SlTextureFilter_Linear);
		change.SetMipFilter(SlTextureFilter_Linear);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[3], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(SlTextureAddress_Wrap);
		change.SetAddressV(SlTextureAddress_Wrap);
		change.SetMinFilter(SlTextureFilter_Linear);
		change.SetMagFilter(SlTextureFilter_Linear);
		change.SetMipFilter(SlTextureFilter_Linear);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[2], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(SlTextureFilter_Point);
		change.SetMagFilter(SlTextureFilter_Point);
		change.SetMipFilter(SlTextureFilter_Point);
		change.SetAddressU(SlTextureAddress_Clamp);
		change.SetAddressV(SlTextureAddress_Clamp);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[1], change);
	}
}

void LavaShader1DefinitionNode::OnDestroyStaticData(SlRenderContext& context, void*)
{
	g_LavaShader1_Material = SlResPtr<SlMaterial2>();
	SlResourceDatabase_UnregisterData(g_LavaShader1_StaticData, g_LavaShader1_StaticDataSize, g_LavaShader1_StaticData2, g_LavaShader1_StaticData2Size, &context, 0);
}

SE_RTTI* LavaShader1DefinitionNode::GetSE_RTTI() const  // 0x0045EE10
{
	return &LavaShader1DefinitionNode::m_SE_RTTI;
}

SE_RTTI* LavaShader1DefinitionNode::GetSE_RTTIPtr() const
{
	return &LavaShader1DefinitionNode::m_SE_RTTI;
}

SeManagerBase* LavaShader1DefinitionNode::GetManager() const  // 0x0045EE20
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int LavaShader1DefinitionNode::GetManagerListVisible()  // 0x0045EE40
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int LavaShader1DefinitionNode::GetMetaFileSerialise() const  // 0x0045EE50
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void LavaShader1DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0045EE60
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int LavaShader1DefinitionNode::OnCreate()
{
	SlRenderer::AddRenderTask(this, &LavaShader1DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

int LavaShader1DefinitionNode::OnCreatedObjectFromFile()
{
	SlRenderer::AddRenderTask(this, &LavaShader1DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

void LavaShader1DefinitionNode::CreateDepthMaterialTask(SlRenderContext& context, void*)
{
	m_pMaterial = SlMaterial2_Allocate();
	m_pMaterial.Get()->Instance(context, g_LavaShader1_Material);
}

void LavaShader1DefinitionNode::UnSetColourShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Unset(context);
}

int LavaShader1DefinitionNode::IsTranslucent()
{
	return 0;
}
