#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeParticle/Common/SeParticleManagerLists.h"
#include "SeCore/Common/SeTArray.h"
#include "SeWindowCallbackEntries.h"
#include "SeWindowDisplaySetup.h"
#include "list"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeWindowNodeCreationParams.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlSceneTask.h"
#include "SlSceneManager/Common/SlSceneForwardRenderAllTask.h"
#include "SlCore/Common/SlColourf.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeWindowNodePlatform.h"
#include "SeWindowRect.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlSceneManager/Common/SlScenePSSMMaskTask.h"
#include "SlSceneManager/Common/SlSceneCopyRenderTargetTask.h"
#include "SlSceneManager/Common/SlSceneGBufferTask.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlSceneManager/Common/SlSceneFogTask.h"
#include "SlSceneManager/Common/SlSceneSSAOFogTask.h"
#include "SlSceneManager/Common/SlSceneUnlitModelsTask.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlModel/Common/SlCamera.h"
#include "SeWindowRenderSettings.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

enum SlSceneSize : unsigned int;  // not in the original
class SlMaterial2;
class SlVertexDeclaration;

void SlRenderer_GetQuadResources(SlResPtr<SlVertexDeclaration>& declaration, SlResPtr<SlMaterial2>& material);  // 0x0054DC00
float SeWindowManager_GetDefaultAspect();  // 0x0053F320

// Uncapped frame rate (not in the original game): jumps drawn at once, never blended across (Plan A section 6).
// SnapTree: 'root' and every node under it (a racer's models, driver and effects) jumped this tick.
// SnapCameraNode: every window showing 'camera' cuts this tick.
class SeGraphNode;
class SeInstanceCameraNode;
void SeWindowManager_SnapTree(SeGraphNode* root);
// Not in the original: the game's per display frame hook (main thread), called at the end of the frame's
// interpolation with the frame's time past the last 60 Hz tick (negative when behind it); 0 for none
extern void (*g_SeWindowManager_GameFrame)(float offset);
void SeWindowManager_SnapCameraNode(const SeInstanceCameraNode* camera);
// Not in the original: the camera's change in this tick is a move, blended however far it goes (a fast zoom: over 10 m
// in a tick is otherwise taken for a cut)
void SeWindowManager_CameraMoves(const SeInstanceCameraNode* camera);
// Not in the original: the camera of a window as this display frame draws it (the blend the frame's interpolation sent:
// its world, view, projection and view-projection, built as SeInstanceCameraNode::BuildCameraMatrices builds them),
// for markers placed over what is drawn; false when the frame sent the window none (its camera is drawn as the tick
// left it). Main thread, after the frame's interpolation.
namespace SlSimdMath { class SlMatrix4; }
class SeWindowNode;
bool SeWindowManager_FrameCamera(const SeWindowNode* window, SlSimdMath::SlMatrix4& world, SlSimdMath::SlMatrix4& view,
	SlSimdMath::SlMatrix4& projection, SlSimdMath::SlMatrix4& viewProjection);

extern float g_MouseRangeY;  // 0x00B063D0  1000.0 (the virtual screen height)
extern float g_MouseRangeX;  // 0x00B063CC  1000.0

class SE_RTTI;
class SeAttribute;
class SeInstanceSceneNode;
class SeMenu;
class SeMessageBase;
class SlSceneManager;
class SlTexture;

class SeWindowManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x0053FB80
	SeManagerBase* GetManager() const;  // 0x0053FB90
	int GetManagerListVisible();  // 0x0053FBB0
	unsigned int GetMetaFileSerialise() const;  // 0x0053FBC0
	void SetMetaFileSerialise(unsigned int);  // 0x0053FBD0
	~SeWindowManager();
	static SePtr<SeWindowNode> ms_pDefaultWindow;  // 0x00BC40E8
	static SePtr<SeWindowNode> GetDefaultWindow();  // 0x00401C70 inline (SeRender/Common/SeWindowManager.inl)
	static SePtr<SeWindowNode> m_pSelectedWindow;  // 0x00BC40F0
	static SlResPtr<SlMaterial2> m_pMaterial;  // 0x00BC4114
	static SlResPtr<SlVertexDeclaration> m_pVertexDeclaration;  // 0x00BC4118
	static SlResPtr<SlVertexDeclaration> m_pVertexDeclaration_PTC;  // 0x00BC411C
	SE_RTTI* GetSE_RTTIPtr() const;
	static SeWindowNode* ms_pActiveWindow;  // 0x00BC40D4
	static SeWindowManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A4
	static SE_RTTI m_SE_RTTI;  // 0x00EB35E0
	static unsigned int* ms_pCombinedItemVisData;  // 0x00BC40E0
	static unsigned int ms_combinedItemVisWords;  // not in the original: the words it was allocated with
	static SlSceneManager* ms_pSceneManager;  // 0x00BC40DC
	static std::list<SePtr<SeWindowNode> >* ms_pActiveRenderWindows;  // 0x00BC40D0
	static std::list<SePtr<SeWindowNode> >* ms_pActiveRenderTaskWindows;  // 0x00BC40CC
	static unsigned int m_bPreClearBackBuffer;  // 0x00BC40D8
	void OnRendererFlush(int);  // 0x0053F020
	static void SetPreRenderClearBackBuffer(unsigned int);  // 0x0053F280
	int OnOpen();  // 0x0053F3C0
	void OnClose();  // 0x0053F740
	void RemoveWindowCallback(SlRenderContext&, int, SeBaseClass*);  // 0x0053F780
	void AddWindowCallback(SlRenderContext&, int, SeBaseClass*);  // 0x0053F840
	SeWindowManager();  // 0x0053FAB0
	int OnCreateObjects();  // 0x0053FD00
	void OnDeleteObjects();  // 0x0053FE90
	void OnRender();  // 0x0053FEB0
	static void UpdateCombinedItemVisData();  // 0x00540000
	void OnLevelUnloaded();  // 0x005402E0
	void OnUpdate();  // 0x005403A0
	static int AddActiveWindowHead(SePtr<SeWindowNode>);  // 0x00540850
	static int AddActiveWindow(SePtr<SeWindowNode>);  // 0x00540920
	void RemoveScene(SePtr<SeInstanceSceneNode>);  // 0x00540BF0
	void OnMessage(SeMessageBase*);  // 0x00540D60
	static int RemoveActiveWindow(SePtr<SeWindowNode>);  // 0x00540E60
	void OnPostManagersInitialised();  // 0x00542040
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0054C250
	static void SetPreRenderClearBackBuffer_Task(SlRenderContext&, void*);  // 0x00558F40
	static void AddActiveWindowHead_Task(SlRenderContext&, void*);  // 0x00558FB0
	static void AddActiveWindow_Task(SlRenderContext&, void*);  // 0x005590E0
	static void RemoveActiveWindow_Task(SlRenderContext&, void*);  // 0x00559200
	void DestroyActiveWindows_Task(SlRenderContext&, void*);  // 0x0055DDA0
	void CreateObjects_Task(SlRenderContext&, void*);  // 0x0055E030
	void RenderTaskRenderDisplayLists(SlRenderContext&, void*);  // 0x005610B0

	SlResPtr<SlTexture> m_pFrameTarget; // +0xD0
	SlResPtr<SlTexture> m_pFrameTarget2; // +0xD4
	SeNodeRefArray m_managerLists[2]; // +0xD8
	Se_TPointerArray<SeBaseClass> m_callbackObjects[2]; // +0xF8
	SeWindowCallbackEntries m_callbackEntries[2]; // +0x128
	SeWindowDisplaySetup m_displaySetup; // +0x168
};

class SeDefinitionTextureNode;
class SeManagerBase;
class SeWindowLetterboxWindowTask;
class SlSceneDeferredGIShadingTask;
class SlSceneTaskList;
class SlSceneTonalBloomColourGradingTask;
namespace SlSimdMath { class SlVector4; }

