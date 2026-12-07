#pragma once
#include "SlSceneEntity.h"
#include "SlSceneSphereTree.h"
#include "SlSceneSortList.h"
#include "SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManagerSettings.h"
#include "SlSceneManager/PcDx9/SlSceneManager_Platform.h"

struct SlEngineAllocatorParams;

class SlSceneLight;
class SlVertexDeclaration;

class SlSceneManager
{
public:
    void AddEntity(const SlSceneRef<SlSceneEntity > &);
    void RemoveEntity(const SlSceneRef<SlSceneEntity > &);
    void AddUnlitEntity(const SlSceneRef<SlSceneEntity > &);
    void RemoveUnlitEntity(const SlSceneRef<SlSceneEntity > &);
    unsigned int GetLightCount() const;  // 0x004615B0 inline (SlSceneManager/Common/SlSceneManager.inl)
    unsigned int GetType1LightCount() const;  // 0x00637240 inline (SlSceneManager/Common/SlSceneManager.inl)
    void AddLight(const SlSceneRef<SlSceneLight > &);
    void InitRenderThread(SlRenderContext &context, void *data);
    void SetLights(void *, unsigned int, const SlSceneRef<SlSceneLight > *, unsigned int, const SlSceneRef<SlSceneLight > *);
    void Init(const SlSceneManagerSettings &settings);
    ~SlSceneManager();
    void RemoveLight(const SlSceneRef<SlSceneLight > &);
    // GetLightCount() const;  // 0x004615B0
    void CountRender(SlRenderContext&, void*);  // 0x0062A410
    // AddEntity(const SlSceneRef<SlSceneEntity>&);  // 0x0062A420
    // AddUnlitEntity(const SlSceneRef<SlSceneEntity>&);  // 0x0062A450
    void GatherRenderables(SlRenderContext&, unsigned int, unsigned int, unsigned int, SlSceneSortList*);  // 0x0062A490
    // RemoveEntity(const SlSceneRef<SlSceneEntity>&);  // 0x0062A510
    // RemoveUnlitEntity(const SlSceneRef<SlSceneEntity>&);  // 0x0062A570
    void Process(SlRenderContext&, void*);  // 0x0062A600
    // SetLights(void*, unsigned int, const SlSceneRef<SlSceneLight>*, unsigned int, const SlSceneRef<SlSceneLight>*);  // 0x0062A690
    // AddLight(const SlSceneRef<SlSceneLight>&);  // 0x0062A780
    // RemoveLight(const SlSceneRef<SlSceneLight>&);  // 0x0062A800
    SlSceneManager();  // 0x0062AA50
    // ~SlSceneManager();  // 0x0062AB20
    void Shutdown(SlRenderContext&, void*);  // 0x0062AC10
    void Init(SlRenderContext&, void*);  // 0x0062ACF0
    void Shutdown();  // 0x0062AE40
    // Init(SlSceneManagerSettings const &);  // 0x0062AE60
    bool SetCullMatrix(const SlSimdMath::SlMatrix4*);  // 0x00635EC0
    // GetType1LightCount() const;  // 0x00637240

    SlSimdMath::SlMatrix4 m_cullMatrix; // +0x0
    SlSceneSphereTreeFactory * m_pSphereTreeFactory; // +0x40
    unsigned int m_renderCount; // +0x44
    SlResPtr<SlVertexDeclaration> m_vertexDeclaration; // +0x48
    SlSceneSortList * m_pSortList; // +0x4C
    unsigned int m_type1LightCount; // +0x50
    SlSceneRef<SlSceneLight > m_type1Lights[8]; // +0x54
    unsigned int m_lightCount; // +0x74
    SlSceneRef<SlSceneLight > m_lights[8]; // +0x78
    SlSceneEntity ** m_pEntities; // +0x98
    unsigned int m_entityCount; // +0x9C
    unsigned int m_entityCapacity; // +0xA0
    unsigned int m_unlitCount; // +0xA4
    SlSceneEntity * m_unlitEntities[16]; // +0xA8
    SlSceneManager_Platform m_platform; // +0xE8
};

void SlRenderer_SetAllocators(const SlEngineAllocatorParams& params);  // 0x00636B50
int SlScene_GetGiState();                                                // 0x0062A400
extern int g_SlScene_GiState;                                                // 0x00BC6994

