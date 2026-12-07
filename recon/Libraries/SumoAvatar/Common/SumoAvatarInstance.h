#pragma once
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlCore/Common/SlColourf.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/SumoAvatar/PcDx9/SumoAvatarInstance_Platform.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SlSceneManager/Common/SlSceneEntity.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;
class SlSceneObject;
class SumoAvatarSceneManagerTask;

class SumoAvatarInstance : public SeInstanceTransformNode
{
public:
    virtual ~SumoAvatarInstance(); // 0x0044C6A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044CD80
    virtual int OnCreate() override; // 0x0044C790
    virtual int OnCreateObjects() override; // 0x0044C800
    virtual int OnScheduledForDeletion() override; // 0x0044CC90
    virtual void OnUpdate() override; // 0x0044C990
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044C550
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044C550
    virtual SeManagerBase * GetManager() const override; // 0x0044C560
    virtual int GetManagerListVisible() override; // 0x0044C580
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044C590
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044C5A0
    virtual void OnRemovedFromGraph() override; // 0x0044C9A0
    virtual void OnAddedToGraph() override; // 0x0044C9C0
    virtual SlSceneRef<SlSceneObject > GetSlSceneObject() override; // 0x0044C5B0
    virtual void OnUpdatedWorldMatrix() override; // 0x0044C9E0
    virtual void OnSceneManagerAvatar_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int, unsigned int); // 0x00431BA0

    static SE_RTTI m_SE_RTTI;  // 0x00EBB3E0

    SumoAvatarInstance();  // 0x0044C610
    // ~SumoAvatarInstance();  // 0x0044C6E0
    void DeleteTask(SlRenderContext&, void*);  // 0x0044CA00
    void OnUpdatedWorldMatrixTask(SlRenderContext&, void*);  // 0x0044CAB0
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x0044CB10
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x0044CBE0

    SePtr<SeNodeBase> m_node; // +0x160
    SlSceneRef<SumoAvatarSceneManagerTask> m_task; // +0x168
    SlColourf<0, 1, 2, 3> m_colour; // +0x16C
    int m_hidden; // +0x17C
    unsigned int m_renderFlags; // +0x180
    int m_frameCounter; // +0x184
    SumoAvatarInstance_Platform m_platform; // +0x188
};

class SlRenderContext;

class SumoAvatarSceneManagerTask : public SlSceneEntity
{
public:
    virtual ~SumoAvatarSceneManagerTask(); // 0x0044C4B0
    virtual int Id() const override; // 0x0044C370
    virtual int Is(unsigned int) override; // 0x0044C3A0
    virtual void Process(SlRenderContext&, unsigned int, unsigned int, unsigned int); // 0x0044C5E0
    virtual int NeedsProcess() const { return 1; } // 0x0052CCC0

    SumoAvatarSceneManagerTask() {}
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    SeWeakPtr<SumoAvatarInstance > m_pAvatar; // +0xD0
};
