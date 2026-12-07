#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeColourGradingDefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00536C30
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403600
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403600
    virtual SeManagerBase * GetManager() const override; // 0x00403610
    virtual int GetManagerListVisible() override; // 0x00403630
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403640
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403650
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00536B50

    static SE_RTTI m_SE_RTTI;  // 0x00EBA0E0
};