// The default materials' sizes and shaders (SlSceneManager.cpp)
extern unsigned int g_SlDefaultMaterial_D5D76330_Size;         // 0x00B50230
extern unsigned int g_SlDefaultMaterial_D5D76330_ShadersSize;  // 0x00B50234
extern unsigned int g_SlDefaultMaterial_15C3785E_Size;         // 0x00B4AAA0
extern unsigned int g_SlDefaultMaterial_15C3785E_ShadersSize;  // 0x00B4AAA4
extern unsigned int g_SlDefaultMaterial_64B8A1D8_Size;         // 0x00B49D90
extern unsigned char g_SlDefaultMaterial_64B8A1D8_Shaders[];   // 0x00B4A3A0
extern unsigned int g_SlDefaultMaterial_64B8A1D8_ShadersSize;  // 0x00B49D94
extern unsigned int g_SlDefaultMaterial_82403B7D_Size;         // 0x00B49080
extern unsigned char g_SlDefaultMaterial_82403B7D_Shaders[];   // 0x00B49690
extern unsigned int g_SlDefaultMaterial_82403B7D_ShadersSize;  // 0x00B49084
extern unsigned int g_SlDefaultMaterial_A7B1581C_Size;         // 0x00B41370
extern unsigned int g_SlDefaultMaterial_A7B1581C_ShadersSize;  // 0x00B41374
extern unsigned int g_SlDefaultMaterial_7A6548FC_Size;         // 0x00B3E7E0
extern unsigned int g_SlDefaultMaterial_7A6548FC_ShadersSize;  // 0x00B3E7E4
extern unsigned int g_SlDefaultMaterial_F5D3E422_Size;         // 0x00B3BB50
extern unsigned int g_SlDefaultMaterial_F5D3E422_ShadersSize;  // 0x00B3BB54
extern unsigned int g_SlDefaultMaterial_ACA826A2_Size;         // 0x00B39540
extern unsigned int g_SlDefaultMaterial_ACA826A2_ShadersSize;  // 0x00B39544
extern unsigned int g_SlDefaultMaterial_54B01685_Size;         // 0x00B37F30
extern unsigned int g_SlDefaultMaterial_54B01685_ShadersSize;  // 0x00B37F34
extern unsigned int g_SlDefaultMaterial_055F6F83_Size;         // 0x00B37620
extern unsigned char g_SlDefaultMaterial_055F6F83_Shaders[];   // 0x00B37C30
extern unsigned int g_SlDefaultMaterial_055F6F83_ShadersSize;  // 0x00B37624
extern unsigned int g_SlDefaultMaterial_1E6107AA_Size;         // 0x00B36E10
extern unsigned char g_SlDefaultMaterial_1E6107AA_Shaders[];   // 0x00B37420
extern unsigned int g_SlDefaultMaterial_1E6107AA_ShadersSize;  // 0x00B36E14
extern unsigned int g_SlDefaultMaterial_2FF83D02_Size;         // 0x00B2CD80
extern unsigned int g_SlDefaultMaterial_2FF83D02_ShadersSize;  // 0x00B2CD84
extern unsigned int g_SlDefaultMaterial_93C136F6_Size;         // 0x00B2C7F0
extern unsigned int g_SlDefaultMaterial_93C136F6_ShadersSize;  // 0x00B2C7F4
extern unsigned int g_SlDefaultMaterial_B3DF9A28_Size;         // 0x00B2B8E0
extern unsigned char g_SlDefaultMaterial_B3DF9A28_Shaders[];   // 0x00B2C5F0
extern unsigned int g_SlDefaultMaterial_B3DF9A28_ShadersSize;  // 0x00B2B8E4
extern unsigned int g_SlDefaultMaterial_B6B50E15_Size;         // 0x00B2A9D0
extern unsigned char g_SlDefaultMaterial_B6B50E15_Shaders[];   // 0x00B2B6E0
extern unsigned int g_SlDefaultMaterial_B6B50E15_ShadersSize;  // 0x00B2A9D4
extern unsigned int g_SlDefaultMaterial_6AF680CD_Size;         // 0x00B28740
extern unsigned int g_SlDefaultMaterial_6AF680CD_ShadersSize;  // 0x00B28744
extern unsigned int g_SlDefaultMaterial_151DF33B_Size;         // 0x00B26030
extern unsigned int g_SlDefaultMaterial_151DF33B_ShadersSize;  // 0x00B26034
extern unsigned int g_SlDefaultMaterial_3717A506_Size;         // 0x00B20CA0
extern unsigned int g_SlDefaultMaterial_3717A506_ShadersSize;  // 0x00B20CA4
extern unsigned int g_SlDefaultMaterial_9750C0DE_Size;         // 0x00B1EE90
extern unsigned int g_SlDefaultMaterial_9750C0DE_ShadersSize;  // 0x00B1EE94
extern unsigned int g_SlDefaultMaterial_7054DDEE_Size;         // 0x00B1E680
extern unsigned char g_SlDefaultMaterial_7054DDEE_Shaders[];   // 0x00B1EC90
extern unsigned int g_SlDefaultMaterial_7054DDEE_ShadersSize;  // 0x00B1E684
extern unsigned int g_SlDefaultMaterial_EB0D0557_Size;         // 0x00B192F0
extern unsigned int g_SlDefaultMaterial_EB0D0557_ShadersSize;  // 0x00B192F4
