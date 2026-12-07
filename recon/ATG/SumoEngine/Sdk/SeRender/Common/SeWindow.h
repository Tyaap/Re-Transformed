#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoEngine/Sdk/SeParticle/Common/SeParticleManagerLists.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeRender/Common/SeWindowCallbackEntries.h"
#include "SeRender/Common/SeWindowDisplaySetup.h"
#include "list"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlSceneTask.h"
#include "SlSceneManager/Common/SlSceneForwardRenderAllTask.h"
#include "SlCore/Common/SlColourf.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeRender/Common/SeWindowNodePlatform.h"
#include "SeRender/Common/SeWindowRect.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlSceneManager/Common/SlScenePSSMMaskTask.h"
#include "SlSceneManager/Common/SlSceneCopyRenderTargetTask.h"
#include "SlSceneManager/Common/SlSceneGBufferTask.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlSceneManager/Common/SlSceneFogTask.h"
#include "SlSceneManager/Common/SlSceneSSAOFogTask.h"
#include "SlSceneManager/Common/SlSceneUnlitModelsTask.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlModel/Common/SlCamera.h"
#include "SeRender/Common/SeWindowRenderSettings.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SlMaterial2;
class SlVertexDeclaration;

void SlRenderer_GetQuadResources(SlResPtr<SlVertexDeclaration>& declaration, SlResPtr<SlMaterial2>& material);  // 0x0054DC00
float SeWindowManager_GetDefaultAspect();  // 0x0053F320

extern float g_MouseRangeY;                                                 // 0x00B063D0  1000.0 (the virtual screen height)
extern float g_MouseRangeX;                                                  // 0x00B063CC  1000.0

class SE_RTTI;
class SeAttribute;
class SeInstanceSceneNode;
class SeMenu;
class SeMessageBase;
class SlSceneManager;
class SlTexture;