class SeWindowNode : public SeInstanceNode
{
public:
	virtual ~SeWindowNode(); // 0x00542000
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0054C270
	virtual int OnScheduledForDeletion() override; // 0x005401D0
	virtual void OnDelete() override; // 0x00540A10
	virtual void OnRender() override; // 0x0053F2E0
	virtual void OnUpdate() override; // 0x00540630
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x00541280
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00541280
	virtual SeManagerBase* GetManager() const; // 0x00541290
	virtual int GetManagerListVisible(); // 0x005412B0
	virtual unsigned int GetMetaFileSerialise() const; // 0x005412C0
	virtual void SetMetaFileSerialise(unsigned int); // 0x005412D0
	virtual void AddChildHead(const SePtr<SeGraphNode>&) override; // 0x0053F060
	virtual void AddChildTail(const SePtr<SeGraphNode>&) override; // 0x005409E0
	virtual void OnDeactivateRender() override; // 0x00652930
	virtual void OnRenderDisplayList(SlRenderContext&, void*); // 0x005614A0

	static SeWindowNode* Create(const SeWindowNodeCreationParams& params);  // 0x00541AB0
	SlResPtr<SlTexture> GetTargetTexture(SlRenderContext&) const;  // 0x005319B0
	SlSceneSize GetSceneSize(SlRenderContext&, const SlResPtr<SlTexture>&, unsigned int&, unsigned int&) const;  // not in the original
	SlSceneRef<SlSceneTask> GetLastTask() const;  // 0x004616B0
	int AddBaseRenderTaskAfter(SlRenderContext&, const SlSceneRef<SlSceneTask>&, const SlSceneRef<SlSceneTask>&);  // 0x0053F090
	void RemoveBaseRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F0C0
	void OnUpdateCameraTask(SlRenderContext&, void*);  // 0x00558F50
	int AddDeferredRenderTaskBefore(SlRenderContext&, const SlSceneRef<SlSceneTask>&, const SlSceneRef<SlSceneTask>&);  // 0x0053F0E0
	int AddDeferredRenderTaskAfter(SlRenderContext&, const SlSceneRef<SlSceneTask>&, const SlSceneRef<SlSceneTask>&);  // 0x0053F110
	void RemoveDeferredRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F140
	void AddUserRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F160
	void RemoveUserRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F180
	SlSceneRef<SlSceneDeferredGIShadingTask> GetDeferredGiTask() const;
	void ToMouseRange(float* x, float* y) const;  // 0x0053F2A0
	SlResPtr<SlTexture> GetDepthTexture(SlRenderContext&) const;  // 0x00531BA0
	void DeleteRenderTasks(SlRenderContext& context);  // 0x0055A660
	void SetDeferredTaskTargets(SlRenderContext& context, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>);  // 0x0055F010
	void DeleteDeferredRenderTasks(SlRenderContext& context);  // 0x00559C70
	static SE_RTTI m_SE_RTTI;  // 0x00EB7610
	void OnDeactivateTaskList(SlRenderContext&, void*);  // 0x0079C370 (folded empty body)

	SlSceneRef<SlSceneTonalBloomColourGradingTask> GetToneMappingTask() const;  // 0x0052D640
	void SetRenderTargetFaceOrSlice(unsigned int, unsigned int);  // 0x0053F070
	void SetRenderTarget(unsigned int, SePtr<SeDefinitionTextureNode>);  // 0x0053F970
	void SetCamera(SePtr<SeInstanceCameraNode>);  // 0x0053FA40
	int HasScene(SePtr<SeInstanceSceneNode>);  // 0x00540140
	void UpdateRenderThreadCamera(SePtr<SeInstanceCameraNode>);  // 0x005404E0
	void AddScene(SePtr<SeInstanceSceneNode>);  // 0x00540730
	SeWindowNode();  // 0x00540F10
	void RemoveDOFTaskInternal();  // 0x00559B60
	static void RemoveDOFTaskWrapper(SlRenderContext&, void*);  // 0x0055AA00
	void AddDOFTaskInternal(SlRenderContext&);  // 0x0055AA10
	void OnDeleteWindowTask(SlRenderContext&, void*);  // 0x0055ACD0
	void CreateDeferredRenderTasks(SlRenderContext&);  // 0x0055AF90
	void CreateForwardRenderTasks(SlRenderContext&);  // 0x0055CA50
	void RemoveDOFTask();  // 0x0055D780
	static void AddDOFTaskWrapper(SlRenderContext&, void*);  // 0x0055D7A0
	void UpdateTargets_Task(SlRenderContext&, void*);  // 0x0055D7B0
	void AddDOFTask();  // 0x0055DD80
	void UpdatePvsVolume(SlRenderContext&, const SlSimdMath::SlVector4&);  // 0x0055E460
	void ReleaseDeferredTaskTargets(SlRenderContext&);  // 0x0055ED50
	void UpdateDeferredRenderTasks(SlRenderContext&);  // 0x0055F490
	void UpdateForwardRenderTasks(SlRenderContext&);  // 0x00560010
	void UpdateRenderTasks(SlRenderContext&, void*);  // 0x00560660
	void End2DScene(SlRenderContext&);  // 0x00561AD0
	void Begin2DScene(SlRenderContext&);  // 0x00561AF0
	void SetUseSceneManagerTasks(SlRenderContext&, void*);  // 0x006A8840

