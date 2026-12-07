#pragma once
#include "SlUtils/Common/SlRamp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeDefinitionRampNodeVector4 : public SeDefinitionNode
{
public:
    // The destructor stores this class's vtable, calls the SlRampVector4 destructor on the ramp and then
    // SeDefinitionNode::~SeDefinitionNode. The ramp member (m_ramp) is destroyed implicitly; the body is empty.
    virtual ~SeDefinitionRampNodeVector4() {} // 0x00402050
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00576E90
    virtual int OnCreateObjects() override; // 0x00401F40
    virtual void OnDelete() override; // 0x005775E0
    virtual int OnCreatedObjectFromFile() override; // 0x005748D0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00401FF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00401FF0
    virtual SeManagerBase * GetManager() const override; // 0x00402000
    virtual int GetManagerListVisible() override; // 0x00402020
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402030
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402040

    static SE_RTTI m_SE_RTTI;  // 0x00E9DEA8

    // SeDefinitionRampNodeVector4
    // Calls SeDefinitionNode::SeDefinitionNode, stores the vtable and constructs the ramp member (SlRampVector4's
    // inline constructor).
    SeDefinitionRampNodeVector4() {}  // 0x00401EA0

    SlRampVector4 m_ramp; // +0x80
};
