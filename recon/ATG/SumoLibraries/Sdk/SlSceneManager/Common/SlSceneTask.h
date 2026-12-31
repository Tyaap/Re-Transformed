#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlSceneRef.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlSceneCamera.h"
#include "SlSceneViewState.h"
#include "SlSceneRtti.h"
#include "SlSceneSphereTreeCallback.h"

class SlCullSphere;
class SlRenderContext;
class SlSceneEntity;
class SlSceneManager;
class SlSceneSortList;

// base SlSceneSphereTreeCallback
class SlSceneTask : public SlSceneRtti, public SlSceneSphereTreeCallback
{
public:
	virtual void VisibilityCallback(SlRenderContext& context, const SlSimdMath::SlMatrix4&, SlCullSphere*, SlSceneEntity* entity, SlSceneViewState state);
	int Is(unsigned int id);  // 0x004616F0
	int Id() const;  // 0x006362F0
	virtual void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x00636090
	virtual void Process2(SlRenderContext&, SlSceneManager*) {}
	virtual void ThreadProcess(SlRenderContext&, SlSceneSortList*, unsigned int) {}
	SlSceneRef<SlSceneCamera> GetSceneCamera() const;  // 0x00461630
	void SetSceneCamera(const SlSceneRef<SlSceneCamera>& camera);  // 0x00461650
	void SetColourTexture(unsigned int index, const SlResPtr<SlTexture>& texture);  // 0x004DC360
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }

	~SlSceneTask();  // 0x006361F0
	SlSceneTask();  // 0x00636320

	SlRenderTarget m_renderTarget; // +0xC
	SlViewport m_viewport; // +0x6C
	SlRenderTargetClear m_clear; // +0x84
	SlRenderState m_renderState; // +0xA0
	SlSceneRef<SlSceneCamera> m_sceneCamera; // +0xD0
	unsigned int m_renderMode; // +0xD4
	unsigned int m_modelMask; // +0xD8
	unsigned int m_gatherFlags; // +0xDC
	SlSceneManager* m_pSceneManager; // +0xE0
	int m_enabled; // +0xE4
	SlStringT<char> m_name; // +0xE8
};
