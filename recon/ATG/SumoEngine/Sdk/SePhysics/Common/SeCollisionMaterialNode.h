#pragma once
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeDefinitionCollisionMaterialNode : public SeDefinitionNode
{
public:
    virtual ~SeDefinitionCollisionMaterialNode() {} // 0x00529CA0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00529C10
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00529C40
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00529C40
    virtual SeManagerBase *GetManager() const; // 0x00529C50
    virtual int GetManagerListVisible(); // 0x00529C70
    virtual unsigned int GetMetaFileSerialise() const; // 0x00529C80
    virtual void SetMetaFileSerialise(unsigned int); // 0x00529C90

    static SE_RTTI m_SE_RTTI;  // 0x00EADDF8

    SeDefinitionCollisionMaterialNode();  // 0x00529C20

    unsigned int m_unknown80; // +0x80
};
