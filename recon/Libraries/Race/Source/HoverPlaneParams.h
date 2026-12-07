#pragma once

class SlXMLAttribute;

class HoverPlaneParams
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x007FBFF0

    unsigned int m_renderDebug; // +0x0
    float m_rayLengthMin; // +0x4
    float m_rayLengthMax; // +0x8
    float m_rayLengthIncreaseRate; // +0xC
    float m_rayLengthDecreaseRate; // +0x10
    float m_raySplitDistance; // +0x14
    float m_rayOffset; // +0x18
    float m_targetHeightOffset; // +0x1C
    float m_targetHeightMin; // +0x20
    float m_maxHeight; // +0x24
    float m_repulsionAccel; // +0x28
    float m_antiVelocityAccel; // +0x2C
    float m_waveVelocityAccel; // +0x30
    float m_attractionAccelOnLand; // +0x34
    float m_attractionAccelOnWater; // +0x38
    float m_elevatorPower; // +0x3C
    float m_elevatorAccel; // +0x40
    float m_elevatorMax; // +0x44
    float m_avoidElevatorMul; // +0x48
    unsigned int m_useWaterQuadNormal; // +0x4C
    unsigned int m_useSplineWhenNoFloor; // +0x50
    unsigned int m_rayCollisionMask; // +0x54
    float m_rollMulPreserve; // +0x58
    float m_maxHeightRollRatio; // +0x5C
    float m_minHeightRollRatio; // +0x60
    float m_yawRollLerp; // +0x64
    float m_pitchLerp; // +0x68
    float m_timeOffTrackForRespot; // +0x6C
    float m_distOffTrackForRespot; // +0x70
};

void HoverPlaneParams_SerialiseShared(SlXMLAttribute* attribute, unsigned int flags);  // 0x007FC4D0
