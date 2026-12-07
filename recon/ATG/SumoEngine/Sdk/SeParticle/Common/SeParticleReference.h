#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include <new>
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

class SeInstanceNode;
class SlRenderContext;

class SeSceneManagerTask : public SlSceneEntity
{
public:
    virtual ~SeSceneManagerTask(); // 0x00526160
    virtual int Id() const override; // 0x00516420
    virtual int Is(unsigned int) override; // 0x00516450
    virtual void Process(SlRenderContext&, unsigned int, unsigned int, unsigned int); // 0x005164C0

    SeSceneManagerTask() {}
    // a new scene manager task (0xE0 bytes from the scene allocator) handed back counted
    static SlSceneRef<SeSceneManagerTask > Create()  // 0x00531190
    {
        void* const memory = g_SlSceneAllocator.m_pAllocLow(0xE0, 0x10);
        return SlSceneRef<SeSceneManagerTask >(new (memory) SeSceneManagerTask());
    }
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    SeWeakPtr<SeInstanceNode > m_pNode; // +0xD0
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SeInstanceParticleReferenceNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~SeInstanceParticleReferenceNode();
    void UpdateEntity(SlRenderContext &, const SlSimdMath::SlMatrix4 *matrix);
    void OnUpdateTask(SlRenderContext &, void *data);
    int GetSystemLayer() const;
    int GetLayer() const;
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA5B58
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    int OnCreate();  // 0x00687920 folded with ScreenSplashSgNode::OnCreate on PC (vtable slot 8)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00515D20
    // GetSystemLayer() const;  // 0x005164F0
    SeInstanceParticleReferenceNode();  // 0x005165C0
    // GetSE_RTTI() const;  // 0x00516610
    // GetManager() const;  // 0x00516620
    // GetManagerListVisible();  // 0x00516640
    // GetMetaFileSerialise() const;  // 0x00516650
    // SetMetaFileSerialise(unsigned int);  // 0x00516660
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00516670
    // UpdateEntity(SlRenderContext&, SlSimdMath::SlMatrix4 const*);  // 0x00516740
    // GetLayer() const;  // 0x005167B0
    SlSceneRef<SlSceneObject > GetSlSceneObject();  // 0x005168E0
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x00516D10
    // OnUpdateTask(SlRenderContext&, void*);  // 0x00516DF0
    void OnDelete();  // 0x00516E70
    int OnCreateObjects();  // 0x00517430
    void OnAddedToGraph();  // 0x005175A0
    void OnRemovedFromGraph();  // 0x005175C0
    void OnUpdate();  // 0x005175E0
    void OnUpdatedWorldMatrix();  // 0x00517620
    void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int);  // 0x00517AC0

    SlSceneRef<SeSceneManagerTask > m_sceneTask; // +0x160
    unsigned int m_flags; // +0x164
    unsigned int m_unknown168; // +0x168
    unsigned int m_layerBits; // +0x16C
    SlSimdMath::SlMatrix4 m_relativeToSystem; // +0x170
    SlSimdMath::SlVector4 m_colourAdd; // +0x1B0
    SlSimdMath::SlVector4 m_colourMul; // +0x1C0
};

#include "SlSceneManager/Common/SlSceneRtti.h"

class SlSceneSortList;

class SeParticleReferenceSceneTask : public SeSceneManagerTask
{
public:
    virtual int Id() const override; // 0x00516540
    virtual int Is(unsigned int) override; // 0x00516570
    virtual void GatherRenderables(SlRenderContext&, unsigned int, unsigned int, SlSceneSortList*) override; // 0x00519FC0

    static SlSceneRef<SeParticleReferenceSceneTask > Create();  // 0x00516F10
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
};
