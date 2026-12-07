#pragma once
#include "SlCore/Common/SlColourf.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameEffect.h"

class SeInstanceParticleSystemNode;
namespace AllStarFX { class CameraEffectNode; }

class GameEffectAllStar : public GameEffect
{
public:
    virtual ~GameEffectAllStar(); // 0x00698A00
    virtual void Init() override; // 0x00699840
    virtual int Update(float) override; // 0x00699990
    virtual void Destroy() override; // 0x00698A40
    virtual void Start(float) override; // 0x00697CA0
    virtual void Stop() override; // 0x00698AF0

    void StopTriggerEffect();  // in line in StopAllEffects, no copy
    void StopExitEffect();  // in line in StopAllEffects, no copy

    void SetCameraEffectSpeedRange(float, float);  // 0x00697CB0
    void PlayTransformEffect();  // 0x00697E90 [scored]
    void StopTransformEffect();  // 0x00697EF0
    void PlayTriggerEffect();  // 0x00697F40
    void PlayVehicleEffect();  // 0x00697FA0 [scored]
    void StopVehicleEffect();  // 0x00698000
    void PlayExitEffect();  // 0x00698050
    GameEffectAllStar();  // 0x00698330 [file-fp]
    // ~GameEffectAllStar();  // 0x006983B0
    void InitForViewport();  // 0x00698630
    void UpdatePostIntegrate(float);  // 0x00698640
    void StartCameraEffect();  // 0x00698660
    void StopCameraEffect(unsigned int);  // 0x00698670
    void StopAllEffects(unsigned int);  // 0x00698680

    char m_unknown54[0xC];
    SePtr<AllStarFX::CameraEffectNode > m_cameraEffect; // +0x60
    SePtr<SeInstanceParticleSystemNode > m_transformSystem; // +0x68
    SePtr<SeInstanceParticleSystemNode > m_triggerSystem; // +0x70
    SePtr<SeInstanceParticleSystemNode > m_vehicleSystem; // +0x78
    SePtr<SeInstanceParticleSystemNode > m_exitSystem; // +0x80
    int m_transformPlaying; // +0x88
    int m_triggerPlaying; // +0x8C
    int m_vehiclePlaying; // +0x90
    int m_exitPlaying; // +0x94
    SlColourf<0, 1, 2, 3> m_colourMul; // +0x98
    SlColourf<0, 1, 2, 3> m_colourAdd; // +0xA8
    char m_unknownB8[0x8]; // up to the class size 0xC0
};
