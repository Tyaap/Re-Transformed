#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
class SlModel;

class SeDefinitionEntityNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionEntityNode(); // 0x00542E10
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00544CD0
    virtual int OnScheduledForDeletion(); // 0x005429D0
    virtual void OnDelete() override; // 0x0069E110
    virtual int OnCreatedObjectFromFile() override; // 0x00544890
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00542850
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00542850
    virtual SeManagerBase *GetManager() const; // 0x00542860
    virtual int GetManagerListVisible(); // 0x00542880
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00542890
    virtual void SetMetaFileSerialise(unsigned int); // 0x005428A0
    virtual SePtr<SeInstanceNode > Instance(const char *name, SeInstanceNode *parent, unsigned int flags); // 0x00542AB0

    void BindSlModel(SlResPtr<SlModel > model);
    void Cleanup(SlRenderContext &, void *);
    static SE_RTTI m_SE_RTTI;  // 0x00EB2798

    SeDefinitionEntityNode();  // 0x00542830
    void GetMetaFileSerialiseTail();  // 0x00542895
    // ~SeDefinitionEntityNode();  // 0x005428B0 [scored]
    // Cleanup(SlRenderContext&, void*);  // 0x00542940
    // BindSlModel(SlResPtr<SlModel>);  // 0x005429F0

    SlResPtr<SlModel > m_model; // +0xD0
};

#include "SlCore/Common/SlColourf.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneModel.h"

class SeManagerBase;

class SeInstanceEntityNode : public SeInstanceTransformNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00545FE0
    virtual int OnCreateObjects(); // 0x005437D0
    virtual int OnScheduledForDeletion(); // 0x00542B90
    virtual void OnDelete() override; // 0x0044C020
    virtual int OnPostLoadResolve(); // 0x00542670
    virtual int OnCreatedObjectFromFile() override; // 0x00544830
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00542320
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00542320
    virtual SeManagerBase *GetManager() const; // 0x00542330
    virtual int GetManagerListVisible(); // 0x00542350
    virtual unsigned int GetMetaFileSerialise() const; // 0x00542360
    virtual void SetMetaFileSerialise(unsigned int); // 0x00542370
    virtual void OnRemovedFromGraph(); // 0x00543950
    virtual void OnAddedToGraph(); // 0x00544640
    virtual SlSceneRef<SlSceneObject > GetSlSceneObject(); // 0x0045BAE0
    virtual void OnUpdatedWorldMatrix(); // 0x00542F80
    virtual int SetAnimatorPtr(SeGraphNode *animator); // 0x00544750

    void OnSetDebugDynamicLodTask(SlRenderContext&, void*);
    union Flags { unsigned int m_SeInstanceEntityNodeFlagsStorage; struct { unsigned int m_forceForwardRender : 1; unsigned int m_shadowCast : 1; unsigned int m_isHidden : 1; }; };  // the flag word (attribute names: For  Guessed: the name.
    static void SetColourMul(SlRenderContext &, const Se_TPointerArray<SeGraphNode > &, const SlColourfRGBA &, unsigned int);
    static SE_RTTI m_SE_RTTI;  // 0x00E9D9E8

    // ~SeInstanceEntityNode();  // 0x0044AFA0
    SeInstanceEntityNode();  // 0x005422D0
    // OnSetDebugDynamicLodTask(SlRenderContext&, void*);  // 0x00542380
    void SetForceForwardRenderTask(SlRenderContext&, void*);  // 0x005423B0
    void OnCleanupTask(SlRenderContext&, void*);  // 0x005426B0
    void DebugDisableDynamicLods();  // 0x00542BB0 [fp-callers]
    void OnUpdateWorldMatrixTask(SlRenderContext&, void*);  // 0x00542EC0
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00543100
    void OnSetColourTask(SlRenderContext&, void*);  // 0x00543280
    void SetColourMul(const SlColourf<0, 1, 2, 3>&, unsigned int, int);  // 0x00543970
    static void SetColourMul(SePtr<SeGraphNode >&, const SlColourf<0, 1, 2, 3>&, unsigned int, unsigned int);  // 0x00543B80
    // SetColourMul(SlRenderContext&, const Se_TPointerArray<SeGraphNode>&, const SlColourf<0,1,2,3>&, unsigned int) static;  // 0x00543D80
    void SetColourAdd(const SlColourf<0, 1, 2, 3>&, unsigned int, int);  // 0x00543E00
    static void SetColourAdd(SePtr<SeGraphNode >&, const SlColourf<0, 1, 2, 3>&, unsigned int, unsigned int);  // 0x00544010
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x00544210
    void OnAddToSceneManagerTaskNullModel(SlRenderContext&, void*);  // 0x00544710

    SlSceneRef<SlSceneModel > m_pSceneEntity; // +0x160
    char m_unknown164[0x4];
    unsigned int m_unknown168; // +0x168
    unsigned int m_unknown16C; // +0x16C
    Flags m_entityFlags; // +0x170
    int m_sortLayer; // +0x174
    unsigned int m_drawMask; // +0x178
    unsigned int m_unknown17C; // +0x17C
};
