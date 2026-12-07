#pragma once
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeProjectEnd : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0057A920
    virtual int OnCreatedObjectFromFile() override; // 0x0057A900
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403480
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403480
    virtual SeManagerBase * GetManager() const override; // 0x00403490
    virtual int GetManagerListVisible() override; // 0x004034B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004034C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004034D0

    static SE_RTTI m_SE_RTTI;  // 0x00E9FB28
};