// Base class given by hand (docs/Overrides.csv).
class SeWindowManager : public SeManagerBase
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    ~SeWindowManager();
    static SePtr<SeWindowNode> ms_pDefaultWindow;  // 0x00BC40E8
    static SePtr<SeWindowNode> GetDefaultWindow();  // 0x00401C70 inline (SeRender/Common/SeWindowManager.inl)
    static SePtr<SeWindowNode> m_pSelectedWindow;  // 0x00BC40F0
    static SlResPtr<SlMaterial2> m_pMaterial;  // 0x00BC4114
    static SlResPtr<SlVertexDeclaration> m_pVertexDeclaration;  // 0x00BC4118
    static SlResPtr<SlVertexDeclaration> m_pVertexDeclaration_PTC;  // 0x00BC411C
    SE_RTTI *GetSE_RTTIPtr() const;
    static SeWindowNode *ms_pActiveWindow;  // 0x00BC40D4
    static SeWindowManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A4
    static SE_RTTI m_SE_RTTI;  // 0x00EB35E0
    static unsigned int *ms_pCombinedItemVisData;  // 0x00BC40E0
    static SlSceneManager *ms_pSceneManager;  // 0x00BC40DC
    static ::std::list<SePtr<SeWindowNode> > *ms_pActiveRenderWindows;  // 0x00BC40D0
    static ::std::list<SePtr<SeWindowNode> > *ms_pActiveRenderTaskWindows;  // 0x00BC40CC
    static unsigned int m_bPreClearBackBuffer;  // 0x00BC40D8
    // GetDefaultWindow();  // 0x00401C70
    void OnRendererFlush(int);  // 0x0053F020
    static void SetPreRenderClearBackBuffer(unsigned int);  // 0x0053F280
    int OnOpen();  // 0x0053F3C0 [callers2]
    void OnClose();  // 0x0053F740
    void RemoveWindowCallback(SlRenderContext&, int, SeBaseClass*);  // 0x0053F780
    void AddWindowCallback(SlRenderContext&, int, SeBaseClass*);  // 0x0053F840
    SeWindowManager();  // 0x0053FAB0 [file-fp]
    // GetSE_RTTI() const;  // 0x0053FB80
    // GetManager() const;  // 0x0053FB90
    // GetManagerListVisible();  // 0x0053FBB0
    // GetMetaFileSerialise() const;  // 0x0053FBC0
    // SetMetaFileSerialise(unsigned int);  // 0x0053FBD0
    // ~SeWindowManager();  // 0x0053FBE0
    int OnCreateObjects();  // 0x0053FD00
    void OnDeleteObjects();  // 0x0053FE90
    void OnRender();  // 0x0053FEB0
    static void UpdateCombinedItemVisData();  // 0x00540000
    // ~SeWindowManager();  // 0x005402A0
    void OnLevelUnloaded();  // 0x005402E0
    void OnUpdate();  // 0x005403A0
    static int AddActiveWindowHead(SePtr<SeWindowNode >);  // 0x00540850
    static int AddActiveWindow(SePtr<SeWindowNode >);  // 0x00540920
    void RemoveScene(SePtr<SeInstanceSceneNode >);  // 0x00540BF0
    void OnMessage(SeMessageBase*);  // 0x00540D60
    static int RemoveActiveWindow(SePtr<SeWindowNode >);  // 0x00540E60 [callgraph2]
    void OnPostManagersInitialised();  // 0x00542040
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0054C250
    static void SetPreRenderClearBackBuffer_Task(SlRenderContext&, void*);  // 0x00558F40
    static void AddActiveWindowHead_Task(SlRenderContext&, void*);  // 0x00558FB0
    static void AddActiveWindow_Task(SlRenderContext&, void*);  // 0x005590E0
    static void RemoveActiveWindow_Task(SlRenderContext&, void*);  // 0x00559200
    void DestroyActiveWindows_Task(SlRenderContext&, void*);  // 0x0055DDA0
    void CreateObjects_Task(SlRenderContext&, void*);  // 0x0055E030
    void RenderTaskRenderDisplayLists(SlRenderContext&, void*);  // 0x005610B0

    SlResPtr<SlTexture > m_pFrameTarget; // +0xD0
    SlResPtr<SlTexture > m_pFrameTarget2; // +0xD4
    SeNodeRefArray m_managerLists[2]; // +0xD8
    Se_TPointerArray<SeBaseClass > m_callbackObjects[2]; // +0xF8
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
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00541280
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00541280
    virtual SeManagerBase *GetManager() const; // 0x00541290
    virtual int GetManagerListVisible(); // 0x005412B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005412C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005412D0
    virtual void AddChildHead(const SePtr<SeGraphNode >&) override; // 0x0053F060
    virtual void AddChildTail(const SePtr<SeGraphNode >&) override; // 0x005409E0
    virtual void OnDeactivateRender() override; // 0x00652930
    virtual void OnRenderDisplayList(SlRenderContext&, void*); // 0x005614A0

    static SeWindowNode *Create(const SeWindowNodeCreationParams &params);
    SlResPtr<SlTexture> GetTargetTexture(SlRenderContext &) const;
    SlSceneRef<SlSceneTask> GetLastTask() const;
    int AddBaseRenderTaskAfter(SlRenderContext &, const SlSceneRef<SlSceneTask> &, const SlSceneRef<SlSceneTask> &);
    void RemoveBaseRenderTask(SlRenderContext &, const SlSceneRef<SlSceneTask> &);
    void OnUpdateCameraTask(SlRenderContext &, void *);
    int AddDeferredRenderTaskBefore(SlRenderContext &, const SlSceneRef<SlSceneTask> &, const SlSceneRef<SlSceneTask> &);
    int AddDeferredRenderTaskAfter(SlRenderContext &, const SlSceneRef<SlSceneTask> &, const SlSceneRef<SlSceneTask> &);
    void RemoveDeferredRenderTask(SlRenderContext &, const SlSceneRef<SlSceneTask> &);
    void AddUserRenderTask(SlRenderContext &, const SlSceneRef<SlSceneTask> &);
    void RemoveUserRenderTask(SlRenderContext &, const SlSceneRef<SlSceneTask> &);
    SlSceneRef<SlSceneDeferredGIShadingTask> GetDeferredGiTask() const;
    void ToMouseRange(float *x, float *y) const;  // 0x0053F2A0
    SlResPtr<SlTexture> GetDepthTexture(SlRenderContext &) const;
    void DeleteRenderTasks(SlRenderContext &context);
    void SetDeferredTaskTargets(SlRenderContext &context, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >, SlResPtr<SlTexture >);
    void DeleteDeferredRenderTasks(SlRenderContext &context);
    static SE_RTTI m_SE_RTTI;  // 0x00EB7610
    void OnDeactivateTaskList(SlRenderContext &, void *);  // 0x0079C370 (folded empty body)

    // GetLastTask() const;  // 0x004616B0
    SlSceneRef<SlSceneTonalBloomColourGradingTask> GetToneMappingTask() const;  // 0x0052D640
    // GetTargetTexture(SlRenderContext&) const;  // 0x005319B0
    // GetDepthTexture(SlRenderContext&) const;  // 0x00531BA0
    void SetRenderTargetFaceOrSlice(unsigned int, unsigned int);  // 0x0053F070
    // AddBaseRenderTaskAfter(SlRenderContext&, const SlSceneRef<SlSceneTask>&, const SlSceneRef<SlSceneTask>&);  // 0x0053F090
    // RemoveBaseRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F0C0
    // AddDeferredRenderTaskBefore(SlRenderContext&, const SlSceneRef<SlSceneTask>&, const SlSceneRef<SlSceneTask>&);  // 0x0053F0E0
    // AddDeferredRenderTaskAfter(SlRenderContext&, const SlSceneRef<SlSceneTask>&, const SlSceneRef<SlSceneTask>&);  // 0x0053F110
    // RemoveDeferredRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F140
    // AddUserRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F160
    // RemoveUserRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>&);  // 0x0053F180
    // ToMouseRange(float*, float*) const;  // 0x0053F2A0
    void SetRenderTarget(unsigned int, SePtr<SeDefinitionTextureNode >);  // 0x0053F970
    void SetCamera(SePtr<SeInstanceCameraNode >);  // 0x0053FA40
    int HasScene(SePtr<SeInstanceSceneNode >);  // 0x00540140
    void UpdateRenderThreadCamera(SePtr<SeInstanceCameraNode >);  // 0x005404E0
    void AddScene(SePtr<SeInstanceSceneNode >);  // 0x00540730
    SeWindowNode();  // 0x00540F10
    // ~SeWindowNode();  // 0x005412E0
    // Create(const SeWindowNodeCreationParams&);  // 0x00541AB0
    // OnUpdateCameraTask(SlRenderContext&, void*);  // 0x00558F50
    void RemoveDOFTaskInternal();  // 0x00559B60
    // DeleteDeferredRenderTasks(SlRenderContext&);  // 0x00559C70
    // DeleteRenderTasks(SlRenderContext&);  // 0x0055A660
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
    void ReleaseDeferredTaskTargets(SlRenderContext&);  // 0x0055ED50 [scored]
    // SetDeferredTaskTargets(SlRenderContext&, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>, SlResPtr<SlTexture>);  // 0x0055F010
    void UpdateDeferredRenderTasks(SlRenderContext&);  // 0x0055F490 [callers2]
    void UpdateForwardRenderTasks(SlRenderContext&);  // 0x00560010 [fp-callees]
    void UpdateRenderTasks(SlRenderContext&, void*);  // 0x00560660
    void End2DScene(SlRenderContext&);  // 0x00561AD0 [scored]
    void Begin2DScene(SlRenderContext&);  // 0x00561AF0 [scored]
    void Set3DRenderingTask(SlRenderContext&, void*);  // 0x006A8840

    // the word (registered whole as "m_uiSeWindowNodeFlags") and its bits (each registered by name as a one-bit field)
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
            unsigned int m_bRender3D : 1;  // guessed: Set3DRenderingTask's bit
            unsigned int m_bUnknownBit20 : 1;  // the creation params' m_unknown64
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
    SePtr<SeInstanceCameraNode > m_pCamera; // +0xB0
    const SeSceneGraphCache_v25::SceneList * m_pRenderScenes; // +0xB8
    SeSceneGraphCache_v25::SceneList m_scenes; // +0xBC
    Se_TPointerArray<SeNodeBase > m_nodeArrays[2]; // +0xC8
    SeSceneGraphCache_v25::RenderCache m_renderCache; // +0xF8
    SlSimdMath::SlMatrix4 m_viewMatrix; // +0x100
    float m_cameraAspect; // +0x140
    float m_cameraFovY; // +0x144
    float m_cameraNear; // +0x148
    float m_cameraFar; // +0x14C
    int m_cameraProjection; // +0x150
    char m_unknown154[0xC];
    SePtr<SeDefinitionTextureNode> m_renderTargets[10]; // +0x160
    SlResPtr<SlTexture > m_targets[10]; // +0x1B0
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
    SlResPtr<SlCamera > m_slCamera; // +0x22C
    SlSceneTaskList * m_pBaseTaskList; // +0x230
    SlSceneRef<SlSceneForwardRenderAllTask> m_lastTask; // +0x234
    SlSceneRef<SlSceneCopyRenderTargetTask> m_copyTargetTask; // +0x238
    SlSceneRef<SlSceneTask> m_flareBeforeTask; // +0x23C
    SlSceneRef<SlSceneTonalBloomColourGradingTask> m_toneMappingTask; // +0x240
    SlSceneRef<SlSceneTask> m_task244; // +0x244
    SlSceneTaskList * m_pTaskList; // +0x248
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
    SlSceneTaskList * m_pUserTaskList; // +0x28C
    SlResPtr<SlTexture > m_texture290; // +0x290
    SeWindowRenderSettings m_settings; // +0x294
    SeWindowLetterboxWindowTask * m_pLetterbox; // +0x2B8
};
