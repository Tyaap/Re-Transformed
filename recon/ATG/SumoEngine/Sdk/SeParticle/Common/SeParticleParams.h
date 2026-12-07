#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionParticleParamsNode : public SeDefinitionNode
{
public:
    virtual ~SeDefinitionParticleParamsNode(); // 0x00402760
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402700
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402700
    virtual SeManagerBase * GetManager() const override; // 0x00402710
    virtual int GetManagerListVisible() override; // 0x00402730
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402740
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402750
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00529B20

    static SE_RTTI m_SE_RTTI;  // 0x00EBC6E8
};
