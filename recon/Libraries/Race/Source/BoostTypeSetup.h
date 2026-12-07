#pragma once

class SlXMLAttribute;

class BoostTypeData
{
public:
    virtual ~BoostTypeData() {} // 0x008B98B0
    virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) = 0;
};

#include "Libraries/Race/Source/BoostType.h"

class BoostTypeDataDefault : public BoostTypeData
{
public:
    virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B90F0

    BoostTypeDataDefault(BoostType, unsigned int, const char*, float, unsigned int);  // 0x008B90C0 [vtable-ref]

    BoostType m_type; // +0x4
    const char * m_pName; // +0x8
    unsigned int m_boostLevel; // +0xC
    float m_durationOverride; // +0x10
    unsigned int m_useCameraEffects; // +0x14
};

#include "Libraries/Race/Source/BoostDriftLevel.h"

class BoostTypeDataDrift : public BoostTypeData
{
public:
    virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B9620

    BoostTypeDataDrift(BoostType, const char*);  // 0x008B9580 [vtable-ref]

    BoostType m_type; // +0x4
    const char * m_pName; // +0x8
    BoostDriftLevel m_levels[3]; // +0xC
    float m_driftChainTimer; // +0x24
    float m_countersteerRatioFullBoost; // +0x28
    float m_countersteerRatioNoBoost; // +0x2C
    float m_afterBoostDriftBoostWaitTime; // +0x30
};

class BoostTypeDataPad : public BoostTypeData
{
public:
    virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B9190

    BoostTypeDataPad(BoostType, const char*);  // 0x008B9160 [vtable-ref]
    unsigned int GetLevel() const;  // 0x008B91E0 [const]

    BoostType m_type; // +0x4
    const char * m_pName; // +0x8
    unsigned int m_boostLevelGeneral; // +0xC
    unsigned int m_boostLevelRace; // +0x10
};

#include "Libraries/Race/Source/BoostTriggerCondition.h"

class BoostTypeDataStartLine : public BoostTypeData
{
public:
    virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B92B0

    BoostTypeDataStartLine(BoostType, const char*);  // 0x008B9220 [vtable-ref]
    float GetBoostDuration(unsigned int) const;  // 0x008B9540
    unsigned int GetBoostLevel(unsigned int) const;  // 0x008B9560

    BoostType m_type; // +0x4
    const char * m_pName; // +0x8
    float m_accelPressMin; // +0xC
    float m_accelPressMax; // +0x10
    BoostTriggerCondition m_triggers[3]; // +0x14
    float m_startTimeThreshold; // +0x38
    float m_failureNoAccelDuration; // +0x3C
    float m_boostDuration[3]; // +0x40
    unsigned int m_feedbackAfterFailing; // +0x4C
};

class BoostTypeDataStunts : public BoostTypeData
{
public:
    virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B9830

    BoostTypeDataStunts(BoostType, const char*);  // 0x008B97F0 [vtable-ref]

    BoostType m_type; // +0x4
    const char * m_pName; // +0x8
    unsigned int m_single; // +0xC
    unsigned int m_double; // +0x10
    unsigned int m_triple; // +0x14
    unsigned int m_tripleUnique; // +0x18
};

// the drift boost levels
const unsigned int kNumDriftLevels = 3;
