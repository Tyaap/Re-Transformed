#pragma once
#include "SePostFx/Common/SePostFxDataParameters.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeToneMappingInstanceNode : public SeInstanceNode
{
public:
    virtual ~SeToneMappingInstanceNode(); // 0x004038E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052CFE0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x004035A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004035A0
    virtual SeManagerBase * GetManager() const override; // 0x004035B0
    virtual int GetManagerListVisible() override; // 0x004035D0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004035E0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004035F0

    SeToneMappingInstanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00E9ECE8

    BloomWithToneMapParameters m_params; // +0x80
};
