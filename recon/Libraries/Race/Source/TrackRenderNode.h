#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeEntity.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class TrackRenderDefinitionNode : public SeDefinitionEntityNode
{
public:
    virtual ~TrackRenderDefinitionNode(); // 0x0069DC40
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0069DBE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0069DBE0
    virtual SeManagerBase * GetManager() const override; // 0x0069DC20
    virtual int GetManagerListVisible() override; // 0x0069DBF0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0069DC00
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0069DC10
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0069DFC0

    static SE_RTTI m_SE_RTTI;  // 0x00E9E5C8

    TrackRenderDefinitionNode();  // 0x0069DBC0
};

class SeManagerBase;

class TrackRenderInstanceNode : public SeInstanceEntityNode
{
public:
    virtual ~TrackRenderInstanceNode(); // 0x0069DD00
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x00665DB0
    virtual void OnUpdate() override; // 0x0075B850
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0069DC80
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0069DC80
    virtual SeManagerBase * GetManager() const override; // 0x0069DCC0
    virtual int GetManagerListVisible() override; // 0x0069DC90
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0069DCA0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0069DCB0

    static SE_RTTI m_SE_RTTI;  // 0x00EB4690

    TrackRenderInstanceNode();  // 0x0069DCE0
};
