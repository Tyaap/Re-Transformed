#pragma once

class SlXMLAttribute;

class BoostTypeData
{
public:
	virtual ~BoostTypeData() {} // 0x008B98B0
	virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) = 0;
};

#include "BoostType.h"

class BoostTypeDataDefault : public BoostTypeData
{
public:
	virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B90F0

	BoostTypeDataDefault(BoostType type, unsigned int boostLevel, const char* name, float durationOverride, unsigned int useCameraEffects);  // 0x008B90C0

	BoostType m_type; // +0x4
	const char* m_pName; // +0x8
	unsigned int m_boostLevel; // +0xC
	float m_durationOverride; // +0x10
	unsigned int m_useCameraEffects; // +0x14
};

#include "BoostDriftLevel.h"

// the drift boost levels
const unsigned int kNumDriftLevels = 3;

class BoostTypeDataDrift : public BoostTypeData
{
public:
	virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B9620

	BoostTypeDataDrift(BoostType type, const char* name);  // 0x008B9580

	BoostType m_type; // +0x4
	const char* m_pName; // +0x8
	BoostDriftLevel m_levels[kNumDriftLevels]; // +0xC
	float m_driftChainTimer; // +0x24
	float m_countersteerRatioFullBoost; // +0x28
	float m_countersteerRatioNoBoost; // +0x2C
	float m_afterBoostDriftBoostWaitTime; // +0x30
};

class BoostTypeDataPad : public BoostTypeData
{
public:
	virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B9190

	BoostTypeDataPad(BoostType type, const char* name);  // 0x008B9160
	unsigned int GetLevel() const;  // 0x008B91E0

	BoostType m_type; // +0x4
	const char* m_pName; // +0x8
	unsigned int m_boostLevelGeneral; // +0xC
	unsigned int m_boostLevelRace; // +0x10
};

#include "BoostTriggerCondition.h"

class BoostTypeDataStartLine : public BoostTypeData
{
public:
	virtual void Serialise(SlXMLAttribute*, const char*, unsigned int) override; // 0x008B92B0

	BoostTypeDataStartLine(BoostType type, const char* name);  // 0x008B9220
	float GetBoostDuration(unsigned int count) const;  // 0x008B9540
	unsigned int GetBoostLevel(unsigned int count) const;  // 0x008B9560

	BoostType m_type; // +0x4
	const char* m_pName; // +0x8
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

	BoostTypeDataStunts(BoostType type, const char* name);  // 0x008B97F0

	BoostType m_type; // +0x4
	const char* m_pName; // +0x8
	unsigned int m_single; // +0xC
	unsigned int m_double; // +0x10
	unsigned int m_triple; // +0x14
	unsigned int m_tripleUnique; // +0x18
};
