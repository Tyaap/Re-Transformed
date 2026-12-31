#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlMaterialBinding;

class SlMaterial2;
class SlPrimitive;
class SlRenderContext;
class SlSceneLight;
class SlSceneManager;
class SlVertexDeclaration;

class SlSceneDeferredShadingTask : public SlSceneTask
{
public:
	void SetTargets(SlRenderContext&, SlSceneManager*, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063BF30
	int Id() const;  // 0x00639070
	void CreatePosOnlyVertexDeclaration(SlRenderContext& context, SlResPtr<SlVertexDeclaration>& declaration);  // 0x0063A840
	void CreateSpherePrim(SlRenderContext& context, const SlResPtr<SlVertexDeclaration>& declaration);  // 0x0063A930
	void CreateConePrim(SlRenderContext& context, const SlResPtr<SlVertexDeclaration>& declaration);  // 0x0063AE20
	void Init(SlRenderContext&, SlSceneManager*, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&,
		const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&, const SlResPtr<SlTexture>&);  // 0x0063B360
	void SetLightConstants(SlRenderContext& context, const SlSceneLight* light, const SlSimdMath::SlMatrix4& local, const SlResPtr<SlMaterial2>& material);  // 0x00638AB0
	void RenderPointLight(SlRenderContext& context, SlSceneManager* scene, const SlSceneLight* light);  // 0x006393D0
	void RenderSpotLight(SlRenderContext& context, SlSceneManager* scene, const SlSceneLight* light);  // 0x00639790
	void RenderLights(SlRenderContext& context, SlSceneManager* scene);  // 0x0063A690
	void RenderDirectionalLights(SlRenderContext& context, SlSceneManager* scene);  // 0x00639D80
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	SlSceneDeferredShadingTask();  // 0x00638FC0
	int Is(unsigned int id);  // 0x006390A0
	void OnRefCount0();  // 0x00639230
	void ReleaseRenderTargetsForResize();  // 0x00639BF0
	void Process(SlRenderContext& context, SlSceneManager* scene);  // 0x0063B2A0

	SlResPtr<SlMaterial2> m_directional; // +0x108
	SlResPtr<SlMaterial2> m_point; // +0x10C
	SlResPtr<SlMaterial2> m_spot; // +0x110
	SlResPtr<SlPrimitive> m_sphere; // +0x114
	SlResPtr<SlPrimitive> m_cone; // +0x118
};

SlResPtr<SlMaterialBinding> SlMaterialBinding_Create();  // 0x004A04D0
