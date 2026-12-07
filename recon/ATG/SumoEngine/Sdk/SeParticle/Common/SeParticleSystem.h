#pragma once
// The classes of  and the data it defines for other files.
#include "SlParticle/Common/SlInterlockedS32.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeParticle/Common/SeParticleSystemDrawInfo.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeParticle/Common/SeParticleVertex.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SeParticle/Common/SeParticleReference.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionParticleStyleNode;
class SeManagerBase;
class SeMenu;
class SeParticleStyleRenderParams;
class SeSceneManagerTask;
class SlInstanceParticleSystem;
class SlParticleContainer;
class SlParticleStyle;
class SlPrimitive;
class SlSceneObject;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SeInstanceParticleSystemNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void SubmitDraw(SlRenderContext &, SlResPtr<SlPrimitive> &, SlMaterial2 *, SeParticleSystemDrawInfo *);
    int SetRenderVertexData(SlRenderContext &, SlResPtr<SlPrimitive> &, SlParticleContainer *, SeParticleStyleRenderParams *, SeParticleSystemDrawInfo *);
    SeParticleSystemDrawInfo *GetDrawInfo(SlRenderContext &, unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EAE778
    // GetDrawInfo(SlRenderContext&, unsigned int);  // 0x005168C0
    int OnCreatedObjectFromFile();  // 0x00524460
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00524820
    void OnUpdate();  // 0x00524ED0
    void OnEndUpdate();  // 0x00524F40
    void OnActivateUpdate();  // 0x00524FA0
    void OnDeactivateUpdate();  // 0x00524FC0
    void OnDeactivateRender();  // 0x00524FE0
    void OnActivateRender();  // 0x00525000
    int OnReset();  // 0x00525020
    SeOnGameResult OnGameStart(unsigned int);  // 0x00525050
    void SetRenderStateBlend(unsigned int, SlRenderState&);  // 0x00525070
    void SyncSystemFlags();  // 0x00525170
    void TickContainers();  // 0x005251B0
    void CreateSystemInstance();  // 0x005253B0
    int OnPostLoadResolve();  // 0x005253F0
    void SetAABB(SlRenderContext&, SeSceneManagerTask*, const SlAABB_MinMax&, SlSimdMath::SlMatrix4*);  // 0x00525480
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x005259A0
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00525A60
    SeOnGameResult OnGameStop(unsigned int);  // 0x00525B10
    void SetMaterialConstants(SlRenderContext&, SeWindowNode*, SlParticleStyle*, SeParticleStyleRenderParams*, SlMaterial2*, unsigned int, const SeInstanceParticleSystemNode*, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x00525B60
    void OnScheduledForDeletion_Task(SlRenderContext&, void*);  // 0x005260C0
    SeInstanceParticleSystemNode();  // 0x00526200
    // GetSE_RTTI() const;  // 0x00526270
    // GetManager() const;  // 0x00526280
    // GetManagerListVisible();  // 0x005262A0
    // GetMetaFileSerialise() const;  // 0x005262B0
    // SetMetaFileSerialise(unsigned int);  // 0x005262C0
    void OnTrigger();  // 0x005262D0
    SlSceneRef<SlSceneObject > GetSlSceneObject();  // 0x005262E0
    ~SeInstanceParticleSystemNode();  // 0x00526310
    int OnCreate();  // 0x00526420
    void OnUpdateForSceneManagerTask(SlRenderContext&, void*);  // 0x00526490
    void OnDelete();  // 0x005264F0
    int OnCreateObjects();  // 0x005269B0
    void OnAddedToGraph();  // 0x00526B20
    void OnRemovedFromGraph();  // 0x00526B40
    void SetupParticleDrawInfo(SlRenderContext&, SeWindowNode*, SeParticleSystemDrawInfo*, SeParticleStyleRenderParams*);  // 0x00526B60
    // SubmitDraw(SlRenderContext&, SlResPtr<SlPrimitive>&, SlMaterial2*, SeParticleSystemDrawInfo*);  // 0x00526DD0
    int OnScheduledForDeletion();  // 0x00527020 [fp-callees]
    void OnRender();  // 0x00527260
    void OnUpdatedWorldMatrix();  // 0x00527480
    // SetRenderVertexData(SlRenderContext&, SlResPtr<SlPrimitive>&, SlParticleContainer*, SeParticleStyleRenderParams*, SeParticleSystemDrawInfo*);  // 0x00527570
    void DrawBillboards(SlRenderContext&, SlParticleContainer*, unsigned int, SeParticleSystemDrawInfo*);  // 0x00527FD0
    void RenderSystem();  // 0x00528160
    void OnStyleVertexDeclChanged(SeDefinitionParticleStyleNode*);  // 0x00528180
    void Draw(SlRenderContext&, unsigned int);  // 0x005282A0
    void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int);  // 0x005284E0
    void OnRenderingComplete(SlRenderContext&);  // 0x00528570

    SeWeakPtr<SlInstanceParticleSystem > m_pSystem; // +0x160
    SlSceneRef<SeSceneManagerTask > m_sceneTask; // +0x168
    unsigned int m_layer; // +0x16C
    SlSimdMath::SlVector4 m_colourAdd; // +0x170
    SlSimdMath::SlVector4 m_colourMul; // +0x180
    SeParticleDrawInfoArray m_drawInfos; // +0x190
};

class SlRenderContext;
class SlSceneSortList;

// Base class given by hand (docs/Overrides.csv).
class SeParticleSystemSceneTask : public SeSceneManagerTask
{
public:
    static SlSceneRef<SeParticleSystemSceneTask > Create();
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void GatherRenderables(SlRenderContext&, unsigned int, unsigned int, SlSceneSortList*);  // 0x00519EE0
    int Id() const;  // 0x005252E0
    int Is(unsigned int);  // 0x00525310
    // Create();  // 0x005265D0
};
