// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "Libraries/Water/Common/WaterShader3Definition.h"
#include "WaterShaderUtils.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlTexture.h"
#include <math.h>
#include <xmmintrin.h>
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

void WaterShader3DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiCubeEnv", &m_uiCubeEnv);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormal", &m_uiNormal);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiWhiteWater", &m_uiWhiteWater);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFlowMap", &m_uiFlowMap);
	attributes->AddChild("ShallowColour", SeDataType(17, 0, 0x7FFFFFFF), &m_shallowColour, 1, -1, -1, 0);
	attributes->AddChild("DeepColour", SeDataType(17, 0, 0x7FFFFFFF), &m_deepColour, 1, -1, -1, 0);
	{
		SeAttribute* const child = attributes->AddChild("Fresnel", SeDataType(16, 0, 0x7FFFFFFF), &m_fresnel, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -1000.0f;
		child->m_type.m_fMax = 1000.0f;
	}
	attributes->AddChild("FlowSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_flowSpeed, 1, -1, -1, 0);
	attributes->AddChild("U_Scaling", SeDataType(7, 0, 0x7FFFFFFF), &m_uScaling, 1, -1, -1, 0);
	attributes->AddChild("V_Scaling", SeDataType(7, 0, 0x7FFFFFFF), &m_vScaling, 1, -1, -1, 0);
	attributes->AddChild("Normal_UV_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_normalUVScale, 1, -1, -1, 0);
	attributes->AddChild("Normal_Z_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_normalZScale, 1, -1, -1, 0);
	attributes->AddChild("WhiteWater_UV_Scale1", SeDataType(7, 0, 0x7FFFFFFF), &m_whiteWaterUVScale1, 1, -1, -1, 0);
	attributes->AddChild("Sparkle_Colour", SeDataType(17, 0, 0x7FFFFFFF), &m_sparkleColour, 1, -1, -1, 0);
	attributes->AddChild("Refraction", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_refraction, 1, -1, -1, 0);
	attributes->AddChild("m_vWhiteWaterParams", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vWhiteWaterParams, 1, -1, -1, 0);
	attributes->AddChild("m_vVelocityParams", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vVelocityParams, 1, -1, -1, 0);
	attributes->AddChild("m_vSparkleParams", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vSparkleParams, 1, -1, -1, 0);
}

int WaterShader3DefinitionNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	int ready = WaterUtils_TextureReady(m_pCubeEnv, m_uiCubeEnv);
	ready &= WaterUtils_TextureReady(m_pNormal, m_uiNormal);
	ready &= WaterUtils_TextureReady(m_pWhiteWater, m_uiWhiteWater);
	ready &= WaterUtils_TextureReady(m_pFlowMap, m_uiFlowMap);
	if (ready != 0)
	{
		SlRenderer::AddRenderTask(this, &WaterShader3DefinitionNode::OnCreateTask, 0, 0);
	}
	return ready;
}

int WaterShader3DefinitionNode::OnScheduledForDeletion()
{
	m_pCubeEnv = static_cast<SeDefinitionTextureNode*>(0);
	m_pNormal = static_cast<SeDefinitionTextureNode*>(0);
	m_pWhiteWater = static_cast<SeDefinitionTextureNode*>(0);
	m_pFlowMap = static_cast<SeDefinitionTextureNode*>(0);
	SlRenderer::AddRenderTask(this, &WaterShader3DefinitionNode::OnScheduledForDeletionTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

void WaterShader3DefinitionNode::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_pMaterial.Reset();
}

void WaterShader3DefinitionNode::OnCreateTask(SlRenderContext& context, void*)
{
	SlResPtr<SlMaterial2>& material = m_pMaterial;
	if (material.Get() == 0)
	{
		return;
	}
	float* const c = WaterUtils_BeginConstants(material.Get());
	// three colours, each times its intensity (w)
	SlSimdMath::SlVector4 shallow;
	SlSimdMath::SlVector4 deep;
	SlSimdMath::SlVector4 sparkle;
	(SlSimdMath::SplatX(SlSimdMath::SplatW(SlSimdMath::SlVec(m_shallowColour))) * SlSimdMath::SlVec(m_shallowColour)).Store(shallow);
	(SlSimdMath::SplatX(SlSimdMath::SplatW(SlSimdMath::SlVec(m_deepColour))) * SlSimdMath::SlVec(m_deepColour)).Store(deep);
	(SlSimdMath::SplatX(SlSimdMath::SplatW(SlSimdMath::SlVec(m_sparkleColour))) * SlSimdMath::SlVec(m_sparkleColour)).Store(sparkle);
	SlSimdMath::SlVector4 refraction;
	SlSimdMath::SlVec(_mm_setr_ps(1.0f / m_refraction[0], m_refraction[1], 1.0f / m_refraction[2], m_refraction[3])).Store(refraction);
	for (int i = 0; i < 3; ++i)
	{
		c[0 + i] = shallow[i];
		c[4 + i] = deep[i];
	}
	c[8] = m_fresnel[0];
	c[9] = m_fresnel[1];
	c[10] = m_fresnel[2];
	for (int i = 0; i < 4; ++i)
	{
		c[12 + i] = refraction[i];
	}
	// the UV scales: the normal map's and the two layers' of the base
	// scale
	c[16] = m_normalUVScale * m_uScaling;
	c[17] = m_normalUVScale * m_vScaling;
	c[18] = m_normalZScale;
	c[20] = m_uScaling * m_whiteWaterUVScale1;
	c[21] = m_vScaling * m_whiteWaterUVScale1;
	c[22] = m_uScaling * m_whiteWaterUVScale2;
	c[23] = m_vScaling * m_whiteWaterUVScale2;
	for (int i = 0; i < 4; ++i)
	{
		c[24 + i] = m_vWhiteWaterParams[i];
	}
	c[28] = m_vVelocityParams[0];
	c[29] = m_vVelocityParams[1];
	c[30] = m_vVelocityParams[2];
	for (int i = 0; i < 4; ++i)
	{
		c[32 + i] = m_vSparkleParams[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		c[36 + i] = sparkle[i];
	}
	SePtr<SeDefinitionTextureNode>& flow = m_pFlowMap;
	if (flow.Get() != 0)
	{
		const SlResPtr<SlTexture> texture = flow->GetTexture();
		if (texture.Get() != 0)
		{
			WaterUtils_WriteTextureSize(c + 40, texture.Get());
		}
	}
	WaterUtils_SetMaterialTexture(m_pCubeEnv, context, material, 3);
	WaterUtils_SetMaterialTexture(m_pNormal, context, material, 2);
	WaterUtils_SetMaterialTexture(m_pWhiteWater, context, material, 5);
	WaterUtils_SetMaterialTexture(flow, context, material, 4);
	WaterUtils_EndConstants(material.Get());
}

void WaterShader3DefinitionNode::SetColourShader(SlRenderContext& context)
{
	SeWindowNode* const view = context.m_pWindow;
	float width = 1.0f;
	float height = 1.0f;
	const SlResPtr<SlTexture> refraction(view->m_targets[1]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 1, refraction, width, height);
	const SlResPtr<SlTexture> depth(view->m_targets[4]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 0, depth, width, height);
	const SeInstanceCameraNode* const camera = view->m_pCamera;
	if (camera != 0)
	{
		float depthScale;
		float depthOffset;
		WaterUtils_DepthParams(camera, depthScale, depthOffset);
		float* const c = WaterUtils_BeginPixelConstants(m_pMaterial.Get());
		const float time = m_flowSpeed * WaterUtils_MaterialTime()[0];
		const float phase = static_cast<float>(fmod(static_cast<double>(time), 0.5));
		c[8] = phase;
		c[9] = phase + 0.5f;
		const float blend = fabsf(0.5f - phase);
		c[10] = blend + blend;
		c[11] = time;
		c[0] = 0.5f;
		c[1] = -0.5f;
		c[2] = 0.5f / width + 0.5f;
		c[3] = 0.5f / height + 0.5f;
		c[4] = depthScale;
		c[5] = depthOffset;
		WaterUtils_EndPixelConstants(m_pMaterial.Get());
	}
	m_pMaterial.Get()->Set(context, 1, 0);
}

WaterShader3DefinitionNode::WaterShader3DefinitionNode()
{
	m_flowSpeed = g_SlSharedFloat_0_3;
	m_uScaling = 3.0f;
	m_uiCubeEnv = 0;
	m_uiWhiteWater = 0;
	m_vScaling = 1.0f;
	m_uiNormal = 0;
	m_uiFlowMap = 0;
	m_normalUVScale = g_SlSharedFloat_0_3;
	m_whiteWaterUVScale1 = g_SlSharedFloat_0_3;
	m_whiteWaterUVScale2 = g_SlSharedFloat_0_3;
	m_normalZScale = 0.185f;
	_mm_store_ps(m_shallowColour, _mm_setr_ps(0.9f, 0.9f, 0.9f, 0.5f));
	_mm_store_ps(m_deepColour, _mm_setr_ps(0.157f, 0.392f, 0.627f, 0.5f));
	_mm_store_ps(m_sparkleColour, _mm_setr_ps(1.0f, 1.0f, 1.0f, 15.0f));
	_mm_store_ps(m_fresnel, _mm_setr_ps(5.0f, 0.5f, 0.05f, 1.0f));
	_mm_store_ps(m_refraction, _mm_setr_ps(60.0f, 0.1f, 60.0f, 0.4f));
	_mm_store_ps(m_vVelocityParams, _mm_setr_ps(1.0f, 2.0f, 3.0f, 0.0f));
	_mm_store_ps(m_vSparkleParams, _mm_setr_ps(8.0f, 0.0f, 0.0f, 0.0f));
}

WaterShader3DefinitionNode::~WaterShader3DefinitionNode()
{
}

SlResPtr<SlMaterial2> g_WaterShader3_Material;   // 0x00EC003C

// The shared material: its data is registered and the material found and given its pass and
// sampler states when the first node of the class is made.
void WaterShader3DefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_WaterShader3_StaticData, g_WaterShader3_StaticDataSize, g_WaterShader3_StaticData2, g_WaterShader3_StaticData2Size, &context, 0);
	g_WaterShader3_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<22>::Calc("watershader3.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlRenderState state;
	WaterUtils_SetPassStates(state, g_WaterShader3_Material);
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_WaterShader3_Material->m_samplers[0], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_WaterShader3_Material->m_samplers[1], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(0);
		change.SetAddressV(0);
		WaterUtils_ApplySampler(g_WaterShader3_Material->m_samplers[2], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		WaterUtils_ApplySampler(g_WaterShader3_Material->m_samplers[3], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(0);
		change.SetAddressV(0);
		WaterUtils_ApplySampler(g_WaterShader3_Material->m_samplers[5], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_WaterShader3_Material->m_samplers[4], change);
	}
}

void WaterShader3DefinitionNode::OnDestroyStaticData(SlRenderContext& context, void*)
{
	g_WaterShader3_Material = SlResPtr<SlMaterial2>();
	SlResourceDatabase_UnregisterData(g_WaterShader3_StaticData, g_WaterShader3_StaticDataSize, g_WaterShader3_StaticData2, g_WaterShader3_StaticData2Size, &context, 0);
}

SE_RTTI* WaterShader3DefinitionNode::GetSE_RTTI() const  // 0x0045D490
{
	return &WaterShader3DefinitionNode::m_SE_RTTI;
}

SE_RTTI* WaterShader3DefinitionNode::GetSE_RTTIPtr() const
{
	return &WaterShader3DefinitionNode::m_SE_RTTI;
}

SeManagerBase* WaterShader3DefinitionNode::GetManager() const  // 0x0045D4A0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int WaterShader3DefinitionNode::GetManagerListVisible()  // 0x0045D4C0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WaterShader3DefinitionNode::GetMetaFileSerialise() const  // 0x0045D4D0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaterShader3DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0045D4E0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void WaterShader3DefinitionNode::CreateDepthMaterialTask(SlRenderContext& context, void*)
{
	m_pMaterial = SlMaterial2_Allocate();
	m_pMaterial.Get()->Instance(context, g_WaterShader3_Material);
}

int WaterShader3DefinitionNode::OnCreate()
{
	SlRenderer::AddRenderTask(this, &WaterShader3DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

int WaterShader3DefinitionNode::OnCreatedObjectFromFile()
{
	SlRenderer::AddRenderTask(this, &WaterShader3DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

void WaterShader3DefinitionNode::SetDepthShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Set(context, 0, 0);
}

// The colour and depth unset do the same work.
void WaterShader3DefinitionNode::UnSetColourShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Unset(context);
}

void WaterShader3DefinitionNode::UnSetDepthShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Unset(context);
}
