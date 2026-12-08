// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "WaterShader4Definition.h"
#include "WaterShaderUtils.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeTexture.h"
#include "SlMaths/Common/SlSimd.h"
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
#include "WaterSceneTaskHD.h"
#include <math.h>

class SeMenu;

void WaterShader4DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiCubeEnv", &m_uiCubeEnv);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormal", &m_uiNormal);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiDepthFog", &m_uiDepthFog);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFlowMap", &m_uiFlowMap);
	SeAttribute* const child = attributes->AddChild("Fresnel", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_vFresnel, 1, -1, -1, 0);
	child->m_type.m_fStep = 0.1f;
	child->m_type.m_fScale = 1.0f;
	child->m_type.m_fMin = -1000.0f;
	child->m_type.m_fMax = 1000.0f;
	attributes->AddChild("FlowSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fFlowSpeed, 1, -1, -1, 0);
	attributes->AddChild("U_Scaling", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fUScaling, 1, -1, -1, 0);
	attributes->AddChild("V_Scaling", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVScaling, 1, -1, -1, 0);
	attributes->AddChild("Normal_UV_Scale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fNormalUVScale, 1, -1, -1, 0);
	attributes->AddChild("Normal_Z_Scale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fNormalZScale, 1, -1, -1, 0);
	attributes->AddChild("WhiteWater_UV_Scale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fWhiteWaterUVScale, 1, -1, -1, 0);
	attributes->AddChild("WhiteWaterColour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_vWhiteWaterColour, 1, -1, -1, 0);
	attributes->AddChild("Sparkle_Colour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_vSparkleColour, 1, -1, -1, 0);
	attributes->AddChild("Refraction", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vRefraction, 1, -1, -1, 0);
	attributes->AddChild("m_vWhiteWaterParams", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vWhiteWaterParams, 1, -1, -1, 0);
	attributes->AddChild("m_vVelocityParams", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vVelocityParams, 1, -1, -1, 0);
	attributes->AddChild("m_vSparkleParams", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_vSparkleParams, 1, -1, -1, 0);
}

namespace
{
	const unsigned int kNoFlowMapHash = 0xA4C77627; // the flow map name that means "none"
}

// The defaults: no textures, flow speed 0.3, U scale 3, V and the UV scales 1, the normal map's
// Z scale 0.185, white colours (the sparkle's intensity 15), and the shader vectors.
WaterShader4DefinitionNode::WaterShader4DefinitionNode()
{
	m_fFlowSpeed = g_SlSharedFloat_0_3;
	m_fUScaling = 3.0f;
	m_uiCubeEnv = 0;
	m_uiDepthFog = 0;
	m_fVScaling = 1.0f;
	m_uiNormal = 0;
	m_uiFlowMap = 0;
	m_fNormalUVScale = g_SlSharedFloat_0_3;
	m_fWhiteWaterUVScale = g_SlSharedFloat_0_3;
	m_fNormalZScale = 0.185f;
	SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(m_vWhiteWaterColour);
	SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 15.0f).Store(m_vSparkleColour);
	SlSimdMath::SlVec(5.0f, 0.5f, 0.05f, 1.0f).Store(m_vFresnel);
	SlSimdMath::SlVec(60.0f, 0.1f, 60.0f, 0.4f).Store(m_vRefraction);
	SlSimdMath::SlVec(1.0f, 2.0f, 0.0f, 0.0f).Store(m_vVelocityParams);
	SlSimdMath::SlVec(0.25f, 0.5f, 0.0f, 0.4f).Store(m_vWhiteWaterParams);
	SlSimdMath::SlVec(8.0f, 0.0f, 0.0f, 0.0f).Store(m_vSparkleParams);
}

WaterShader4DefinitionNode::~WaterShader4DefinitionNode()
{
}

// Loading: once the base has resolved, each of the four textures is resolved by name and loaded
// (WaterUtils_TextureReady); when all are there the render-thread creation is queued. Deleting
// drops the four nodes and queues the material's release. The creation task fills the material's
// vertex constants from the attributes and puts the four textures into samplers 3, 2, 5 and 4.
int WaterShader4DefinitionNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	int ready = WaterUtils_TextureReady(m_pCubeEnv, m_uiCubeEnv);
	ready &= WaterUtils_TextureReady(m_pNormal, m_uiNormal);
	ready &= WaterUtils_TextureReady(m_pDepthFog, m_uiDepthFog);
	ready &= WaterUtils_TextureReady(m_pFlowMap, m_uiFlowMap);
	if (ready != 0)
	{
		SlRenderer::AddRenderTask(this, &WaterShader4DefinitionNode::OnCreateTask, 0, 0);
	}
	return ready;
}

int WaterShader4DefinitionNode::OnScheduledForDeletion()
{
	m_pCubeEnv = static_cast<SeDefinitionTextureNode*>(0);
	m_pNormal = static_cast<SeDefinitionTextureNode*>(0);
	m_pDepthFog = static_cast<SeDefinitionTextureNode*>(0);
	m_pFlowMap = static_cast<SeDefinitionTextureNode*>(0);
	SlRenderer::AddRenderTask(this, &WaterShader4DefinitionNode::OnScheduledForDeletionTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

void WaterShader4DefinitionNode::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_pMaterial.Reset();
}

void WaterShader4DefinitionNode::OnCreateTask(SlRenderContext& context, void*)
{
	if (m_pMaterial.Get() == 0)
	{
		return;
	}
	float* const c = WaterUtils_BeginConstants(m_pMaterial.Get());
	// c[0..2] fresnel; c[4..7] refraction (x and z inverted); c[8..10] the normal map's UV scale
	// and Z scale; c[12..13] the white water UV scale; c[16..19] the white water parameters,
	// c[20..23] its colour; c[24..27] the sparkle parameters (x at least 0.0001); c[36..37] the
	// velocity parameters; c[28..33] the flow map's texel size and size
	c[0] = m_vFresnel[0];
	c[1] = m_vFresnel[1];
	c[2] = m_vFresnel[2];
	c[4] = 1.0f / m_vRefraction[0];
	c[5] = m_vRefraction[1];
	c[6] = 1.0f / m_vRefraction[2];
	c[7] = m_vRefraction[3];
	c[8] = m_fNormalUVScale * m_fUScaling;
	c[9] = m_fNormalUVScale * m_fVScaling;
	c[10] = m_fNormalZScale;
	c[12] = m_fWhiteWaterUVScale * m_fUScaling;
	c[13] = m_fWhiteWaterUVScale * m_fVScaling;
	c[16] = m_vWhiteWaterParams[0];
	c[17] = m_vWhiteWaterParams[1];
	c[18] = m_vWhiteWaterParams[2];
	c[19] = m_vWhiteWaterParams[3];
	c[20] = m_vWhiteWaterColour[0];
	c[21] = m_vWhiteWaterColour[1];
	c[22] = m_vWhiteWaterColour[2];
	c[23] = m_vWhiteWaterColour[3];
	c[36] = m_vVelocityParams[0];
	c[37] = m_vVelocityParams[1];
	c[24] = m_vSparkleParams[0];
	c[25] = m_vSparkleParams[1];
	c[26] = m_vSparkleParams[2];
	c[27] = m_vSparkleParams[3];
	c[24] = m_vSparkleParams[0] > static_cast<double>(0.0001f) ? m_vSparkleParams[0] : 0.0001f;   // a NaN power floored too
	if (m_uiFlowMap == kNoFlowMapHash)
	{
		c[28] = -0.75f;
		c[29] = 0.0f;
		c[30] = 0.5f;
	}
	else if (m_pFlowMap.Get() != 0)
	{
		const SlResPtr<SlTexture> flow = m_pFlowMap->GetTexture();
		if (flow.Get() != 0)
		{
			WaterUtils_WriteTextureSize(c + 28, flow.Get());
		}
	}
	WaterUtils_SetMaterialTexture(m_pCubeEnv, context, m_pMaterial, 3);
	WaterUtils_SetMaterialTexture(m_pNormal, context, m_pMaterial, 2);
	WaterUtils_SetMaterialTexture(m_pDepthFog, context, m_pMaterial, 5);
	WaterUtils_SetMaterialTexture(m_pFlowMap, context, m_pMaterial, 4);
	WaterUtils_EndConstants(m_pMaterial.Get());
}

// Setting the colour pass: the creation constants are written again, the view being rendered
// lends its refraction (sampler 1) and depth (sampler 0) textures, and the pixel constants get
// the flow phase (time x flow speed, modulo 0.5: phase, phase + 0.5, the blend between them),
// the water light (the scene task's light colour times the white water w), half-texel
// offsets of the view texture, the camera's depth reconstruction and the sparkle colour times
// its intensity, the sparkle parameters' y and the context's inverse tone mapping scale. The material
// is set with pass 2 when the flow map is the "none" texture.
void WaterShader4DefinitionNode::SetColourShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() == 0)
	{
		return;
	}
	OnCreateTask(context, 0);
	SeWindowNode* const view = context.m_pWindow;
	float width = 1.0f;
	float height = 1.0f;
	const SlResPtr<SlTexture> refraction(view->m_targets[1]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 1, refraction, width, height);
	const SlResPtr<SlTexture> depth(view->m_targets[4]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 0, depth, width, height);

	float* const c = WaterUtils_BeginPixelConstants(m_pMaterial.Get());
	const float time = m_fFlowSpeed * WaterUtils_MaterialTime()[0];
	const float phase = fmodf(time, 0.5f);
	const SeInstanceCameraNode* const camera = view->m_pCamera;
	c[0] = phase;
	c[1] = phase + 0.5f;
	const float blend = fabsf(0.5f - phase);
	c[2] = blend + blend;
	c[3] = time;
	SlSimdMath::SlVector4 light;
	(SlSimdMath::SplatW(SlSimdMath::SlVec(m_vWhiteWaterParams)) * SlSimdMath::SlVec(g_Water13_LightVector)).Store(light);
	c[4] = light.X();
	c[5] = light.Y();
	c[6] = light.Z();
	c[7] = light.W();
	c[8] = 0.5f;
	c[9] = -0.5f;
	c[10] = 0.5f / width + 0.5f;
	c[11] = 0.5f / height + 0.5f;
	if (camera != 0)
	{
		WaterUtils_DepthParams(camera, c[16], c[17]);
	}
	const SlSimdMath::SlVec sparkle(m_vSparkleColour);
	SlSimdMath::SlVector4 sparkleColour;
	(sparkle * sparkle.W() * SlSimdMath::SlVec(m_vSparkleParams).Y() * context.m_toneMapping).Store(sparkleColour);
	c[12] = sparkleColour.X();
	c[13] = sparkleColour.Y();
	c[14] = sparkleColour.Z();
	c[15] = sparkleColour.W();
	WaterUtils_EndPixelConstants(m_pMaterial.Get());
	m_pMaterial->Set(context, m_uiFlowMap == kNoFlowMapHash ? 2 : 1, 0);
}

SlResPtr<SlMaterial2> g_WaterShader4_Material;  // 0x00EC002C

// The shared material: its data is registered and the material found and given its pass and
// sampler states when the first node of the class is made.
void WaterShader4DefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_WaterShader4_StaticData, g_WaterShader4_StaticDataSize, g_WaterShader4_StaticData2, g_WaterShader4_StaticData2Size, &context, 0);
	g_WaterShader4_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<22>::Calc("watershader4.material",
		kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlRenderState state;
	WaterUtils_SetPassStates(state, g_WaterShader4_Material);
	if (g_WaterShader4_Material->m_stateCount > 3)
	{
		g_WaterShader4_Material->m_pStates[3].Set(state);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(SlTextureFilter_Point);
		change.SetMagFilter(SlTextureFilter_Point);
		change.SetMipFilter(SlTextureFilter_Point);
		change.SetAddressU(SlTextureAddress_Clamp);
		change.SetAddressV(SlTextureAddress_Clamp);
		WaterUtils_ApplySampler(g_WaterShader4_Material->m_samplers[0], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(SlTextureFilter_Point);
		change.SetMagFilter(SlTextureFilter_Point);
		change.SetMipFilter(SlTextureFilter_Point);
		change.SetAddressU(SlTextureAddress_Clamp);
		change.SetAddressV(SlTextureAddress_Clamp);
		WaterUtils_ApplySampler(g_WaterShader4_Material->m_samplers[1], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(SlTextureAddress_Wrap);
		change.SetAddressV(SlTextureAddress_Wrap);
		WaterUtils_ApplySampler(g_WaterShader4_Material->m_samplers[2], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		WaterUtils_ApplySampler(g_WaterShader4_Material->m_samplers[3], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(SlTextureAddress_Clamp);
		change.SetAddressV(SlTextureAddress_Clamp);
		WaterUtils_ApplySampler(g_WaterShader4_Material->m_samplers[5], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(SlTextureFilter_Point);
		change.SetMagFilter(SlTextureFilter_Point);
		change.SetMipFilter(SlTextureFilter_Point);
		change.SetAddressU(SlTextureAddress_Clamp);
		change.SetAddressV(SlTextureAddress_Clamp);
		WaterUtils_ApplySampler(g_WaterShader4_Material->m_samplers[4], change);
	}
}

void WaterShader4DefinitionNode::OnDestroyStaticData(SlRenderContext& context, void*)
{
	g_WaterShader4_Material = SlResPtr<SlMaterial2>();
	SlResourceDatabase_UnregisterData(g_WaterShader4_StaticData, g_WaterShader4_StaticDataSize, g_WaterShader4_StaticData2, g_WaterShader4_StaticData2Size, &context, 0);
}

SE_RTTI* WaterShader4DefinitionNode::GetSE_RTTI() const  // 0x00452BE0
{
	return &WaterShader4DefinitionNode::m_SE_RTTI;
}

SE_RTTI* WaterShader4DefinitionNode::GetSE_RTTIPtr() const
{
	return &WaterShader4DefinitionNode::m_SE_RTTI;
}

SeManagerBase* WaterShader4DefinitionNode::GetManager() const  // 0x00452BF0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int WaterShader4DefinitionNode::GetManagerListVisible()  // 0x00452C10
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WaterShader4DefinitionNode::GetMetaFileSerialise() const  // 0x00452C20
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaterShader4DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00452C30
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int WaterShader4DefinitionNode::OnCreate()
{
	SlRenderer::AddRenderTask(this, &WaterShader4DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

int WaterShader4DefinitionNode::OnCreatedObjectFromFile()
{
	SlRenderer::AddRenderTask(this, &WaterShader4DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

void WaterShader4DefinitionNode::CreateDepthMaterialTask(SlRenderContext& context, void*)
{
	m_pMaterial = SlMaterial2_Allocate();
	m_pMaterial.Get()->Instance(context, g_WaterShader4_Material);
}

void WaterShader4DefinitionNode::SetDepthShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() != 0)
	{
		m_pMaterial.Get()->Set(context, 0, 0);
	}
}

// The colour and depth unset do the same work.
void WaterShader4DefinitionNode::UnSetColourShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() != 0)
	{
		m_pMaterial.Get()->Unset(context);
	}
}

void WaterShader4DefinitionNode::UnSetDepthShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() != 0)
	{
		m_pMaterial.Get()->Unset(context);
	}
}
