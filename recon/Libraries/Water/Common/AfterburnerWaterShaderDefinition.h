#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "WaterShaderUtils.h"
#include "ShaderDefinitionBase.h"

class SeAttribute;

void WaterUtils_RegisterNodeAttribute(SeAttribute* attributes, const char* name, void* node);  // 0x004545C0

class SE_RTTI;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class AfterburnerWaterShaderDefinitionNode : public ShaderDefinitionBaseNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x00458180
	int OnCreatedObjectFromFile();
	SeManagerBase* GetManager() const;  // 0x00458190
	int GetManagerListVisible();  // 0x004581B0
	unsigned int GetMetaFileSerialise() const;  // 0x004581C0
	void SetMetaFileSerialise(unsigned int serialise);  // 0x004581D0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EAF818
	void UnSetColourShader(SlRenderContext& context);  // 0x00459C60
	static void OnCreateStaticData(SlRenderContext& context, void*);  // 0x004581E0
	static void OnDestroyStaticData(SlRenderContext& context, void*);  // 0x00458590
	AfterburnerWaterShaderDefinitionNode();  // 0x00458640
	~AfterburnerWaterShaderDefinitionNode();  // 0x004587E0
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x00458950
	void OnCreateTask(SlRenderContext& context, void*);  // 0x00459360
	int OnCreate();  // 0x00459440
	int OnPostLoadResolve();  // 0x00459460
	int OnScheduledForDeletion();  // 0x00459540
	void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x00459590
	void OnUpdateMaterial(SlRenderContext& context, void*);  // 0x00459620
	void SetColourShader(SlRenderContext& context);  // 0x004598F0
	void SetDepthShader(SlRenderContext& context);  // 0x00459C40
	void UnSetDepthShader(SlRenderContext& context);  // 0x00459C60

	SlSimdMath::SlVector4 m_sparkleColour; // +0x80
	float m_shallowColour[4]; // +0x90
	float m_deepColour[4]; // +0xA0
	float m_fresnel[4]; // +0xB0
	float m_refraction[4]; // +0xC0
	unsigned int m_uiCubeEnv; // +0xD0
	unsigned int m_uiFoamTexture; // +0xD4
	unsigned int m_uiNormal; // +0xD8
	unsigned int m_uiFoamMapping; // +0xDC
	float m_flowSpeed; // +0xE0
	float m_foamUScale; // +0xE4
	float m_foamVScale; // +0xE8
	float m_foamSpeed; // +0xEC
	float m_foamBrightness; // +0xF0
	float m_normalUSpeed; // +0xF4
	float m_normalVSpeed; // +0xF8
	float m_normalUScale; // +0xFC
	float m_normalVScale; // +0x100
	float m_normalZScale; // +0x104
	float m_sparkleNormalScale; // +0x108
	float m_sparklePower; // +0x10C
	SlResPtr<SlMaterial2> m_pMaterial; // +0x110
	char m_unknown114[0xC];
	SePtr<SeDefinitionTextureNode> m_pCubeEnv; // +0x120
	SePtr<SeDefinitionTextureNode> m_pFoamTexture; // +0x128
	SePtr<SeDefinitionTextureNode> m_pNormal; // +0x130
	SePtr<SeDefinitionTextureNode> m_pFoamMapping; // +0x138
	WaterShaderTextureName m_unknown140; // +0x140
	WaterShaderTextureName m_unknown160; // +0x160
	WaterShaderTextureName m_unknown180; // +0x180
	WaterShaderTextureName m_unknown1A0; // +0x1A0
	static SlResPtr<SlMaterial2> sm_pMaterial;  // 0x00EC0034
};
