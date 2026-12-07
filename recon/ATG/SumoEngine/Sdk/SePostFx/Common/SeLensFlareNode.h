#pragma once
#include "SePostFx/Common/SlLensFlareState.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionTextureNode;
class SeInstanceNode;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeDefinitionLensFlareNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    int OnPostLoadResolve();
    virtual SePtr<SeInstanceNode> Instance(const char *, SeInstanceNode *, unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA45F8
    virtual ~SeDefinitionLensFlareNode() {}
    int OnCreatedObjectFromFile();  // 0x0052FBC0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0052FC20
    SeDefinitionLensFlareNode();  // 0x00531230
    // GetSE_RTTI() const;  // 0x005312B0
    // GetManager() const;  // 0x005312C0
    // GetManagerListVisible();  // 0x005312E0
    // GetMetaFileSerialise() const;  // 0x005312F0
    // SetMetaFileSerialise(unsigned int);  // 0x00531300
    int OnScheduledForDeletion();  // 0x00531310
    // Instance(const char*, SeInstanceNode*, unsigned int);  // 0x00531860
    void MarkInstancesDirty();  // 0x00531940
    // OnPostLoadResolve();  // 0x00531FB0

    SlLensFlareState m_state; // +0xD0
    SlStringT<char> m_textureName; // +0x600
    SePtr<SeDefinitionTextureNode> m_texture; // +0x620
    unsigned int m_textureHash; // +0x628
    unsigned int m_occluderMaxPixels; // +0x62C
    int m_lastVisibleSamples; // +0x630
    float m_occluderSize; // +0x634
    char m_unknown638[0x58]; // up to the class size 0x690
};

#include "SePostFx/Common/SlLensFlareClasses.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SeManagerBase;

// Base class given by hand (docs/Overrides.csv).
class SeInstanceLensFlareNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void MarkDirty();
    void ReleaseSceneTask(SlRenderContext &, void *);
    void Attach_Task(SlRenderContext &, void *);
    void UpdateMatrix_Task(SlRenderContext &, void *);
    void RemoveWindow_Task(SlRenderContext &, void *);
    void OnAddedToGraph();
    void OnUpdatedWorldMatrix();  // 0x00533630 (vtable slot 76)
    int OnCreate();
    void RefreshTask_Task(SlRenderContext &, void *);
    void CreateTask_Task(SlRenderContext &, void *);
    int OnScheduledForDeletion();
    void OnUpdate();
    void TestOcclusion(SlRenderContext &, const SlSimdMath::SlMatrix4 &);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EBB180
    virtual ~SeInstanceLensFlareNode() {}
    void OnRender();  // 0x00536010 (vtable slot 18)
    void OnDeSerialised();  // 0x00530DB0 (vtable slot 43)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2)
    int OnCreatedObjectFromFile();  // 0x0052FBD0
    void OnDeactivateRender();  // 0x00530B90
    void OnActivateRender();  // 0x00530BA0
    int OnPostLoadResolve();  // 0x00530BB0
    // OnDeSerialised();  // 0x00530DB0
    SeInstanceLensFlareNode();  // 0x00531340
    // GetSE_RTTI() const;  // 0x005313B0
    // GetManager() const;  // 0x005313C0
    // GetManagerListVisible();  // 0x005313E0
    // GetMetaFileSerialise() const;  // 0x005313F0
    // SetMetaFileSerialise(unsigned int);  // 0x00531400
    // UpdateMatrix_Task(SlRenderContext&, void*);  // 0x005323C0
    void Detach_Task(SlRenderContext&, void*);  // 0x00532490
    void OnRemovedFromGraph();  // 0x005325F0
    // OnUpdatedWorldMatrix();  // 0x00533630
    // TestOcclusion(SlRenderContext&, const SlSimdMath::SlMatrix4&);  // 0x00533840
    void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int);  // 0x00534120
    // OnRender();  // 0x00536010
    void OnDelete();  // 0x00536180

    SeWeakPtr<SlLensFlareData > m_pFlareData; // +0x160
    SlSceneRef<SeSceneManagerTask> m_sceneTask; // +0x168
    union { unsigned int m_flareFlags; unsigned short m_flareFlagsLow; SlLensFlareBits m_flareBits; }; // +0x16C
};
