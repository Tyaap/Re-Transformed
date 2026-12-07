#pragma once

namespace SlSimdMath { class SlVector4; }

class INavigable
{
public:
    virtual ~INavigable(); // 0x0044AB40
    virtual int GetNumNodes() const = 0;
    virtual int GetNumConnections(unsigned int) const = 0;
    virtual unsigned int GetConnection(unsigned int, unsigned int) const = 0;
    virtual float EstimateCost(unsigned int, unsigned int) const = 0;
    virtual unsigned int GetNearestNode(SlSimdMath::SlVector4&, unsigned int) const = 0;
    virtual float GetCost(unsigned int, unsigned int, unsigned int) const = 0;
};

#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeEntity.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class NavPathDefinitionNode : public SeDefinitionEntityNode
{
public:
    virtual ~NavPathDefinitionNode(); // 0x0044A8A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044A840
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044A840
    virtual SeManagerBase * GetManager() const override; // 0x0044A850
    virtual int GetManagerListVisible() override; // 0x0044A870
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044A880
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044A890
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0044AE80

    static SE_RTTI m_SE_RTTI;  // 0x00E9D788
};

class SeManagerBase;

class NavPathInstanceNode : public SeInstanceEntityNode
{
public:
    virtual ~NavPathInstanceNode(); // 0x0044AF60
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044B0D0
    virtual void OnRender() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x0075B850
    virtual int OnReset() override; // 0x0044B1F0
    virtual int OnPostLoadResolve() override; // 0x0044B1B0
    virtual int OnCreatedObjectFromFile() { OnCreate(); return 1; }  // Calls OnCreate, then returns 1.
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044A8E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044A8E0
    virtual SeManagerBase * GetManager() const override; // 0x0044A8F0
    virtual int GetManagerListVisible() override; // 0x0044A910
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044A920
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044A930

    NavPathInstanceNode() {}  // Empty constructor.
    static SE_RTTI m_SE_RTTI;  // 0x00EA5438

    // ~NavPathInstanceNode();  // 0x0044B030

    unsigned int m_numNodes; // +0x180
};

#include "SeSceneGraph/Common/SeLocator.h"

class NavPathNodeDefinitionNode : public SeDefinitionLocatorNode
{
public:
    virtual ~NavPathNodeDefinitionNode(); // 0x0044ABE0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044AB80
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044AB80
    virtual SeManagerBase * GetManager() const override; // 0x0044AB90
    virtual int GetManagerListVisible() override; // 0x0044ABB0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044ABC0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044ABD0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0044B710

    static SE_RTTI m_SE_RTTI;  // 0x00EA1FF0
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class NavPathNodeInstanceNode : public SeInstanceLocatorNode
{
public:
    virtual ~NavPathNodeInstanceNode(); // 0x0044B8A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044B960
    virtual int OnScheduledForDeletion() override; // 0x0044C030
    virtual void OnDelete() override; // 0x0044C020
    virtual void OnRender() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x0044B940
    virtual int OnReset() override; // 0x0044B1F0
    virtual int OnPostLoadResolve() override; // 0x0044BDC0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044AC20
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044AC20
    virtual SeManagerBase * GetManager() const override; // 0x0044AC30
    virtual int GetManagerListVisible() override; // 0x0044AC70
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044AC80
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044AC90
    virtual void RemoveFromGraph(unsigned int) override; // 0x0044C040

    static SE_RTTI m_SE_RTTI;  // 0x00EBCE08

    NavPathNodeInstanceNode();  // 0x0044B7F0
    int GetNumLinks();  // 0x0044BF60
    SePtr<NavPathNodeInstanceNode > GetLink(unsigned int);  // 0x0044BFA0

    SePtr<NavPathNodeInstanceNode > m_links[8]; // +0x160
    unsigned int m_linkHashes[8]; // +0x1A0
    float m_unknown1C0; // +0x1C0
    unsigned int m_vehicleKinds; // +0x1C4
};

class NavigablePathInstance : public INavigable
{
public:
    virtual ~NavigablePathInstance() {} // 0x0044AB40
    virtual int GetNumNodes() const override; // 0x0044B6E0
    virtual int GetNumConnections(unsigned int) const override; // 0x0044B2D0
    virtual unsigned int GetConnection(unsigned int, unsigned int) const override; // 0x0044B2F0
    virtual float EstimateCost(unsigned int, unsigned int) const override; // 0x0044B370
    virtual unsigned int GetNearestNode(SlSimdMath::SlVector4&, unsigned int) const override; // 0x0044B650
    virtual float GetCost(unsigned int, unsigned int, unsigned int) const override; // 0x0044B3F0

    static NavigablePathInstance s_NavPath;  // 0x00BC1B8C

    NavPathNodeInstanceNode * GetNode(unsigned int) const;  // 0x0044B230
    unsigned int GetNodeId(NavPathNodeInstanceNode * node) const { return m_pPath != 0 ? reinterpret_cast<unsigned int>(node) : 0; }  // in line only (console build name)
    const SlSimdMath::SlVector4 & GetNodePos(unsigned int) const;  // 0x0044B250
    float GetNodeRadius(unsigned int) const;  // 0x0044B2A0

    NavPathInstanceNode * m_pPath; // +0x4
};
