#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionSceneNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionSceneNode() {} // 0x00567F80
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00567E70
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00567EC0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00567EC0
    virtual SeManagerBase *GetManager() const; // 0x00567ED0
    virtual int GetManagerListVisible(); // 0x00567EF0
    virtual unsigned int GetMetaFileSerialise() const; // 0x00567F00
    virtual void SetMetaFileSerialise(unsigned int); // 0x00567F10
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052C8F0

    static SE_RTTI m_SE_RTTI;  // 0x00EA1B30

    SeDefinitionSceneNode();  // 0x00567E80
};
