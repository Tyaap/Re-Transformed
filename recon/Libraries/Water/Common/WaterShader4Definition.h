#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class WaterShader4DefinitionNode : public ShaderDefinitionBaseNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    int OnCreatedObjectFromFile();
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~WaterShader4DefinitionNode();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA8AD8
    void UnSetColourShader(SlRenderContext&);  // 0x004544B0 folded into WaterShader4DefinitionNode::UnSetDepthShader on PC (vtable 0x00AAA770 slots 77 and 79 both point there)
    // GetSE_RTTI() const;  // 0x00452BE0
    // GetManager() const;  // 0x00452BF0
    // GetManagerListVisible();  // 0x00452C10
    // GetMetaFileSerialise() const;  // 0x00452C20
    // SetMetaFileSerialise(unsigned int);  // 0x00452C30
    static void OnCreateStaticData(SlRenderContext&, void*);  // 0x00452C40
    static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x00453000
    WaterShader4DefinitionNode();  // 0x004530B0
    // ~WaterShader4DefinitionNode();  // 0x00453230
    // ~WaterShader4DefinitionNode();  // 0x00453270
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004533A0
    int OnCreate();  // 0x00453B60
    void CreateDepthMaterialTask(SlRenderContext&, void*);  // 0x00453B80
    int OnPostLoadResolve();  // 0x00453C60
    int OnScheduledForDeletion();  // 0x00453D40
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x00453D90
    void OnCreateTask(SlRenderContext&, void*);  // 0x00453E20
    void SetColourShader(SlRenderContext&);  // 0x00454110
    void SetDepthShader(SlRenderContext&);  // 0x00454490
    void UnSetDepthShader(SlRenderContext&);  // 0x004544B0

    unsigned int m_uiCubeEnv; // +0x80
    unsigned int m_uiDepthFog; // +0x84
    unsigned int m_uiNormal; // +0x88
    unsigned int m_uiFlowMap; // +0x8C
    float m_fFlowSpeed; // +0x90
    float m_fUScaling; // +0x94
    float m_fVScaling; // +0x98
    float m_fNormalUVScale; // +0x9C
    float m_fWhiteWaterUVScale; // +0xA0
    float m_fNormalZScale; // +0xA4
    SlResPtr<SlMaterial2 > m_pMaterial; // +0xA8
    SlSimdMath::SlVector4 m_vWhiteWaterColour; // +0xB0
    SlSimdMath::SlVector4 m_vSparkleColour; // +0xC0
    SlSimdMath::SlVector4 m_vFresnel; // +0xD0
    SlSimdMath::SlVector4 m_vRefraction; // +0xE0
    SlSimdMath::SlVector4 m_vVelocityParams; // +0xF0
    SlSimdMath::SlVector4 m_vWhiteWaterParams; // +0x100
    SlSimdMath::SlVector4 m_vSparkleParams; // +0x110
    SePtr<SeDefinitionTextureNode > m_pCubeEnv; // +0x120
    SePtr<SeDefinitionTextureNode > m_pDepthFog; // +0x128
    SePtr<SeDefinitionTextureNode > m_pNormal; // +0x130
    SePtr<SeDefinitionTextureNode > m_pFlowMap; // +0x138
    WaterShaderTextureName m_unknown140; // +0x140
    WaterShaderTextureName m_unknown160; // +0x160
    WaterShaderTextureName m_unknown180; // +0x180
    WaterShaderTextureName m_unknown1A0; // +0x1A0
};
