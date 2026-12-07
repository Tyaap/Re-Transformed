#pragma once

class SlArcadeDriftExtraRateSetup;

class SlArcadeDriftExtraRate
{
public:
    SlArcadeDriftExtraRate() { m_value = 0.0f; }
    void Reset();  // 0x004A56B0
    float Update(const SlArcadeDriftExtraRateSetup&, float, float, float);  // 0x004A56C0
    void DecTimer(float, float);  // 0x004A57B0

    float m_value; // +0x0
};

class SlXMLAttribute;

class SlArcadeDriftExtraRateSetup
{
public:
    SlArcadeDriftExtraRateSetup();
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004A55F0

    float m_stickAdjust; // +0x0
    float m_distanceBeforeStart; // +0x4
    float m_blendInDistance; // +0x8
    float m_blendInPower; // +0xC
};

class SlArcadeDriftStickRateSetup;

class SlArcadeDriftStickRate
{
public:
    void Update(const SlArcadeDriftStickRateSetup &setup, float stick, float direction, float dt);
    SlArcadeDriftStickRate() { m_rate = 0.0f; m_counterSteerTime = 0.0f; m_totalTime = 0.0f; m_ratios[0] = 0.0f; m_ratios[1] = 0.0f; m_ratios[2] = 0.0f; m_ratios[3] = 0.0f; m_ratios[4] = 0.0f; m_firstUpdate = 1; }
    void Reset() { m_firstUpdate = 1; m_rate = 0.0f; m_counterSteerTime = 0.0f; m_totalTime = 0.0f; }
    // Update(const SlArcadeDriftStickRateSetup&, float, float, float);  // 0x004A5310

    float m_rate; // +0x0
    float m_counterSteerTime; // +0x4
    float m_totalTime; // +0x8
    float m_ratios[5]; // +0xC
    unsigned int m_firstUpdate; // +0x20
};

class SlArcadeDriftStickRateSetup
{
public:
    SlArcadeDriftStickRateSetup();
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004A5220

    float m_turnRateAccelNoSteer; // +0x0
    float m_turnRateAccelCounterSteer; // +0x4
    float m_turnRateAccelSteer; // +0x8
    float m_turnRateRateRange; // +0xC
    float m_turnRateOverRateAccel; // +0x10
};