	// Not in the original: the main and render threads both change the flags while the window is drawn, and a plain
	// change (a one-bit field's too) writes the whole word back, undoing one the other thread made meanwhile. Changes
	// after the window is made go through this: the bits set and cleared in one step.
	enum WindowFlag
	{
		WindowFlag_ClearColourRGBA = 1u << 0,
		WindowFlag_RenderTaskShadowMaps = 1u << 16,
		WindowFlag_UseSceneManagerTasks = 1u << 19,
		WindowFlag_NoPresent = 1u << 21,
		WindowFlag_Flip3DWinding = 1u << 22,
		WindowFlag_HasDOF = 1u << 23,
		WindowFlag_Hidden = 1u << 24,
	};
	void ModifyWindowFlags(unsigned int set, unsigned int clear);
	void SetWindowFlag(WindowFlag flag, bool on) { ModifyWindowFlags(on ? flag : 0, on ? 0 : flag); }

	// the word (registered whole as "m_uiSeWindowNodeFlags") and its bits (each registered by name as a one-bit field)
	// The flags as masks where they go to the render target's clear flags (kClear_Depth / kClear_Stencil) together.
	enum
	{
		kWindowFlag_ClearDepth = 0x2,
		kWindowFlag_ClearStencil = 0x4,
		kWindowFlags_ClearDepthStencil = kWindowFlag_ClearDepth | kWindowFlag_ClearStencil
	};

