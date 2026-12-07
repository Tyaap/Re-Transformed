#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeToneMappingRefDefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052E500
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403B90
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403B90
    virtual SeManagerBase * GetManager() const override; // 0x00403BA0
    virtual int GetManagerListVisible() override; // 0x00403BC0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403BD0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403BE0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052E420

    static SE_RTTI m_SE_RTTI;  // 0x00EBE108
};
