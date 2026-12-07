#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class ASNDefinitionScreenFadeNode : public SeDefinitionNode
{
public:
    virtual ~ASNDefinitionScreenFadeNode(); // 0x006598D0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00659830
    virtual int OnScheduledForDeletion() override; // 0x00659910
    virtual void OnDelete() override; // 0x0069E110
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00659890
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00659890
    virtual SeManagerBase * GetManager() const override; // 0x00659930
    virtual int GetManagerListVisible() override; // 0x006598A0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006598B0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006598C0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0065A0A0

    static SE_RTTI m_SE_RTTI;  // 0x00EA8618

    ASNDefinitionScreenFadeNode();  // 0x00659870
};

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class ScreenFadeRenderTask;
class SeManagerBase;
class SlSceneCopyRenderTargetTask;

class ASNInstanceScreenFadeNode : public SeInstanceNode
{
public:
    virtual ~ASNInstanceScreenFadeNode(); // 0x0065A180
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00659850
    virtual int OnCreate() override; // 0x0065ABB0
    virtual int OnScheduledForDeletion() override; // 0x0065A700
    virtual void OnRender() override; // 0x0065A3F0
    virtual void OnUpdate() override; // 0x0065AA30
    virtual int OnReset() override; // 0x0052CCC0
    virtual int OnCreatedObjectFromFile() override; // 0x00659CB0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00659B80
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00659B80
    virtual SeManagerBase * GetManager() const override; // 0x00659BC0
    virtual int GetManagerListVisible() override; // 0x00659B90
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00659BA0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00659BB0

    static SE_RTTI m_SE_RTTI;  // 0x00EB7870

    void SetTasksEnabled(SlRenderContext&, void*);  // 0x00659950
    ASNInstanceScreenFadeNode();  // 0x00659AB0
    // ~ASNInstanceScreenFadeNode();  // 0x00659BE0
    void OnDeleteTask(SlRenderContext&, void*);  // 0x0065A1C0
    void AddFadeTask(SlRenderContext&, void*);  // 0x0065A720
    void CreateTasks(SlRenderContext&, void*);  // 0x0065AAA0

    int m_viewport; // +0x80
    bool m_active; // +0x84
    SlSceneRef<ScreenFadeRenderTask> m_fadeTask; // +0x88
    SlSceneRef<SlSceneCopyRenderTargetTask> m_copyTask; // +0x8C
    unsigned int m_unknown90; // +0x90
    int m_taskHandle; // +0x94
    float m_alpha; // +0x98
};

#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlPrimitive;
class SlRenderContext;
class SlSceneManager;

class ScreenFadeRenderTask : public SlSceneTask
{
public:
    virtual ~ScreenFadeRenderTask(); // 0x0065A6C0
    virtual int Id() const override; // 0x0065A000
    virtual int Is(unsigned int) override; // 0x0065A030
    virtual void Process(SlRenderContext&, SlSceneManager*); // 0x00659D20

    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    void SetFadeValue(SlRenderContext&, void*);  // 0x00659920
    void Draw(SlRenderContext&, ASNInstanceScreenFadeNode*);  // 0x00659990
    ScreenFadeRenderTask();  // 0x00659F60
    void Init(SlRenderContext&, ASNInstanceScreenFadeNode*);  // 0x0065A480
    // ~ScreenFadeRenderTask();  // 0x0065A5E0

    ASNInstanceScreenFadeNode * m_pNode; // +0x108
    SlResPtr<SlPrimitive> m_quad; // +0x10C
    float m_alpha; // +0x110
};
