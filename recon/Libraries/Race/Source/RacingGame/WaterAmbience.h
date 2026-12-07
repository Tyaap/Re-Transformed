#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/Racer.h"

class WaterAmbienceManager;

class SeAudio_Wwise_ParamControl_InstanceNode;
namespace SlSimdMath { class SlVector4; }

class WaterAmbience
{
public:
    class WaterAmbienceManager;
    explicit WaterAmbience(::WaterAmbienceManager *owner);
    ~WaterAmbience();
    void Reset();
    void OnCreate();  // 0x0080CBE0

    ::WaterAmbienceManager * m_pOwner; // +0x0
    float m_unknown4[3]; // +0x4
    SlSimdMath::SlMatrix4 m_frame; // +0x10
    SlSimdMath::SlVector4 m_boundsMin; // +0x50
    SlSimdMath::SlVector4 m_boundsMax; // +0x60
    float m_attenuation; // +0x70
    SePtr<SeAudio_Wwise_ParamControl_InstanceNode > m_pInstance; // +0x74
    WaterSurfaceProperties m_properties; // +0x80
    int m_unknown130; // +0x130
    unsigned char m_unknown134; // +0x134
    int m_unknown138; // +0x138
};

class SeAudio_Wwise_ParamControl_DefinitionNode;
class Water13Simulation;

class WaterAmbienceManager
{
public:
    class WaterAmbience;
    class Water13Simulation;
    class SeAudio_Wwise_ParamControl_DefinitionNode;
    void Update();  // 0x0075B850 (folded empty body)
    void Reset();  // 0x0080CB10
    WaterAmbienceManager();  // 0x0080CDC0
    ~WaterAmbienceManager();  // 0x0080CF40
    void SetUpFromScene();  // 0x0080D1C0

    ::WaterAmbience * m_ambiences[4]; // +0x0
    ::Water13Simulation * m_pSimulations[16]; // +0x10
    char m_unknown50[0x40];
    SePtr< ::SeAudio_Wwise_ParamControl_DefinitionNode > m_pDefinition; // +0x90
};
