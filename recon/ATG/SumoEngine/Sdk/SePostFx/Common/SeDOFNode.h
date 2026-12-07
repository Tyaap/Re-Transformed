#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDOFDefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052B7D0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403920
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403920
    virtual SeManagerBase * GetManager() const override; // 0x00403930
    virtual int GetManagerListVisible() override; // 0x00403950
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403960
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403970
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052CBE0

    static SE_RTTI m_SE_RTTI;  // 0x00EB1238
};

#include "SePostFx/Common/SeDOFParameters.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;

class SeDOFInstanceNode : public SeInstanceNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052B9E0
    virtual void OnRender() override; // 0x0052C9D0
    virtual int OnPostLoadResolve() override; // 0x0052C830
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403980
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403980
    virtual SeManagerBase * GetManager() const override; // 0x00403990
    virtual int GetManagerListVisible() override; // 0x004039B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004039C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004039D0

    // the depth of field parameters start at their defaults
    SeDOFInstanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EB4DB0

    // SeDOFInstanceNode();  // 0x004039E0
    void OnUpdateForSceneManagerTask(SlRenderContext&, void*);  // 0x0052B7E0

    SeDOFParameters m_parameters; // +0x80
};

class SeDOFTargetDefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052B9D0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403AD0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403AD0
    virtual SeManagerBase * GetManager() const override; // 0x00403AE0
    virtual int GetManagerListVisible() override; // 0x00403B00
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403B10
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403B20
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052C8F0

    static SE_RTTI m_SE_RTTI;  // 0x00EAD478
};

#include "SeSceneGraph/Common/SeTransform.h"

class SeDOFTargetInstanceNode : public SeInstanceTransformNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052C240
    virtual void OnRender() override; // 0x0075B850
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403B30
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403B30
    virtual SeManagerBase * GetManager() const override; // 0x00403B40
    virtual int GetManagerListVisible() override; // 0x00403B60
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403B70
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403B80

    SeDOFTargetInstanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EABCB8

    SeDOFTargetParameters m_parameters; // +0x160
};
