#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class WaterShader2DefinitionNode : public ShaderDefinitionBaseNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    int OnCreatedObjectFromFile();
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EB86C0
    void UnSetColourShader(SlRenderContext&);  // 0x0045B2D0 folded into WaterShader2DefinitionNode::UnSetDepthShader on PC (vtable slots 77 and 79 both point there)
    // GetSE_RTTI() const;  // 0x00459C80
    // GetManager() const;  // 0x00459C90
    // GetManagerListVisible();  // 0x00459CB0
    // GetMetaFileSerialise() const;  // 0x00459CE0
    // SetMetaFileSerialise(unsigned int);  // 0x00459CF0
    static void OnCreateStaticData(SlRenderContext&, void*);  // 0x00459D00
    static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x0045A070
    WaterShader2DefinitionNode();  // 0x0045A120 [const]
    ~WaterShader2DefinitionNode();  // 0x0045A2B0
    // ~WaterShader2DefinitionNode();  // 0x0045A2F0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0045A420
    int OnCreate();  // 0x0045AAC0
    void CreateDepthMaterialTask(SlRenderContext&, void*);  // 0x0045AAE0
    int OnPostLoadResolve();  // 0x0045ABC0
    int OnScheduledForDeletion();  // 0x0045ACA0
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x0045ACF0
    void OnCreateTask(SlRenderContext&, void*);  // 0x0045AD80
    void SetColourShader(SlRenderContext&);  // 0x0045AFC0
    void SetDepthShader(SlRenderContext&);  // 0x0045B2B0
    void UnSetDepthShader(SlRenderContext&);  // 0x0045B2D0

    SlSimdMath::SlVector4 m_shallowColour; // +0x80
    SlSimdMath::SlVector4 m_deepColour; // +0x90
    SlSimdMath::SlVector4 m_foamColour; // +0xA0
    SlSimdMath::SlVector4 m_fresnel; // +0xB0
    SlSimdMath::SlVector4 m_refraction; // +0xC0
    SlSimdMath::SlVector4 m_normalUVScale; // +0xD0
    SlSimdMath::SlVector4 m_normalUVSpeed; // +0xE0
    SlSimdMath::SlVector4 m_foamUVScale; // +0xF0
    SlSimdMath::SlVector4 m_foamUVSpeed; // +0x100
    SlSimdMath::SlVector4 m_normalZScale; // +0x110
    unsigned int m_uiFoamMap; // +0x120
    unsigned int m_uiCubeEnv; // +0x124
    unsigned int m_uiNormal; // +0x128
    unsigned int m_uiFoam; // +0x12C
    SlResPtr<SlMaterial2 > m_pMaterial; // +0x130
    unsigned int m_unknown134[3]; // +0x134
    SePtr<SeDefinitionTextureNode > m_pFoamMap; // +0x140
    SePtr<SeDefinitionTextureNode > m_pCubeEnv; // +0x148
    SePtr<SeDefinitionTextureNode > m_pNormal; // +0x150
    SePtr<SeDefinitionTextureNode > m_pFoam; // +0x158
    WaterShaderTextureName m_unknown160; // +0x160
    WaterShaderTextureName m_unknown180; // +0x180
    WaterShaderTextureName m_unknown1A0; // +0x1A0
    WaterShaderTextureName m_unknown1C0; // +0x1C0
};
