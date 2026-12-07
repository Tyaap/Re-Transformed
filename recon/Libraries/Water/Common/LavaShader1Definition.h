#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class LavaShader1DefinitionNode : public ShaderDefinitionBaseNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    int OnCreatedObjectFromFile();
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00E9F1A8
    int IsTranslucent();  // 0x0045FC10 folded into Race_GameTypeBase::OverridePositionsAsSecondary on PC (vtable slot 80)
    // GetSE_RTTI() const;  // 0x0045EE10
    // GetManager() const;  // 0x0045EE20
    // GetManagerListVisible();  // 0x0045EE40
    // GetMetaFileSerialise() const;  // 0x0045EE50
    // SetMetaFileSerialise(unsigned int);  // 0x0045EE60
    static void OnCreateStaticData(SlRenderContext&, void*);  // 0x0045EE70
    static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x0045F110
    LavaShader1DefinitionNode();  // 0x0045F1C0
    ~LavaShader1DefinitionNode();  // 0x0045F2F0
    // ~LavaShader1DefinitionNode();  // 0x0045F330
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0045F460
    int OnCreate();  // 0x0045F950
    void CreateDepthMaterialTask(SlRenderContext&, void*);  // 0x0045F970
    int OnPostLoadResolve();  // 0x0045FA50
    int OnScheduledForDeletion();  // 0x0045FB30
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x0045FB80
    void OnCreateTask(SlRenderContext&, void*);  // 0x0045FC20
    void SetColourShader(SlRenderContext&);  // 0x0045FDE0
    void UnSetColourShader(SlRenderContext&);  // 0x0045FEB0

    unsigned int m_uiRocks; // +0x80
    unsigned int m_uiGradient; // +0x84
    unsigned int m_uiNormal; // +0x88
    unsigned int m_uiFlowMap; // +0x8C
    float m_flowSpeed; // +0x90
    float m_normalScaleX; // +0x94
    float m_normalScaleY; // +0x98
    float m_velocityScale; // +0x9C
    SlResPtr<SlMaterial2 > m_pMaterial; // +0xA0
    char m_unknownA4[0x4];
    float m_fogMul; // +0xA8
    char m_unknownAC[0x4];
    float m_specularParams[4]; // +0xB0
    float m_colourMul[4]; // +0xC0
    float m_trailParams[4]; // +0xD0
    SePtr<SeDefinitionTextureNode > m_pRocks; // +0xE0
    SePtr<SeDefinitionTextureNode > m_pGradient; // +0xE8
    SePtr<SeDefinitionTextureNode > m_pNormal; // +0xF0
    SePtr<SeDefinitionTextureNode > m_pFlowMap; // +0xF8
    WaterShaderTextureName m_unknown100; // +0x100
    WaterShaderTextureName m_unknown120; // +0x120
    WaterShaderTextureName m_unknown140; // +0x140
    WaterShaderTextureName m_unknown160; // +0x160
};
