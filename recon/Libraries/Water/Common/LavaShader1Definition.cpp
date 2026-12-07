// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).
#include "Libraries/Water/Common/LavaShader1Definition.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "WaterShaderUtils.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlTexture.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"
#include "Libraries/Water/Common/AfterburnerWaterShaderDefinition.h"
#include "Libraries/Water/Common/WaterShaderData.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"

class SeMenu;

void LavaShader1DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiRocks", &m_uiRocks);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormal", &m_uiNormal);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiGradient", &m_uiGradient);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFlowMap", &m_uiFlowMap);
	attributes->AddChild("FlowSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_flowSpeed, 1, -1, -1, 0);
	attributes->AddChild("Normal_Scale_X", SeDataType(7, 0, 0x7FFFFFFF), &m_normalScaleX, 1, -1, -1, 0);
	attributes->AddChild("Normal_Scale_Y", SeDataType(7, 0, 0x7FFFFFFF), &m_normalScaleY, 1, -1, -1, 0);
	attributes->AddChild("VelocityScale", SeDataType(7, 0, 0x7FFFFFFF), &m_velocityScale, 1, -1, -1, 0);
	attributes->AddChild("FogMul", SeDataType(7, 0, 0x7FFFFFFF), &m_fogMul, 1, -1, -1, 0);
	attributes->AddChild("SpecularParams", SeDataType(16, 0, 0x7FFFFFFF), &m_specularParams, 1, -1, -1, 0);
	attributes->AddChild("TrailParams", SeDataType(16, 0, 0x7FFFFFFF), &m_trailParams, 1, -1, -1, 0);
	attributes->AddChild("ColourMul", SeDataType(17, 0, 0x7FFFFFFF), &m_colourMul, 1, -1, -1, 0);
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
	SlResPtr<SlMaterial2>& material = m_pMaterial;
	if (material.Get() == 0)
	{
		return;
	}
	float* const c = WaterUtils_BeginConstants(material.Get());
	for (int i = 0; i < 4; ++i)
	{
		c[0 + i] = m_specularParams[i];
		c[4 + i] = m_trailParams[i];
	}
	c[20] = m_normalScaleX;
	c[21] = m_normalScaleY;
	c[16] = m_colourMul[0];
	c[17] = m_colourMul[1];
	c[18] = m_colourMul[2];
	c[24] = m_velocityScale;
	c[28] = m_fogMul;
	SePtr<SeDefinitionTextureNode>& flow = m_pFlowMap;
	if (flow.Get() != 0)
	{
		const SlResPtr<SlTexture> texture = flow->GetTexture();
		if (texture.Get() != 0)
		{
			WaterUtils_WriteTextureSize(c + 8, texture.Get());
		}
	}
	WaterUtils_SetMaterialTexture(m_pRocks, context, material, 3);
	WaterUtils_SetMaterialTexture(m_pNormal, context, material, 0);
	WaterUtils_SetMaterialTexture(m_pGradient, context, material, 2);
	WaterUtils_SetMaterialTexture(flow, context, material, 1);
	WaterUtils_EndConstants(material.Get());
}

void LavaShader1DefinitionNode::SetColourShader(SlRenderContext& context)
{
	OnCreateTask(context, 0);
	SlMaterial2* const material = m_pMaterial.Get();
	float* const c = WaterUtils_BeginPixelConstants(material);
	const float time = WaterUtils_MaterialTime()[0] * m_flowSpeed;
	const float phase = static_cast<float>(fmod(static_cast<double>(time), 0.5));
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

SlResPtr<SlMaterial2> g_LavaShader1_Material;   // 0x00EC0040

// The shared material: its data is registered and the material found and given its pass and
// sampler states when the first node of the class is made.
void LavaShader1DefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_LavaShader1_StaticData, g_LavaShader1_StaticDataSize, g_LavaShader1_StaticData2, g_LavaShader1_StaticData2Size, &context, 0);
	g_LavaShader1_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<21>::Calc("lavashader1.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlRenderState state;
	state.m_values[0] |= 0x4000000;
	state.m_values2[0] &= 0xFBFFFFFF;
	state.m_values[0] |= 0x8000000;
	state.m_values2[0] &= 0xF7FFFFFF;
	state.m_values[0] &= 0xFFFFFFF0;
	state.m_values2[0] &= 0xFFFFFFF0;
	state.m_values[0] &= 0xBFFFFFFF;
	state.m_values2[0] &= 0xBFFFFFFF;
	state.m_masks[0] = 0x4C00000F;
	if (g_LavaShader1_Material->m_stateCount > 1)
	{
		g_LavaShader1_Material->m_pStates[1].Set(state);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(0);
		change.SetAddressV(0);
		change.SetMinFilter(2);
		change.SetMagFilter(2);
		change.SetMipFilter(2);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[0], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(0);
		change.SetAddressV(0);
		change.SetMinFilter(2);
		change.SetMagFilter(2);
		change.SetMipFilter(2);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[3], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(0);
		change.SetAddressV(0);
		change.SetMinFilter(2);
		change.SetMagFilter(2);
		change.SetMipFilter(2);
		WaterUtils_ApplySampler(g_LavaShader1_Material->m_samplers[2], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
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

// 0x0045FC10 folded into Race_GameTypeBase::OverridePositionsAsSecondary on PC (vtable slot 80; the class's own override)
int LavaShader1DefinitionNode::IsTranslucent()
{
	return 0;
}
