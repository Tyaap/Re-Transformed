#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class CatchupRespotDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~CatchupRespotDefinitionNode(); // 0x00681560
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00681520
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00681520
    virtual SeManagerBase * GetManager() const override; // 0x006816F0
    virtual int GetManagerListVisible() override; // 0x00681530
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00681540
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00681550
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006824F0

    static SE_RTTI m_SE_RTTI;  // 0x00EBE5C8

    CatchupRespotDefinitionNode();  // 0x00681500
};

class NavRacingLineLocation;
class Racer;
class SeManagerBase;

class CatchupRespotInstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~CatchupRespotInstanceNode(); // 0x00681770
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x006826B0
    virtual int OnCreate() override; // 0x00681DA0
    virtual void OnUpdate() override; // 0x00681E10
    virtual int OnReset() override; // 0x006821E0
    virtual int OnPostLoadResolve() override; // 0x006821A0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006815A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006815A0
    virtual SeManagerBase * GetManager() const override; // 0x00681710
    virtual int GetManagerListVisible() override; // 0x006815B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006815C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006815D0

    static SE_RTTI m_SE_RTTI;  // 0x00EB67D0

    void RespotRacer(Racer*, NavRacingLineLocation*);  // 0x006817B0
    CatchupRespotInstanceNode();  // 0x00681D40

    int m_lap; // +0x160
    unsigned int m_driveMode; // +0x164
};

class DistanceRespotDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~DistanceRespotDefinitionNode(); // 0x00681640
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00681600
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00681600
    virtual SeManagerBase * GetManager() const override; // 0x00681730
    virtual int GetManagerListVisible() override; // 0x00681610
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00681620
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00681630
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006825D0

    static SE_RTTI m_SE_RTTI;  // 0x00E9D528

    DistanceRespotDefinitionNode();  // 0x006815E0
};

class DistanceRespotInstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~DistanceRespotInstanceNode(); // 0x006818A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00681A30
    virtual void OnUpdate() override; // 0x00682230
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006816B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006816B0
    virtual SeManagerBase * GetManager() const override; // 0x00681750
    virtual int GetManagerListVisible() override; // 0x006816C0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006816D0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006816E0

    static SE_RTTI m_SE_RTTI;  // 0x00EAC898

    DistanceRespotInstanceNode();  // 0x00681680
    void RespotRacer(Racer*);  // 0x00681910

    unsigned int m_radius; // +0x160
    unsigned int m_count; // +0x164
};
