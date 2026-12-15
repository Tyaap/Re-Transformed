#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeTexture.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class ScreenPortalDefNode : public SeDefinitionNode
{
public:
	virtual ~ScreenPortalDefNode(); // 0x00687D80
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00688D00
	virtual int OnScheduledForDeletion() override; // 0x00688790
	virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x006877A0
	virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x006899A0
	virtual int OnPostLoadResolve() override; // 0x00689940
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00687C80
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00687C80
	virtual SeManagerBase* GetManager() const override; // 0x00687CC0
	virtual int GetManagerListVisible() override; // 0x00687C90
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00687CA0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00687CB0
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00687DC0

	void FindTextureByHash(unsigned int, unsigned int, SePtr<SeDefinitionTextureNode>&, SlResPtr<SlTexture>&);  // 0x00656580
	static SE_RTTI m_SE_RTTI;  // 0x00EA8158

	void StoreOrRestoreHashes(unsigned int);  // 0x00687640
	ScreenPortalDefNode();  // 0x00687BD0
	void ScheduleForDeleteTask(SlRenderContext&, void*);  // 0x00687EA0
	void UpdateTextureNodeHashes();  // 0x00688670
	void InitialiseTextures(unsigned int);  // 0x006887B0
	void OnGameStopTask(SlRenderContext&, void*);  // 0x006897B0

	SePtr<SeDefinitionTextureNode> m_normalTextureNode; // +0x80
	SlResPtr<SlTexture> m_normalTexture; // +0x88
	unsigned int m_uNormalTextureNodeHash; // +0x8C
	float m_fRefractionScale; // +0x90
	float m_fUVStretch; // +0x94
	float m_fRotationSpeed; // +0x98
	float m_fCentreFadeAlphaMin; // +0x9C
	float m_fCentreFadeAlphaMax; // +0xA0
	float m_fCentreFadeDistMin; // +0xA4
	float m_fCentreFadeDistMax; // +0xA8
	float m_fVerticalFadeAlphaMin; // +0xAC
	float m_fVerticalFadeAlphaMax; // +0xB0
	float m_fVerticalFadeDistMin; // +0xB4
	float m_fVerticalFadeDistMax; // +0xB8
	SlColourf<0, 1, 2, 3> m_tintColour; // +0xBC
};

#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"
#include "ScreenPortalParams.h"

class ScreenPortalSgNode;
class SeWindowNode;
class SlPrimitive;
class SlRenderContext;
class SlSceneManager;
class SlSceneTonalBloomColourGradingTask;
class SlSecondPassTask;

class ScreenPortalRenderTask : public SlSceneTask
{
public:
	virtual ~ScreenPortalRenderTask(); // 0x00688AA0
	virtual int Id() const override; // 0x00688200
	virtual int Is(unsigned int) override; // 0x00688230
	virtual void Process(SlRenderContext&, SlSceneManager*); // 0x00688AE0
	virtual void Process2(SlRenderContext&, SlSceneManager*); // 0x00688BE0

	void Render(SlRenderContext&, const void*);  // 0x006875D0
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }

	ScreenPortalRenderTask();  // 0x00688160
	void Destroy(SlRenderContext&);  // 0x006883C0
	// 0x00655BE0 folded on PC with ScreenSplashRenderTask::Init
	void Init(SlRenderContext&, ScreenPortalSgNode*, const SePtr<SeWindowNode>&);

	ScreenPortalSgNode* m_pOwner; // +0x108
	SePtr<SeWindowNode> m_pNode; // +0x10C
	SlResPtr<SlPrimitive> m_pQuad; // +0x114
	SlSceneRef<SlSecondPassTask> m_pSecondPass; // +0x118
	SlSceneRef<SlSceneTonalBloomColourGradingTask> m_toneMappingTask; // +0x11C
	// Not in the original (render thread, uncapped; on the task, as the node keeps the original's size): the owner's
	// alpha moves on at this rate (a second), so the frame draws it at its time (ScreenPortalSgNode::SetMaterial)
	float m_renderAlphaRate;
	unsigned int m_renderTick; // the update's fast tick (SeTickRate::FrameOffsetSince)
};

// Not in the original: what the update sends the render thread (UpdateEnableTask): the parameters and the alpha's rate
struct ScreenPortalUpdate
{
	ScreenPortalParams m_params;
	float m_alphaRate;
	unsigned int m_tick; // SeTickRate::g_simTick
};

// Not in the original (main thread): the rate (a second) the portal's alpha moves at, set with the alpha (the teleport
// fade, GameEffectsManager::SetScreenPortalValue); kept beside the node, which keeps the original's size
void ScreenPortal_SetAlphaRate(const ScreenPortalSgNode* node, float rate);

#include "ScreenPortalParams.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;

class ScreenPortalSgNode : public SeInstanceNode
{
public:
	virtual ~ScreenPortalSgNode(); // 0x00688010
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
	virtual int OnCreate() override; // 0x00687920
	virtual int OnScheduledForDeletion() override; // 0x006899D0
	virtual void OnUpdate() override; // 0x00688050
	virtual int OnReset() override; // 0x006873D0
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x00687810
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00687810
	virtual SeManagerBase* GetManager() const override; // 0x00687850
	virtual int GetManagerListVisible() override; // 0x00687820
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00687830
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00687840

	void SetMaterial(SlRenderContext&, const void*);  // 0x006874A0
	static SE_RTTI m_SE_RTTI;  // 0x00EBC228
	void DisableTask(SlRenderContext&, void*);

	void UpdateEnableTask(SlRenderContext&, void*);  // 0x00687450
	ScreenPortalSgNode();  // 0x006877D0
	void OnDeleteTask(SlRenderContext&, void*);  // 0x00688900
	void CreateTasks(SlRenderContext&, void*);  // 0x006889A0
	void SetViewPort(unsigned int);  // 0x00689A00

	SlSceneRef<ScreenPortalRenderTask> m_renderTask; // +0x80
	SePtr<SeWindowNode> m_window; // +0x84
	ScreenPortalParams m_params; // +0x8C
	ScreenPortalParams m_renderParams; // +0xA0
};
