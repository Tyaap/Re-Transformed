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
#include "Libraries/Water/Common/WaterShader2Definition.h"
#include "WaterShaderUtils.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlMaterial2.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Water/Common/AfterburnerWaterShaderDefinition.h"
#include "Libraries/Water/Common/WaterShaderData.h"

class SeMenu;

void WaterShader2DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiCubeEnv", &m_uiCubeEnv);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFoamMap", &m_uiFoamMap);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiFoam", &m_uiFoam);
	WaterUtils_RegisterNodeAttribute(attributes, "m_uiNormal", &m_uiNormal);
	attributes->AddChild("ShallowColour", SeDataType(17, 0, 0x7FFFFFFF), &m_shallowColour, 1, -1, -1, 0);
	attributes->AddChild("DeepColour", SeDataType(17, 0, 0x7FFFFFFF), &m_deepColour, 1, -1, -1, 0);
	attributes->AddChild("FoamColour", SeDataType(17, 0, 0x7FFFFFFF), &m_foamColour, 1, -1, -1, 0);
	{
		SeAttribute* const child = attributes->AddChild("Fresnel", SeDataType(16, 0, 0x7FFFFFFF), &m_fresnel, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -1000.0f;
		child->m_type.m_fMax = 1000.0f;
	}
	attributes->AddChild("Refraction", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_refraction, 1, -1, -1, 0);
	attributes->AddChild("Normal_Z_Scale", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_normalZScale, 1, -1, -1, 0);
	{
		SeAttribute* const child = attributes->AddChild("Normal_UV_Scale", SeDataType(16, 0, 0x7FFFFFFF), &m_normalUVScale, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -10000.0f;
		child->m_type.m_fMax = 10000.0f;
	}
	{
		SeAttribute* const child = attributes->AddChild("Normal_UV_Speed", SeDataType(16, 0, 0x7FFFFFFF), &m_normalUVSpeed, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -10000.0f;
		child->m_type.m_fMax = 10000.0f;
	}
	{
		SeAttribute* const child = attributes->AddChild("Foam_UV_Scale", SeDataType(16, 0, 0x7FFFFFFF), &m_foamUVScale, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -10000.0f;
		child->m_type.m_fMax = 10000.0f;
	}
	{
		SeAttribute* const child = attributes->AddChild("Foam_UV_Speed", SeDataType(16, 0, 0x7FFFFFFF), &m_foamUVSpeed, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = -10000.0f;
		child->m_type.m_fMax = 10000.0f;
	}
}

int WaterShader2DefinitionNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	int ready = WaterUtils_TextureReady(m_pFoamMap, m_uiFoamMap);
	ready &= WaterUtils_TextureReady(m_pCubeEnv, m_uiCubeEnv);
	ready &= WaterUtils_TextureReady(m_pNormal, m_uiNormal);
	ready &= WaterUtils_TextureReady(m_pFoam, m_uiFoam);
	if (ready != 0)
	{
		SlRenderer::AddRenderTask(this, &WaterShader2DefinitionNode::OnCreateTask, 0, 0);
	}
	return ready;
}

int WaterShader2DefinitionNode::OnScheduledForDeletion()
{
	m_pFoamMap = static_cast<SeDefinitionTextureNode*>(0);
	m_pCubeEnv = static_cast<SeDefinitionTextureNode*>(0);
	m_pNormal = static_cast<SeDefinitionTextureNode*>(0);
	m_pFoam = static_cast<SeDefinitionTextureNode*>(0);
	SlRenderer::AddRenderTask(this, &WaterShader2DefinitionNode::OnScheduledForDeletionTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

void WaterShader2DefinitionNode::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_pMaterial.Reset();
}

void WaterShader2DefinitionNode::OnCreateTask(SlRenderContext& context, void*)
{
	SlResPtr<SlMaterial2>& material = m_pMaterial;
	if (material.Get() == 0)
	{
		return;
	}
	float* const c = WaterUtils_BeginConstants(material.Get());
	// c[0..2] and c[4..6] two colours times their intensity; c[8..13] the scroll
	// parameters; c[16..18] the refraction (x and z inverted); c[20..29], c[32..33], c[36..39]
	// more vectors as edited
	// each colour times its intensity (w)
	SlSimdMath::SlVector4 shallow;
	SlSimdMath::SlVector4 deep;
	(SlSimdMath::SplatX(SlSimdMath::SplatW(SlSimdMath::SlVec(m_shallowColour))) * SlSimdMath::SlVec(m_shallowColour)).Store(shallow);
	(SlSimdMath::SplatX(SlSimdMath::SplatW(SlSimdMath::SlVec(m_deepColour))) * SlSimdMath::SlVec(m_deepColour)).Store(deep);
	SlSimdMath::SlVector4 refraction;
	SlSimdMath::SlVec(_mm_setr_ps(1.0f / m_refraction[0], m_refraction[1], 1.0f / m_refraction[2], m_refraction[3])).Store(refraction);
	for (int i = 0; i < 3; ++i)
	{
		c[0 + i] = shallow[i];
		c[4 + i] = deep[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		c[8 + i] = m_foamColour[i];
	}
	c[12] = m_fresnel[0];
	c[13] = m_fresnel[1];
	for (int i = 0; i < 3; ++i)
	{
		c[16 + i] = refraction[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		c[20 + i] = m_normalUVScale[i];
		c[24 + i] = m_normalUVSpeed[i];
	}
	c[28] = m_foamUVScale[0];
	c[29] = m_foamUVScale[1];
	c[32] = m_foamUVSpeed[0];
	c[33] = m_foamUVSpeed[1];
	for (int i = 0; i < 4; ++i)
	{
		c[36 + i] = m_normalZScale[i];
	}
	WaterUtils_SetMaterialTexture(m_pFoamMap, context, material, 0);
	WaterUtils_SetMaterialTexture(m_pCubeEnv, context, material, 1);
	WaterUtils_SetMaterialTexture(m_pNormal, context, material, 2);
	WaterUtils_SetMaterialTexture(m_pFoam, context, material, 3);
	WaterUtils_EndConstants(material.Get());
}

void WaterShader2DefinitionNode::SetColourShader(SlRenderContext& context)
{
	SeWindowNode* const view = context.m_pWindow;
	float width = 1.0f;
	float height = 1.0f;
	const SlResPtr<SlTexture> refraction(view->m_targets[1]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 5, refraction, width, height);
	const SlResPtr<SlTexture> depth(view->m_targets[4]);
	WaterUtils_SetViewTexture(context, m_pMaterial.Get(), 4, depth, width, height);
	const SeInstanceCameraNode* const camera = view->m_pCamera;
	if (camera != 0)
	{
		float depthScale;
		float depthOffset;
		WaterUtils_DepthParams(camera, depthScale, depthOffset);
		float* const c = WaterUtils_BeginPixelConstants(m_pMaterial.Get());
		const float* const time = &WaterUtils_MaterialTime()[0];
		c[0] = time[0];
		c[1] = time[1];
		c[2] = time[2];
		c[3] = time[3];
		c[4] = 0.5f;
		c[5] = -0.5f;
		c[6] = 0.5f / width + 0.5f;
		c[7] = 0.5f / height + 0.5f;
		c[8] = depthScale;
		c[9] = depthOffset;
		WaterUtils_EndPixelConstants(m_pMaterial.Get());
	}
	m_pMaterial.Get()->Set(context, 1, 0);
}

WaterShader2DefinitionNode::WaterShader2DefinitionNode()
	: m_shallowColour(SlSimdMath::SlVec(_mm_setr_ps(0.9f, 0.9f, 0.9f, 0.5f)))
	, m_deepColour(SlSimdMath::SlVec(_mm_setr_ps(0.157f, 0.392f, 0.627f, 0.5f)))
	, m_foamColour(SlSimdMath::SlVec(_mm_setr_ps(1.0f, 1.0f, 1.0f, 0.5f)))
	, m_fresnel(SlSimdMath::SlVec(_mm_setr_ps(5.0f, 0.25f, 0.01f, 1.0f)))
	, m_refraction(SlSimdMath::SlVec(_mm_setr_ps(20.0f, 0.04f, 30.0f, 0.2f)))
	, m_normalUVScale(SlSimdMath::SlVec(_mm_setr_ps(40.0f, 10.0f, 20.0f, 5.0f)))
	, m_normalUVSpeed(SlSimdMath::SlVec(_mm_setr_ps(0.04f, 0.01f, -0.02f, -0.005f)))
	, m_foamUVScale(SlSimdMath::SlVec(_mm_setr_ps(40.0f, 10.0f, 40.0f, 10.0f)))
	, m_foamUVSpeed(SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, 0.0f, 0.0f)))
	, m_normalZScale(SlSimdMath::SlVec(_mm_setr_ps(0.1f, 0.1f, 16.0f, 0.1f)))
	, m_uiFoamMap(0)
	, m_uiCubeEnv(0)
	, m_uiNormal(0)
	, m_uiFoam(0)
{
	m_unknown134[0] = 0xB00B1E55;
	m_unknown134[1] = 0xB00B1E55;
	m_unknown134[2] = 0xB00B1E55;
}

WaterShader2DefinitionNode::~WaterShader2DefinitionNode()
{
}

SlResPtr<SlMaterial2> g_WaterShader2_Material;   // 0x00EC0038

// The shared material: its data is registered and the material found and given its pass and
// sampler states when the first node of the class is made.
void WaterShader2DefinitionNode::OnCreateStaticData(SlRenderContext& context, void*)
{
	SlResourceDatabase_RegisterData(g_WaterShader2_StaticData, g_WaterShader2_StaticDataSize, g_WaterShader2_StaticData2, g_WaterShader2_StaticData2Size, &context, 0);
	g_WaterShader2_Material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<22>::Calc("watershader2.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlRenderState state;
	WaterUtils_SetPassStates(state, g_WaterShader2_Material);
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_WaterShader2_Material->m_samplers[4], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetMinFilter(1);
		change.SetMagFilter(1);
		change.SetMipFilter(1);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_WaterShader2_Material->m_samplers[5], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(0);
		change.SetAddressV(0);
		WaterUtils_ApplySampler(g_WaterShader2_Material->m_samplers[2], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		WaterUtils_ApplySampler(g_WaterShader2_Material->m_samplers[1], change);
	}
	{
		SlSamplerState change;
		change.SetAddressU(0);
		change.SetAddressV(0);
		WaterUtils_ApplySampler(g_WaterShader2_Material->m_samplers[3], change);
	}
	{
		SlSamplerState change;
		change.SetSrgb(0);
		change.SetAddressU(2);
		change.SetAddressV(2);
		WaterUtils_ApplySampler(g_WaterShader2_Material->m_samplers[0], change);
	}
}

void WaterShader2DefinitionNode::OnDestroyStaticData(SlRenderContext& context, void*)
{
	g_WaterShader2_Material = SlResPtr<SlMaterial2>();
	SlResourceDatabase_UnregisterData(g_WaterShader2_StaticData, g_WaterShader2_StaticDataSize, g_WaterShader2_StaticData2, g_WaterShader2_StaticData2Size, &context, 0);
}

unsigned int WaterShader2DefinitionNode::GetMetaFileSerialise() const  // 0x00459CE0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaterShader2DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00459CF0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int WaterShader2DefinitionNode::OnCreate()
{
	SlRenderer::AddRenderTask(this, &WaterShader2DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

int WaterShader2DefinitionNode::OnCreatedObjectFromFile()
{
	SlRenderer::AddRenderTask(this, &WaterShader2DefinitionNode::CreateDepthMaterialTask, 0, 0);
	return 1;
}

void WaterShader2DefinitionNode::CreateDepthMaterialTask(SlRenderContext& context, void*)
{
	m_pMaterial = SlMaterial2_Allocate();
	m_pMaterial.Get()->Instance(context, g_WaterShader2_Material);
}

void WaterShader2DefinitionNode::SetDepthShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Set(context, 0, 0);
}

// The colour and depth unset do the same work.
void WaterShader2DefinitionNode::UnSetColourShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Unset(context);
}

void WaterShader2DefinitionNode::UnSetDepthShader(SlRenderContext& context)
{
	m_pMaterial.Get()->Unset(context);
}

SE_RTTI* WaterShader2DefinitionNode::GetSE_RTTI() const  // 0x00459C80
{
	return &WaterShader2DefinitionNode::m_SE_RTTI;
}

SE_RTTI* WaterShader2DefinitionNode::GetSE_RTTIPtr() const
{
	return &WaterShader2DefinitionNode::m_SE_RTTI;
}

SeManagerBase* WaterShader2DefinitionNode::GetManager() const  // 0x00459C90
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int WaterShader2DefinitionNode::GetManagerListVisible()  // 0x00459CB0
{
	return m_SE_RTTI.m_managerListVisible;
}
