#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeLocator.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class DriftZoneDefinitionNode : public SeDefinitionLocatorNode
{
public:
    virtual ~DriftZoneDefinitionNode(); // 0x00680B90
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00680B50
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00680B50
    virtual SeManagerBase * GetManager() const override; // 0x00680BF0
    virtual int GetManagerListVisible() override; // 0x00680B60
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00680B70
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00680B80
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00681380

    static SE_RTTI m_SE_RTTI;  // 0x00EB08B8

    DriftZoneDefinitionNode();  // 0x00680B30
};

class SeManagerBase;

class DriftZoneInstanceNode : public SeInstanceLocatorNode
{
public:
    virtual ~DriftZoneInstanceNode(); // 0x00681460
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00680C40
    virtual int OnCreate() override; // 0x00680BD0
    virtual void OnDelete() override; // 0x00680C30
    virtual int OnReset() override; // 0x00680C10
    virtual int OnPostLoadResolve() override; // 0x00680BE0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00681130
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00681130
    virtual SeManagerBase * GetManager() const override; // 0x00681170
    virtual int GetManagerListVisible() override; // 0x00681140
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00681150
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00681160
    virtual void OnDeserialised(); // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EB2EB8

    DriftZoneInstanceNode();  // 0x00681090

    unsigned int m_numLanes; // +0x160
    unsigned int m_lane1Colour; // +0x164
    unsigned int m_lane2Colour; // +0x168
    unsigned int m_lane3Colour; // +0x16C
    SePtr<SeNodeBase > m_pZoneNode; // +0x170
    unsigned int m_endLinkHash; // +0x178
    float m_laneWidth; // +0x17C
    int m_armed; // +0x180
    unsigned int m_splineHash; // +0x184
};