	union
	{
		unsigned int m_flags; // +0x80
		struct
		{
			unsigned int m_bClearColourRGBA : 1;
			unsigned int m_bClearDepth : 1;
			unsigned int m_bClearStencil : 1;
			unsigned int m_bEnableRenderDebug : 1;  // guessed: the creation params' m_enableRenderDebug
			unsigned int : 5;
			unsigned int m_bUserTasks : 1;  // guessed
			unsigned int : 1;
			unsigned int m_bUnknownBit11 : 1;  // the creation params' m_unknown5C
			unsigned int m_bAutoAspectCamera : 1;
			unsigned int m_bRenderDeferred : 1;
			unsigned int m_bRenderTaskDeferred : 1;
			unsigned int m_bRenderTaskForward : 1;
			unsigned int m_bRenderTaskShadowMaps : 1;
			unsigned int m_bRenderTaskPostProcessing : 1;
			unsigned int m_bForceRenderWireFrame : 1;
			unsigned int m_bUseSceneManagerTasks : 1;  // guessed: SetUseSceneManagerTasks's bit
			unsigned int m_bRenderUnkeyedPrims : 1;  // guessed: the 3D runtime prims of no window drawn, with the render debug bit
			unsigned int m_bNoPresent : 1;  // guessed: the display list ends before BeginScene
			unsigned int m_bFlip3DWindingEnabled : 1;
			unsigned int m_bHasDOF : 1;  // guessed
			unsigned int m_bHidden : 1;  // guessed: OnRender / OnRenderDisplayList skip the window
			unsigned int : 7;
		};
	};
	float m_aspectScale; // +0x84
	SeWindowRect m_rect; // +0x88
	char m_unknown98[0x8];
	SlColourfRGBA m_backgroundColour; // +0xA0
	SePtr<SeInstanceCameraNode> m_pCamera; // +0xB0
	const SeSceneGraphCache_v25::SceneList* m_pRenderScenes; // +0xB8
	SeSceneGraphCache_v25::SceneList m_scenes; // +0xBC
	Se_TPointerArray<SeNodeBase> m_nodeArrays[2]; // +0xC8
	SeSceneGraphCache_v25::RenderCache m_renderCache; // +0xF8
	SlSimdMath::SlMatrix4 m_viewMatrix; // +0x100
	float m_cameraAspect; // +0x140
	float m_cameraFovY; // +0x144
	float m_cameraNear; // +0x148
	float m_cameraFar; // +0x14C
	int m_cameraProjection; // +0x150
	char m_unknown154[0xC];
	SePtr<SeDefinitionTextureNode> m_renderTargets[10]; // +0x160
	SlResPtr<SlTexture> m_targets[10]; // +0x1B0
	unsigned int m_renderTargetFaces[10]; // +0x1D8
	SeWindowNode_Platform m_platform; // +0x200
	unsigned int m_platform0C; // +0x20C
	unsigned int m_renderMask; // +0x210
	int m_pvsVolume; // +0x214
	int m_usePvs; // +0x218
	SlSceneRef<SlSceneCamera> m_camera; // +0x21C
	SlSceneRef<SlSceneCamera> m_shadowCamera; // +0x220
	SlSceneRef<SlSceneCamera> m_screenCamera; // +0x224
	SlSceneRef<SlSceneCamera> m_sceneCamera; // +0x228
	SlResPtr<SlCamera> m_slCamera; // +0x22C
	SlSceneTaskList* m_pBaseTaskList; // +0x230
	SlSceneRef<SlSceneForwardRenderAllTask> m_lastTask; // +0x234
	SlSceneRef<SlSceneCopyRenderTargetTask> m_copyTargetTask; // +0x238
	SlSceneRef<SlSceneTask> m_flareBeforeTask; // +0x23C
	SlSceneRef<SlSceneTonalBloomColourGradingTask> m_toneMappingTask; // +0x240
	SlSceneRef<SlSceneTask> m_task244; // +0x244
	SlSceneTaskList* m_pTaskList; // +0x248
	SlSceneRef<SlSceneGBufferTask> m_gBufferTask; // +0x24C
	SlSceneRef<SlSceneDeferredShadingTask> m_deferredShadingTask; // +0x250
	SlSceneRef<SlSceneDeferredGIShadingTask> m_deferredGiTask; // +0x254
	SlSceneRef<SlSceneTask> m_screenLastTask; // +0x258
	SlSceneRef<SlSceneTask> m_screenFlareBeforeTask; // +0x25C
	SlSceneRef<SlSceneTonalBloomColourGradingTask> m_screenToneMappingTask; // +0x260
	SlSceneRef<SlScenePSSMTask> m_pssmTask; // +0x264
	SlSceneRef<SlScenePSSMMaskTask> m_pssmMaskTask; // +0x268
	SlSceneRef<SlSceneCopyRenderTargetTask> m_copyToColourTask; // +0x26C  Guessed: the name.
	SlSceneRef<SlSceneCopyRenderTargetTask> m_colourToCopyTask; // +0x270  Guessed: the name.
	SlSceneRef<SlSceneFogTask> m_fogTask; // +0x274
	SlSceneRef<SlSceneSSAOFogTask> m_ssaoFogTask; // +0x278
	SlSceneRef<SlSceneSSAOTask> m_ssaoTask; // +0x27C
	SlSceneRef<SlSceneTask> m_dofTask; // +0x280
	SlSceneRef<SlSceneUnlitModelsTask> m_unlitModelsTask; // +0x284
	SlSceneRef<SlSceneTask> m_task288; // +0x288
	SlSceneTaskList* m_pUserTaskList; // +0x28C
	SlResPtr<SlTexture> m_texture290; // +0x290
	SeWindowRenderSettings m_settings; // +0x294
	SeWindowLetterboxWindowTask* m_pLetterbox; // +0x2B8
};
