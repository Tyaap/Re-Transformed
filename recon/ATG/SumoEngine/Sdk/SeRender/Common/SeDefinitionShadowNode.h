#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionShadowNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionShadowNode() {} // 0x0054A760
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0054AF80
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0054A600
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0054A600
    virtual SeManagerBase *GetManager() const; // 0x0054A610
    virtual int GetManagerListVisible(); // 0x0054A630
    virtual unsigned int GetMetaFileSerialise() const; // 0x0054A650
    virtual void SetMetaFileSerialise(unsigned int); // 0x0054A660
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0054AE00

    static SE_RTTI m_SE_RTTI;  // 0x00E9E108

    SeDefinitionShadowNode();  // 0x0054A580
};
