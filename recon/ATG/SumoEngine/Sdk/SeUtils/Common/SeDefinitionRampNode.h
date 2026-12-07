#pragma once
#include "SlUtils/Common/SlRamp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeDefinitionRampNode : public SeDefinitionNode
{
public:
    virtual ~SeDefinitionRampNode(); // 0x00401E10
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005768E0
    virtual int OnCreateObjects() override; // 0x00401D40
    virtual void OnDelete() override; // 0x005775C0
    virtual int OnCreatedObjectFromFile() override; // 0x005748D0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00401DB0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00401DB0
    virtual SeManagerBase * GetManager() const override; // 0x00401DC0
    virtual int GetManagerListVisible() override; // 0x00401DE0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00401DF0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00401E00

    SeDefinitionRampNode() { m_ramp.m_pPositions = 0; m_ramp.m_pValues = 0; m_ramp.m_pLookup = 0; m_ramp.m_lookupDirty = 0; m_ramp.m_count = 0; }
    static SE_RTTI m_SE_RTTI;  // 0x00EB1498

    SlRampf32 m_ramp; // +0x80
};
