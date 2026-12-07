#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class TrafficManagerDefinitionNode : public SeDefinitionNode
{
public:
    virtual ~TrafficManagerDefinitionNode(); // 0x0068B6B0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0068B670
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0068B670
    virtual SeManagerBase * GetManager() const override; // 0x0068B6F0
    virtual int GetManagerListVisible() override; // 0x0068B680
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0068B690
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0068B6A0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0068C9B0

    static SE_RTTI m_SE_RTTI;  // 0x00EBC948

    TrafficManagerDefinitionNode();  // 0x0068B650
};

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeInstanceSplineNode;
class SeManagerBase;
class Traffic;
class TriggerPhantomDefinitionNode;

class TrafficManagerInstanceNode : public SeInstanceNode
{
public:
    virtual ~TrafficManagerInstanceNode(); // 0x0068CA90
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0068B710
    virtual int OnCreate() override; // 0x0068BAC0
    virtual void OnDelete() override; // 0x0068BB10
    virtual void OnUpdate() override; // 0x0068C230
    virtual int OnReset() override; // 0x0068C720
    virtual int OnPostLoadResolve() override; // 0x0068C600
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0068C120
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0068C120
    virtual SeManagerBase * GetManager() const override; // 0x0068C160
    virtual int GetManagerListVisible() override; // 0x0068C130
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0068C140
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0068C150

    static SE_RTTI m_SE_RTTI;  // 0x00EA7318

    void Init();  // 0x0068BC60 [callers2]
    TrafficManagerInstanceNode();  // 0x0068C060
    // ~TrafficManagerInstanceNode();  // 0x0068C180
    void OnPostIntegrate(float);  // 0x0068C370 [scored]

    SePtr<SeInstanceSplineNode > m_spline; // +0x80
    int m_splineHash; // +0x88
    float m_speed; // +0x8C
    float m_roadWidth; // +0x90
    unsigned int m_maxTraffic; // +0x94
    int m_setUp; // +0x98
    SeWeakPtr<Traffic > m_pTrafficCars; // +0x9C
    SeWeakPtr<TriggerPhantomDefinitionNode * > m_pPhantoms; // +0xA4
};
