#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "Libraries/Race/Source/RacingGame/WaveSoundParams.h"

class Water13Simulation;
class Water13Splash;
class WaveAudio;
namespace SlSimdMath { class SlVector4; }

class WaterSplashAudioManager
{
public:
    ~WaterSplashAudioManager();
    void Update(float);  // 0x006C9E80
    void RemoveSplash(Water13Splash*);  // 0x006C9F10
    void AddSplash(Water13Splash*, ::Water13Simulation*, const void*, const SlSimdMath::SlVector4&);  // 0x006CA3C0
    WaterSplashAudioManager();  // 0x006CA5F0
    // ~WaterSplashAudioManager();  // 0x006CA750

    Se_TPointerArray<WaveAudio > m_waves; // +0x0
    WaveSoundParams m_params[2]; // +0x18
};

#include "SeCore/Common/SePtr.h"
#include "Libraries/Water/Common/Water13SplashDefinition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SeAudio_Wwise_Event_DefinitionNode;
class SeAudio_Wwise_Event_InstanceNode;

class WaveAudio
{
public:
    int GetCircularWaveDimensions();  // 0x006C9830
    int GetClosestListenerPosition(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x006C9910
    void SetActive();  // 0x006C9AB0
    void Deactivate();  // 0x006C9B10 [scored]
    void UpdateNodePosition();  // 0x006C9C20
    WaveAudio(WaterSplashAudioManager*);  // 0x006CA050
    ~WaveAudio();  // 0x006CA2A0

    int m_active; // +0x0
    ::Water13Simulation * m_pSimulation; // +0x4
    Water13Splash * m_pSplash; // +0x8
    float m_unknownC[10]; // +0xC
    Water13CircularSplash::Definition m_definition; // +0x34
    int m_state; // +0x50
    SlSimdMath::SlVector4 m_position; // +0x60
    SlSimdMath::SlMatrix4 m_frame; // +0x70
    float m_radius; // +0xB0
    SePtr<SeAudio_Wwise_Event_DefinitionNode > m_volume; // +0xB4
    SePtr<SeAudio_Wwise_Event_InstanceNode > m_events[2]; // +0xBC
    WaterSplashAudioManager * m_pManager; // +0xCC
};
