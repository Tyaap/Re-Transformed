// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).
#include "Libraries/Water/Common/AfterburnerWaterShaderDefinition.h"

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
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"
#include "Libraries/Water/Common/WaterShaderData.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"

class SeMenu;

void AfterburnerWaterShaderDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiCubeEnv", &m_uiCubeEnv);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormal", &m_uiNormal);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFoamTexture", &m_uiFoamTexture);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFoamMapping", &m_uiFoamMapping);
	{
		SeAttribute* const child = attributes->AddChild("Fresnel", SeDataType(16, 0, 0x7FFFFFFF), &m_fresnel, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -1000.0f;
		child->m_type.m_fMax = 1000.0f;
	}
	attributes->AddChild("Shallow_Colour", SeDataType(17, 0, 0x7FFFFFFF), &m_shallowColour, 1, -1, -1, 0);
	attributes->AddChild("Deep_Colour", SeDataType(17, 0, 0x7FFFFFFF), &m_deepColour, 1, -1, -1, 0);
	attributes->AddChild("FlowSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_flowSpeed, 1, -1, -1, 0);
	attributes->AddChild("Normal_U_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_normalUScale, 1, -1, -1, 0);
	attributes->AddChild("Normal_V_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_normalVScale, 1, -1, -1, 0);
	attributes->AddChild("Normal_Z_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_normalZScale, 1, -1, -1, 0);
	attributes->AddChild("Normal_U_Speed", SeDataType(7, 0, 0x7FFFFFFF), &m_normalUSpeed, 1, -1, -1, 0);
	attributes->AddChild("Normal_V_Speed", SeDataType(7, 0, 0x7FFFFFFF), &m_normalVSpeed, 1, -1, -1, 0);
	attributes->AddChild("Foam_U_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_foamUScale, 1, -1, -1, 0);
	attributes->AddChild("Foam_V_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_foamVScale, 1, -1, -1, 0);
	attributes->AddChild("Foam_Speed", SeDataType(7, 0, 0x7FFFFFFF), &m_foamSpeed, 1, -1, -1, 0);
	attributes->AddChild("Foam_Brightness", SeDataType(7, 0, 0x7FFFFFFF), &m_foamBrightness, 1, -1, -1, 0);
	attributes->AddChild("Sparkle_Colour", SeDataType(17, 0, 0x7FFFFFFF), &m_sparkleColour, 1, -1, -1, 0);
	{
		SeAttribute* const child = attributes->AddChild("Sparkle_Normal_Scale", SeDataType(7, 0, 0x7FFFFFFF), &m_sparkleNormalScale, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.01f;
		child->m_type.m_fScale = 0.1f;
		child->m_type.m_fMin = -100.0f;
		child->m_type.m_fMax = 100.0f;
	}
	{
		SeAttribute* const child = attributes->AddChild("Sparkle_Power", SeDataType(7, 0, 0x7FFFFFFF), &m_sparklePower, 1, -1, -1, 0);
		child->m_type.m_fStep = 1.0f;
		child->m_type.m_fScale = 10.0f;
		child->m_type.m_fMin = 0.0001f;
		child->m_type.m_fMax = 1000.0f;
	}
	attributes->AddChild("Refraction", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_refraction, 1, -1, -1, 0);
}

int AfterburnerWaterShaderDefinitionNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	int ready = WaterUtils_TextureReady(m_pCubeEnv, m_uiCubeEnv);
	ready &= WaterUtils_TextureReady(m_pNormal, m_uiNormal);
	ready &= WaterUtils_TextureReady(m_pFoamTexture, m_uiFoamTexture);
	ready &= WaterUtils_TextureReady(m_pFoamMapping, m_uiFoamMapping);
	if (ready != 0)
	{
		SlRenderer::AddRenderTask(this, &AfterburnerWaterShaderDefinitionNode::OnCreateTask, 0, 0);
	}
	return ready;
}

int AfterburnerWaterShaderDefinitionNode::OnScheduledForDeletion()
{
	m_pCubeEnv = static_cast<SeDefinitionTextureNode*>(0);
	m_pNormal = static_cast<SeDefinitionTextureNode*>(0);
	m_pFoamTexture = static_cast<SeDefinitionTextureNode*>(0);
	m_pFoamMapping = static_cast<SeDefinitionTextureNode*>(0);
	SlRenderer::AddRenderTask(this, &AfterburnerWaterShaderDefinitionNode::OnScheduledForDeletionTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

void AfterburnerWaterShaderDefinitionNode::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_pMaterial.Reset();
}

void AfterburnerWaterShaderDefinitionNode::OnCreateTask(SlRenderContext& context, void*)
{
	SlResPtr<SlMaterial2>& material = m_pMaterial;
	if (material.Get() == 0)
	{
		return;
	}
	float* const c = WaterUtils_BeginConstants(material.Get());
	c[8] = m_fresnel[0];
	c[9] = m_fresnel[1];
	c[10] = m_fresnel[2];
	c[12] = 1.0f / m_refraction[0];
	c[13] = m_refraction[1];
	c[14] = 1.0f / m_refraction[2];
	c[15] = m_refraction[3];
	c[32] = m_normalUScale;
	c[33] = m_normalVScale;
	c[34] = m_normalZScale;
	c[36] = m_foamUScale;
	c[37] = m_foamVScale;
	c[38] = m_foamBrightness;
	c[16] = m_normalUSpeed;
	c[17] = m_normalVSpeed;
	c[20] = m_sparkleNormalScale;
	c[21] = m_sparkleNormalScale;
	c[22] = m_sparkleNormalScale;
	c[23] = m_sparklePower > static_cast<double>(0.0001f) ? m_sparklePower : 0.0001f;   // a NaN power floored too
	// the colours premultiplied by their alpha
	const SlSimdMath::SlVec shallowColour(m_shallowColour);
	const SlSimdMath::SlVector4 shallow = SlSimdMath::SplatX(SlSimdMath::SplatW(shallowColour)) * shallowColour;
	c[24] = shallow.X();
	c[25] = shallow.Y();
	c[26] = shallow.Z();
	const SlSimdMath::SlVec deepColour(m_deepColour);
	const SlSimdMath::SlVector4 deep = SlSimdMath::SplatX(SlSimdMath::SplatW(deepColour)) * deepColour;
	c[28] = deep.X();
	c[29] = deep.Y();
	c[30] = deep.Z();
	SePtr<SeDefinitionTextureNode>& mapping = m_pFoamMapping;
	if (mapping.Get() != 0)
	{
		const SlResPtr<SlTexture> texture = mapping->GetTexture();
		if (texture.Get() != 0)
		{
			WaterUtils_WriteTextureSize(c, texture.Get());
		}
	}
	WaterUtils_SetMaterialTexture(m_pCubeEnv, context, material, 3);
	WaterUtils_SetMaterialTexture(m_pNormal, context, material, 2);
	WaterUtils_SetMaterialTexture(m_pFoamTexture, context, material, 5);
	WaterUtils_SetMaterialTexture(mapping, context, material, 4);
	WaterUtils_EndConstants(material.Get());
}

void AfterburnerWaterShaderDefinitionNode::SetColourShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() == 0)
	{
		return;
	}
	SeWindowNode* const view = context.m_pWindow;
	float width = 1.0f;
	float height = 1.0f;
	const SlResPtr<SlTexture> refraction(view->m_targets[1]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 1, refraction, width, height);
	const SlResPtr<SlTexture> depth(view->m_targets[4]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 0, depth, width, height);
	float* const c = WaterUtils_BeginPixelConstants(m_pMaterial.Get());
	const float time = m_flowSpeed * WaterUtils_MaterialTime()[0];
	const float phase = static_cast<float>(fmod(static_cast<double>(time), 0.5));
	c[0] = phase;
	c[1] = phase + 0.5f;
	c[2] = fabsf(0.5f - phase) + fabsf(0.5f - phase);
	double whole;
	c[3] = static_cast<float>(modf(static_cast<double>(m_foamSpeed * time), &whole)) - 0.5f;
	c[4] = 0.5f;
	c[5] = -0.5f;
	c[6] = 0.5f / width + 0.5f;
	c[7] = 0.5f / height + 0.5f;
	const SeInstanceCameraNode* const camera = view->m_pCamera;
	if (camera != 0)
	{
		WaterUtils_DepthParams(camera, c[12], c[13]);
	}
	// the sparkle colour scaled by its intensity (w) and the tone mapping
	const SlSimdMath::SlVec colour(m_sparkleColour);
	SlSimdMath::SlVector4 sparkle;
	(colour * SlSimdMath::SplatX(SlSimdMath::SplatW(colour)) * SlSimdMath::SlVec::Splat(context.m_toneMapping)).Store(sparkle);
	c[8] = sparkle.X();
	c[9] = sparkle.Y();
	c[10] = sparkle.Z();
	WaterUtils_EndPixelConstants(m_pMaterial.Get());
	m_pMaterial.Get()->Set(context, 1, 0);
}

// A shader definition's texture node attribute (the compiled template takes the name in EDI):
// added under the attributes as a node reference (data type 0x08040005, any value), saved (1),
// with no range or message.
void WaterUtils_RegisterNodeAttribute(SeAttribute* attributes, const char* name, void* node)
{
	const SlStringT<char> label(name);
	attributes->AddChild(label, SeDataType(0x8040005, 0, 0x7FFFFFFF), node, 1, -1, 0xFFFFFFFF, 0);
}

AfterburnerWaterShaderDefinitionNode::AfterburnerWaterShaderDefinitionNode()
{
	// the five colours / factors stored whole from their constants (movaps on the PC)
	SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(m_sparkleColour);
	SlSimdMath::SlVec(0.2f, 0.2f, 1.0f, 0.2f).Store(m_shallowColour);
	SlSimdMath::SlVec(0.2f, 0.2f, 1.0f, 1.0f).Store(m_deepColour);
	SlSimdMath::SlVec(5.0f, 0.5f, 0.05f, 1.0f).Store(m_fresnel);
	SlSimdMath::SlVec(60.0f, 0.1f, 60.0f, 0.4f).Store(m_refraction);
	m_uiCubeEnv = 0;
	m_uiFoamTexture = 0;
	m_uiNormal = 0;
	m_uiFoamMapping = 0;
	m_flowSpeed = g_SlSharedFloat_0_3;
	m_foamUScale = 1.0f;
	m_foamVScale = 10.0f;
	m_foamSpeed = 0.01f;
	m_foamBrightness = 2.0f;
	m_normalUSpeed = 1.0f;
	m_normalVSpeed = 1.0f;
	m_normalUScale = 1.0f;
	m_normalVScale = 1.0f;
	m_normalZScale = 0.185f;
	m_sparkleNormalScale = 0.08f;
	m_sparklePower = 60.0f;
}

AfterburnerWaterShaderDefinitionNode::~AfterburnerWaterShaderDefinitionNode()
{
}

SlResPtr<SlMaterial2> g_AfterburnerWaterShader_Material;   // 0x00EC0034

// The shared material: its data is registered and the material found and given its pass and
// sampler states when the first node of the class is made.
void AfterburnerWaterShaderDefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_AfterburnerWaterShader_StaticData, g_AfterburnerWaterShader_StaticDataSize, g_AfterburnerWaterShader_StaticData2, g_AfterburnerWaterShader_StaticData2Size, &context, 0);
	g_AfterburnerWaterShader_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("afterburnerwatershader.material")>::Calc("afterburnerwatershader.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlRenderState state;
	WaterUtils_SetPassStates(state, g_AfterburnerWaterShader_Material);
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_AfterburnerWaterShader_Material->m_samplers[0], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_AfterburnerWaterShader_Material->m_samplers[1], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(0);
		change.SetAddressV(0);
		WaterUtils_ApplySampler(g_AfterburnerWaterShader_Material->m_samplers[2], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		WaterUtils_ApplySampler(g_AfterburnerWaterShader_Material->m_samplers[3], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(0);
		change.SetAddressV(0);
		WaterUtils_ApplySampler(g_AfterburnerWaterShader_Material->m_samplers[5], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(2);
		change.SetMagFilter(2);
		change.SetMipFilter(2);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_AfterburnerWaterShader_Material->m_samplers[4], change);
	}
}

void AfterburnerWaterShaderDefinitionNode::OnDestroyStaticData(SlRenderContext& context, void*)
{
	g_AfterburnerWaterShader_Material = SlResPtr<SlMaterial2>();
	SlResourceDatabase_UnregisterData(g_AfterburnerWaterShader_StaticData, g_AfterburnerWaterShader_StaticDataSize, g_AfterburnerWaterShader_StaticData2, g_AfterburnerWaterShader_StaticData2Size, &context, 0);
}

SE_RTTI* AfterburnerWaterShaderDefinitionNode::GetSE_RTTI() const  // 0x00458180
{
	return &AfterburnerWaterShaderDefinitionNode::m_SE_RTTI;
}

SE_RTTI* AfterburnerWaterShaderDefinitionNode::GetSE_RTTIPtr() const
{
	return &AfterburnerWaterShaderDefinitionNode::m_SE_RTTI;
}

SeManagerBase* AfterburnerWaterShaderDefinitionNode::GetManager() const  // 0x00458190
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int AfterburnerWaterShaderDefinitionNode::GetManagerListVisible()  // 0x004581B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int AfterburnerWaterShaderDefinitionNode::GetMetaFileSerialise() const  // 0x004581C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void AfterburnerWaterShaderDefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004581D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void AfterburnerWaterShaderDefinitionNode::CreateDepthMaterialTask(SlRenderContext& context, void*)
{
	m_pMaterial = SlMaterial2_Allocate();
	m_pMaterial.Get()->Instance(context, g_AfterburnerWaterShader_Material);
}

int AfterburnerWaterShaderDefinitionNode::OnCreate()
{
	SlRenderer::AddRenderTask(this, &AfterburnerWaterShaderDefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

int AfterburnerWaterShaderDefinitionNode::OnCreatedObjectFromFile()
{
	SlRenderer::AddRenderTask(this, &AfterburnerWaterShaderDefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

void AfterburnerWaterShaderDefinitionNode::SetDepthShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() != 0)
	{
		m_pMaterial.Get()->Set(context, 0, 0);
	}
}

// The colour and depth unset do the same work.
void AfterburnerWaterShaderDefinitionNode::UnSetColourShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() != 0)
	{
		m_pMaterial.Get()->Unset(context);
	}
}

void AfterburnerWaterShaderDefinitionNode::UnSetDepthShader(SlRenderContext& context)
{
	if (m_pMaterial.Get() != 0)
	{
		m_pMaterial.Get()->Unset(context);
	}
}
