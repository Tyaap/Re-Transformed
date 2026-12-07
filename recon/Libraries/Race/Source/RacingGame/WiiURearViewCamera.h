#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"

class JumboMapHUD;
class RearViewCamSTCB;
class SE_RTTI;
class SeAttribute;
class SeDefinitionMaterialNode;
class SeDefinitionTextureNode;
class SeInstanceCameraNode;
class SeManagerBase;
class SeMenu;

class WiiURearViewCamera : public SeInstanceNode
{
public:
    virtual ~WiiURearViewCamera(); // 0x0069CEE0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x0069CF20
    virtual int OnScheduledForDeletion() override; // 0x0069D3F0
    virtual void OnDelete() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x0069CBC0
    virtual int OnCreatedObjectFromFile() override; // 0x00685830
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0069C9A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0069C9A0
    virtual SeManagerBase * GetManager() const override; // 0x0069C9E0
    virtual int GetManagerListVisible() override; // 0x0069C9B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0069C9C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0069C9D0

    void SetJumboMapHUD(SePtr<JumboMapHUD >);
    void Disable();
    SePtr<SeDefinitionMaterialNode > GetMaterial() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EBBD68
    static SePtr<SeWindowNode> ms_pDRCWindow;  // 0x00BC8CD4

    void EnsureWindowIsDisabled();  // 0x0069C5C0
    // GetMaterial() const;  // 0x0069C680
    WiiURearViewCamera();  // 0x0069C920
    // SetJumboMapHUD(SePtr<JumboMapHUD>);  // 0x0069CA00
    // ~WiiURearViewCamera();  // 0x0069CA70
    // Disable();  // 0x0069CB50

    SePtr<SeInstanceCameraNode > m_camera; // +0x80
    SePtr<JumboMapHUD > m_jumboMapHUD; // +0x88
    RearViewCamSTCB * m_pRenderCallback; // +0x90
    SePtr<SeDefinitionMaterialNode > m_material; // +0x94
    SePtr<SeDefinitionTextureNode > m_texture; // +0x9C
    unsigned char m_windowOn; // +0xA4
};

class CCallbackObject;

class RearViewCamSTCB : public CSumoToolCallbackClass
{
public:
    virtual bool RenderObject(unsigned int, const CCallbackObject*, const PosData*) override; // 0x0069C6B0

    WiiURearViewCamera * m_pCamera; // +0x18
};
