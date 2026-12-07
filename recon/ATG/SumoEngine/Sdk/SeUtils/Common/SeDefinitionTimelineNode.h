#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionTimelineNode : public SeDefinitionNode
{
public:
    virtual ~SeDefinitionTimelineNode() {} // 0x00574AD0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00573570
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00574A10
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00574A10
    virtual SeManagerBase *GetManager() const; // 0x00574A20
    virtual int GetManagerListVisible(); // 0x00574A40
    virtual unsigned int GetMetaFileSerialise() const; // 0x00574A50
    virtual void SetMetaFileSerialise(unsigned int); // 0x00574A60
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00576000

    static SE_RTTI m_SE_RTTI;  // 0x00E9E368

    SeDefinitionTimelineNode();  // 0x00574950
};
