#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeLightData.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeLightData;
class SeMenu;

class SeDefinitionLightNode : public SeDefinitionTransformNode, public SeLightData
{
public:
    virtual ~SeDefinitionLightNode(); // 0x00548B60
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00547AF0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00548A70
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00548A70
    virtual SeManagerBase * GetManager() const override; // 0x00548A80
    virtual int GetManagerListVisible() override; // 0x00548AA0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00548AB0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00548AC0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00549E10

    static SE_RTTI m_SE_RTTI;  // 0x00EB5E50

    SeDefinitionLightNode();  // 0x00548B40
};

#include "SeCore/Common/SeManagerBase.h"

class SeInstanceLightNode;
class SlRenderContext;

// Base class given by hand (docs/Overrides.csv).
class SeLightManager : public SeManagerBase
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void RemoveLight(SlRenderContext &context, SeInstanceLightNode *light);
    void SetSceneLights(SlRenderContext &context, void *window);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EB54D0
    static SeLightManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A380
    int OnOpen();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59)
    void OnDeleteObjects();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62)
    void OnClose();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00547B00
    // RemoveLight(SlRenderContext&, SeInstanceLightNode*);  // 0x00548D30
    SeLightManager();  // 0x00548FC0
    // GetSE_RTTI() const;  // 0x00549040
    // GetManager() const;  // 0x00549050
    // GetManagerListVisible();  // 0x00549070
    // GetMetaFileSerialise() const;  // 0x00549080
    // SetMetaFileSerialise(unsigned int);  // 0x00549090
    // SetSceneLights(SlRenderContext&, void*);  // 0x00549220
    ~SeLightManager();  // 0x00549570

    SePtr<SeInstanceLightNode> m_lights[64]; // +0xD0
    unsigned int m_lightCount; // +0x2D0
    unsigned int m_showRange; // +0x2D4
};

#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlLight.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneLight.h"

class SeManagerBase;

// base SeLightData at +0x160
class SeInstanceLightNode : public SeInstanceTransformNode, public SeLightData
{
public:
    virtual ~SeInstanceLightNode(); // 0x00401C30
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00547C70
    virtual int OnCreateObjects() override; // 0x005490A0
    virtual int OnScheduledForDeletion() override; // 0x0044C030
    virtual void OnDelete() override; // 0x00549690
    virtual int OnCreatedObjectFromFile() override; // 0x00547AD0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00401BD0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00401BD0
    virtual SeManagerBase * GetManager() const override; // 0x00401BE0
    virtual int GetManagerListVisible() override; // 0x00401C00
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00401C10
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00401C20
    virtual void OnRemovedFromGraph() override; // 0x00549610
    virtual void OnAddedToGraph() override; // 0x0054A3A0
    virtual SlSceneRef<SlSceneObject > GetSlSceneObject() override; // 0x00401BA0
    virtual void OnUpdatedWorldMatrix() override; // 0x0054A480

    SeInstanceLightNode() { m_group = 0; }
    static SE_RTTI m_SE_RTTI;  // 0x00EA8D38

    // ~SeInstanceLightNode();  // 0x00401AE0
    void RemoveFromSceneTask(SlRenderContext&, void*);  // 0x00548E10
    void SetLightParams(SlRenderContext&, const SeLightData*);  // 0x00549790
    void AddToSceneTask(SlRenderContext&, void*);  // 0x00549FE0
    void UpdateTask(SlRenderContext&, void*);  // 0x0054A300

    SlSceneRef<SlSceneLight > m_sceneLight; // +0x190
    char m_unknown194[0x4];
    SlResPtr<SlLight > m_library; // +0x198
    unsigned short m_group; // +0x19C
};
