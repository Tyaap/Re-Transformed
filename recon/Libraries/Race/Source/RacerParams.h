#pragma once
#include "Libraries/Race/Source/RacingGame/RacerParamsClasses.h"
class SlXMLAttribute;

class RacerParamsAirShield
{
public:
    RacerParamsAirShield();  // 0x00801EA0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x00801EB0

    float m_regenPointsPerSec; // +0x0
    float m_regenDelaySeconds; // +0x4
};

class RacerParamsStunt
{
public:
    RacerParamsStunt();  // 0x00801F30
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x00801F70

    float m_stuntLengthCar; // +0x0
    float m_stuntLengthBoat; // +0x4
    float m_stuntLengthPlane; // +0x8
    float m_stuntRatioForNext; // +0xC
    float m_stuntRatioForOKTrigger; // +0x10
    float m_maxCompletionHeavySlowdown; // +0x14
    float m_maxCompletionMediumSlowdown; // +0x18
};

class RacerParamsTransformGate
{
public:
    RacerParamsTransformGate();  // 0x008020D0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x00802100

    float m_totalTime; // +0x0
    float m_startBoostSec; // +0x4
    float m_endBoostSec; // +0x8
    unsigned int m_slowAfterBoost; // +0xC
    unsigned int m_respotOnFail; // +0x10
};

class RacerParamsEffects
{
public:
    void Serialise(SlXMLAttribute* parent, unsigned int flags);
    RacerParamsEffects();  // 0x008021D0

    unsigned int m_airDustEnable; // +0x0
    float m_airDustOffsetZ; // +0x4
};

class RacerParamsHandOfGod
{
public:
    RacerParamsHandOfGod();  // 0x00802390
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008023F0

    float m_minTimeWrongWay; // +0x0
    float m_maxTimeWrongWay; // +0x4
    float m_maxTimeGrounded; // +0x8
    float m_maxTimeInverted; // +0xC
    float m_wrongWayTolerance; // +0x10
    float m_respotSpeedMph; // +0x14
    float m_respotArenaMinDistFromRacer; // +0x18
    float m_fArenaImmunityRespot; // +0x1C
    float m_fRaceImmunityRespot; // +0x20
    float m_maxDistAwayFromTrackAir; // +0x24
    float m_maxDistAwayFromTrackLand; // +0x28
    float m_maxDistAwayFromTrackWater; // +0x2C
    float m_fArenaMaxTimeInAir; // +0x30
};

class RacerParamsClassSettings
{
public:
    RacerParamsClassSettings();  // 0x00802650
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008026C0

    float m_carClass[5]; // +0x0
    float m_boatClass[5]; // +0x14
    float m_planeClass[5]; // +0x28
    float m_ghostSpeedMul; // +0x3C
    float m_ghostDragMul; // +0x40
    unsigned int m_forceClassAllStar; // +0x44
    unsigned int m_forceClassA; // +0x48
    unsigned int m_forceClassB; // +0x4C
    unsigned int m_forceClassC; // +0x50
    unsigned int m_forceArena; // +0x54
};

class RacerParamsRacerStatOverride
{
public:
    RacerParamsRacerStatOverride();  // 0x00802A60

    int m_noSetupCurves; // +0x0
    int m_overrideStats; // +0x4
    unsigned int m_handling; // +0x8
    unsigned int m_acceleration; // +0xC
    unsigned int m_speed; // +0x10
    unsigned int m_boost; // +0x14
    unsigned int m_allStar; // +0x18
};

class RacerParams
{
public:
    RacerParams();
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x00802A90

    RacerParamsCollision m_collision; // +0x0
    RacerParamsAirShield m_airShield; // +0x1F8
    RacerParamsStunt m_stunt; // +0x200
    RacerParamsTransformGate m_transformGate; // +0x21C
    RacerParamsEffects m_effects; // +0x230
    RacerParamsBumpySurfaces m_bumpySurfaces; // +0x238
    RacerParamsHandOfGod m_handOfGod; // +0x28C
    RacerParamsClassSettings m_classSettings; // +0x2C0
    RacerParamsRacerStatOverride m_statOverride; // +0x318
};
