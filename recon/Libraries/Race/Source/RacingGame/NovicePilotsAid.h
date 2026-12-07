#pragma once

class GameEffectAnimation;
class Racer;
class SlXMLAttribute;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace SlSimdMath { class SlVector4; }

class NovicePilotsAid
{
public:
    virtual ~NovicePilotsAid(); // 0x007D5240

    void UpdateFlightDimension(float &size, float &wanted);  // 0x007D4C40
    void CalculateFlightPathSize(float lateral, float *vertical);  // 0x007D54E0
    void ProjectOntoSegment(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float&);
    void GetRouteMarkers(SlSimdMath::SlVector4 *positions, unsigned int *indices, unsigned int count);
    void AddDebugMarker(const SlSimdMath::SlVector4 &position, unsigned int segment, unsigned int vertex, SlSimdMath::SlVector4 *vertices, unsigned int *colours, unsigned int colour, float length, float width);
    void Reset();
    static float ms_fDeadZoneLat;  // 0x00B90C74
    static float ms_fLiveZoneLat;  // 0x00B90D34
    static float ms_fLiveZoneLatMax;  // 0x00B90DA0
    static float ms_fDeadZoneVert;  // 0x00B90DA4
    static float ms_fLiveZoneVert;  // 0x00B90DA8
    static float ms_fLiveZoneVertMax;  // 0x00B90DAC
    static float ms_fFlightBoundsMaxDelta;  // 0x00B90DB0
    static float ms_fInputMaxIncDelta;  // 0x00B90DB4
    static float ms_fInputMaxDecDelta;  // 0x00B90DB8
    static float ms_fTurnScaleLatMin;  // 0x00B90DBC
    static float ms_fTurnScaleLatMax;  // 0x00B90DC0
    static float ms_fTurnScaleVertMin;  // 0x00B90DC4
    static float ms_fTurnScaleVertMax;  // 0x00B90DC8
    static float ms_fSmallControlThresh;  // 0x00B90DCC
    static unsigned int ms_bSquaredInputScaling;  // 0x00B90DD0
    static float ms_fMaxSlowdownAccel;  // 0x00B90DD4
    static float ms_fAidForMaxSlowdown;  // 0x00B90DD8
    static float ms_fSpeedLossShape;  // 0x00B90DDC
    static float ms_fDriftAbortAlignment;  // 0x00B90DE0
    static float ms_fDriftAbortMinDistScale;  // 0x00B90DE4
    static float ms_fDriftAbortMaxDistScale;  // 0x00B90DE8
    static float ms_fDistanceBetweenMarkers;  // 0x00B90DEC
    static float ms_fDebugTriLength;  // 0x00B90DF0
    static float ms_fDebugTriWidth;  // 0x00B90DF4
    static unsigned int ms_uNumDebugMarkers;  // 0x00B90DF8
    static unsigned int ms_bForceEnable;  // 0x00C4C760
    static unsigned int ms_bForceEnableLine;  // 0x00C4C764
    static unsigned int ms_bMovingMarkers;  // 0x00C4C768
    static unsigned int ms_bDrawDebugTris;  // 0x00C4C76C

    void CalculateDistanceThroughSegment(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float&);  // 0x007D49F0
    // ProjectOntoSegment(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float&);  // 0x007D4B40
    // UpdateFlightDimension(float&, float&);  // 0x007D4C40
    // GetRouteMarkers(SlSimdMath::SlVector4*, unsigned int*, unsigned int);  // 0x007D4CD0
    static void Serialise(SlXMLAttribute*, unsigned int);  // 0x007D4D30
    void CalculateSteeringPoint(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, unsigned int, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x007D52A0
    // CalculateFlightPathSize(float, float*);  // 0x007D54E0
    void CalculateAid(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float, float);  // 0x007D5520 [file-fp]
    void ApplyAid(float, float, float&, float&);  // 0x007D59C0
    void ApplySlowdown();  // 0x007D5AD0
    void GenerateEvenlySpacedMarkers(SlSimdMath::SlVector4*, unsigned int*, unsigned int);  // 0x007D5BB0
    // AddDebugMarker(const SlSimdMath::SlVector4&, unsigned int, unsigned int, SlSimdMath::SlVector4*, unsigned int*, unsigned int, float, float);  // 0x007D5E60
    void DisableMarkers();  // 0x007D5F30
    void RenderDebug();  // 0x007D5F90
    // Reset();  // 0x007D6120
    void UpdateEffects(GameEffectAnimation*, const SlSimdMath::SlVector4&, unsigned int);  // 0x007D6180
    NovicePilotsAid();  // 0x007D6270
    void UpdateMarkers();  // 0x007D6360
    void Init(Racer*);  // 0x007D6470
    void Update(float&, float&);  // 0x007D65E0 [callers2]

    Siff::NavData::NavRacingLine * m_pRoute; // +0x4
    Racer * m_pRacer; // +0x8
    int m_requested; // +0xC
    float m_steer; // +0x10
    float m_pitch; // +0x14
    float m_latWeight; // +0x18
    float m_vertWeight; // +0x1C
    float m_segmentDistance; // +0x20
    float m_markerPhase; // +0x24
    float m_nextMarkerPhase; // +0x28
    int m_nextMarkerSegment; // +0x2C
    float m_latSize; // +0x30
    float m_upSize; // +0x34
    float m_downSize; // +0x38
    GameEffectAnimation * m_pMarkers[32]; // +0x3C
};
