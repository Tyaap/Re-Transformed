#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeToneMappingDefinitionNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052CFD0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403540
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403540
    virtual SeManagerBase * GetManager() const override; // 0x00403550
    virtual int GetManagerListVisible() override; // 0x00403570
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403580
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403590
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052CEF0

    static SE_RTTI m_SE_RTTI;  // 0x00E9AF18
};
