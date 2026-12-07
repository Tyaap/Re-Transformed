#pragma once
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeWorkspaceEnd : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005791D0
    virtual int OnCreatedObjectFromFile() override; // 0x00579190
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x004034E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004034E0
    virtual SeManagerBase * GetManager() const override; // 0x004034F0
    virtual int GetManagerListVisible() override; // 0x00403510
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403520
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403530

    static SE_RTTI m_SE_RTTI;  // 0x00EB0658
};
