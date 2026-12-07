#pragma once
#include "SeRender/Common/SeShadow_Attributes.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceShadowNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceShadowNode() {} // 0x0054A7A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0054AF90
    virtual int OnCreate() override; // 0x00536700
    virtual void OnRender() override; // 0x0054AEE0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0054A670
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0054A670
    virtual SeManagerBase *GetManager() const; // 0x0054A680
    virtual int GetManagerListVisible(); // 0x0054A6A0
    virtual unsigned int GetMetaFileSerialise() const; // 0x0054A6B0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0054A6C0

    static SE_RTTI m_SE_RTTI;  // 0x00E9B3E0

    SeInstanceShadowNode();  // 0x0054A8C0
    void OnUpdateShadowParams(SlRenderContext&, void*);  // 0x0054A8E0
    void SetBlend(SlRenderContext&, SeInstanceShadowNode*, SeInstanceShadowNode*, float, SeWindowNode*);  // 0x00863FA0

    SeShadowSettings m_settings; // +0x160
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SeManagerBase.h"

class SeShadowManager : public SeManagerBase
{
public:
    virtual ~SeShadowManager() {} // 0x0054A6F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0054AF70
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0054A5A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0054A5A0
    virtual SeManagerBase *GetManager() const; // 0x0054A5B0
    virtual int GetManagerListVisible(); // 0x0054A5D0
    virtual unsigned int GetMetaFileSerialise() const; // 0x0054A5E0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0054A5F0
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnPostManagersInitialised() override; // 0x0054A730
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SeShadowManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A8
    static SE_RTTI m_SE_RTTI;  // 0x00EB3F60

    SeShadowManager();  // 0x0054A6D0

    SlSimdMath::SlMatrix4 m_lightMatrix; // +0xD0
    unsigned int m_lightMatrixDirty; // +0x110
};
