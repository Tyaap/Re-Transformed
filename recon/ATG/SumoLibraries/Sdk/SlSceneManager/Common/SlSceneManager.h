#pragma once
#include "SlSceneEntity.h"
#include "SlSceneSphereTree.h"
#include "SlSceneSortList.h"
#include "SlResPtr.h"
#include "SlSceneRef.h"
#include "SlSceneManagerInitParams.h"
#include "SlSceneManager/PcDx9/SlSceneManager_Platform.h"

struct SlEngineAllocatorParams;

class SlSceneLight;
class SlVertexDeclaration;

class SlSceneManager
{
public:
	void AddEntity(const SlSceneRef<SlSceneEntity>& entity);  // 0x0062A420
	void RemoveEntity(const SlSceneRef<SlSceneEntity>& entity);  // 0x0062A510
	void AddUnlitEntity(const SlSceneRef<SlSceneEntity>& entity);  // 0x0062A450
	void RemoveUnlitEntity(const SlSceneRef<SlSceneEntity>& entity);  // 0x0062A570
	unsigned int GetLightCount() const;  // 0x004615B0 inline (SlSceneManager/Common/SlSceneManager.inl)
	unsigned int GetType1LightCount() const;  // 0x00637240 inline (SlSceneManager/Common/SlSceneManager.inl)
	void AddLight(const SlSceneRef<SlSceneLight>& light);  // 0x0062A780
	void InitRenderThread(SlRenderContext& context, void* data);
	void SetViewLights(void*, unsigned int type1Count, const SlSceneRef<SlSceneLight>* type1Lights, unsigned int count, const SlSceneRef<SlSceneLight>* lights);  // 0x0062A690
	void Init(const SlSceneManagerInitParams& settings);  // 0x0062AE60
	~SlSceneManager();  // 0x0062AB20
	void RemoveLight(const SlSceneRef<SlSceneLight>& light);  // 0x0062A800
	void CountRender(SlRenderContext&, void*);  // 0x0062A410
	void GatherRenderables(SlRenderContext& context, unsigned int layers, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x0062A490
	void Process(SlRenderContext& context, void* tasks);  // 0x0062A600
	SlSceneManager();  // 0x0062AA50
	void Shutdown(SlRenderContext& context, void*);  // 0x0062AC10
	void Init(SlRenderContext& context, void*);  // 0x0062ACF0
	void Shutdown();  // 0x0062AE40
	bool SetCullMatrix(const SlSimdMath::SlMatrix4* matrix);  // 0x00635EC0

	SlSimdMath::SlMatrix4 m_cullMatrix; // +0x0
	SlSceneSphereTreeFactory* m_pSphereTreeFactory; // +0x40
	unsigned int m_renderCount; // +0x44
	SlResPtr<SlVertexDeclaration> m_vertexDeclaration; // +0x48
	SlSceneSortList* m_pSortList; // +0x4C
	unsigned int m_type1LightCount; // +0x50
	SlSceneRef<SlSceneLight> m_type1Lights[8]; // +0x54
	unsigned int m_lightCount; // +0x74
	SlSceneRef<SlSceneLight> m_lights[8]; // +0x78
	SlSceneEntity** m_pEntities; // +0x98
	unsigned int m_entityCount; // +0x9C
	unsigned int m_entityCapacity; // +0xA0
	unsigned int m_unlitCount; // +0xA4
	SlSceneEntity* m_unlitEntities[16]; // +0xA8
	SlSceneManager_Platform m_platform; // +0xE8
};

void SlRenderer_SetAllocators(const SlEngineAllocatorParams& params);  // 0x00636B50
int SlScene_GetGiState();  // 0x0062A400
extern int g_SlScene_GiState;  // 0x00BC6994

// The default materials' sizes and shaders (SlSceneManager.cpp)
extern unsigned int _downscale_material_cpu_size;  // 0x00B50230
extern unsigned int _downscale_material_gpu_size;  // 0x00B50234
extern unsigned int _scenepostprocess_material_cpu_size;  // 0x00B4AAA0
extern unsigned int _scenepostprocess_material_gpu_size;  // 0x00B4AAA4
extern unsigned int _fxaa_material_cpu_size;  // 0x00B49D90
extern unsigned char _fxaa_material_gpu_ptr[];  // 0x00B4A3A0
extern unsigned int _fxaa_material_gpu_size;  // 0x00B49D94
extern unsigned int _fxaa3_material_cpu_size;  // 0x00B49080
extern unsigned char _fxaa3_material_gpu_ptr[];  // 0x00B49690
extern unsigned int _fxaa3_material_gpu_size;  // 0x00B49084
extern unsigned int _deferreddirectionallight_material_cpu_size;  // 0x00B41370
extern unsigned int _deferreddirectionallight_material_gpu_size;  // 0x00B41374
extern unsigned int _deferredpointlight_material_cpu_size;  // 0x00B3E7E0
extern unsigned int _deferredpointlight_material_gpu_size;  // 0x00B3E7E4
extern unsigned int _deferredspotlight_material_cpu_size;  // 0x00B3BB50
extern unsigned int _deferredspotlight_material_gpu_size;  // 0x00B3BB54
extern unsigned int _ssao_material_cpu_size;  // 0x00B39540
extern unsigned int _ssao_material_gpu_size;  // 0x00B39544
extern unsigned int _lightscattering_material_cpu_size;  // 0x00B37F30
extern unsigned int _lightscattering_material_gpu_size;  // 0x00B37F34
extern unsigned int _tonemap_material_cpu_size;  // 0x00B37620
extern unsigned char _tonemap_material_gpu_ptr[];  // 0x00B37C30
extern unsigned int _tonemap_material_gpu_size;  // 0x00B37624
extern unsigned int _passthrough_material_cpu_size;  // 0x00B36E10
extern unsigned char _passthrough_material_gpu_ptr[];  // 0x00B37420
extern unsigned int _passthrough_material_gpu_size;  // 0x00B36E14
extern unsigned int _sceneshadows_material_cpu_size;  // 0x00B2CD80
extern unsigned int _sceneshadows_material_gpu_size;  // 0x00B2CD84
extern unsigned int _copyrendertarget_material_cpu_size;  // 0x00B2C7F0
extern unsigned int _copyrendertarget_material_gpu_size;  // 0x00B2C7F4
extern unsigned int _gbufferclear_material_cpu_size;  // 0x00B2B8E0
extern unsigned char _gbufferclear_material_gpu_ptr[];  // 0x00B2C5F0
extern unsigned int _gbufferclear_material_gpu_size;  // 0x00B2B8E4
extern unsigned int _gbufferdepthclear_material_cpu_size;  // 0x00B2A9D0
extern unsigned char _gbufferdepthclear_material_gpu_ptr[];  // 0x00B2B6E0
extern unsigned int _gbufferdepthclear_material_gpu_size;  // 0x00B2A9D4
extern unsigned int _fog_material_cpu_size;  // 0x00B28740
extern unsigned int _fog_material_gpu_size;  // 0x00B28744
extern unsigned int _dof_material_cpu_size;  // 0x00B26030
extern unsigned int _dof_material_gpu_size;  // 0x00B26034
extern unsigned int _mrssao_material_cpu_size;  // 0x00B20CA0
extern unsigned int _mrssao_material_gpu_size;  // 0x00B20CA4
extern unsigned int _downscaledepthbuffer_material_cpu_size;  // 0x00B1EE90
extern unsigned int _downscaledepthbuffer_material_gpu_size;  // 0x00B1EE94
extern unsigned int _nofxaa_material_cpu_size;  // 0x00B1E680
extern unsigned char _nofxaa_material_gpu_ptr[];  // 0x00B1EC90
extern unsigned int _nofxaa_material_gpu_size;  // 0x00B1E684
extern unsigned int _mrssaodepth_material_cpu_size;  // 0x00B192F0
extern unsigned int _mrssaodepth_material_gpu_size;  // 0x00B192F4
