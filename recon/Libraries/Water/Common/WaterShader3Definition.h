#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class WaterShader3DefinitionNode : public ShaderDefinitionBaseNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    int OnCreatedObjectFromFile();
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EACFB8
    void UnSetColourShader(SlRenderContext&);  // 0x0045EE00 folded into WaterShader3DefinitionNode::UnSetDepthShader on PC (vtable slots 77 and 79 both point there)
    // GetSE_RTTI() const;  // 0x0045D490
    // GetManager() const;  // 0x0045D4A0
    // GetManagerListVisible();  // 0x0045D4C0
    // GetMetaFileSerialise() const;  // 0x0045D4D0
    // SetMetaFileSerialise(unsigned int);  // 0x0045D4E0
    static void OnCreateStaticData(SlRenderContext&, void*);  // 0x0045D4F0
    static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x0045D890
    WaterShader3DefinitionNode();  // 0x0045D940
    ~WaterShader3DefinitionNode();  // 0x0045DAD0
    // ~WaterShader3DefinitionNode();  // 0x0045DB10
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0045DC40
    void CreateDepthMaterialTask(SlRenderContext&, void*);  // 0x0045E480
    int OnCreate();  // 0x0045E560
    int OnPostLoadResolve();  // 0x0045E580
    int OnScheduledForDeletion();  // 0x0045E660
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x0045E6B0
    void OnCreateTask(SlRenderContext&, void*);  // 0x0045E740
    void SetColourShader(SlRenderContext&);  // 0x0045EAA0
    void SetDepthShader(SlRenderContext&);  // 0x0045EDE0
    void UnSetDepthShader(SlRenderContext&);  // 0x0045EE00

    unsigned int m_uiCubeEnv; // +0x80
    unsigned int m_uiWhiteWater; // +0x84
    unsigned int m_uiNormal; // +0x88
    unsigned int m_uiFlowMap; // +0x8C
    float m_flowSpeed; // +0x90
    float m_uScaling; // +0x94
    float m_vScaling; // +0x98
    float m_normalUVScale; // +0x9C
    float m_whiteWaterUVScale1; // +0xA0
    float m_whiteWaterUVScale2; // +0xA4
    float m_normalZScale; // +0xA8
    char m_unknownAC[0x4];
    SlResPtr<SlMaterial2 > m_pMaterial; // +0xB0
    char m_unknownB4[0xC];
    float m_shallowColour[4]; // +0xC0
    float m_deepColour[4]; // +0xD0
    float m_sparkleColour[4]; // +0xE0
    float m_fresnel[4]; // +0xF0
    float m_refraction[4]; // +0x100
    float m_vVelocityParams[4]; // +0x110
    float m_vWhiteWaterParams[4]; // +0x120
    float m_vSparkleParams[4]; // +0x130
    SePtr<SeDefinitionTextureNode > m_pCubeEnv; // +0x140
    SePtr<SeDefinitionTextureNode > m_pWhiteWater; // +0x148
    SePtr<SeDefinitionTextureNode > m_pNormal; // +0x150
    SePtr<SeDefinitionTextureNode > m_pFlowMap; // +0x158
    WaterShaderTextureName m_unknown160; // +0x160
    WaterShaderTextureName m_unknown180; // +0x180
    WaterShaderTextureName m_unknown1A0; // +0x1A0
    WaterShaderTextureName m_unknown1C0; // +0x1C0
};
