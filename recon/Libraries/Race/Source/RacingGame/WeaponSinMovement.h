#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }
namespace Weapons { class SinMovementSetup; }

namespace Weapons {
class SinMovementController
{
public:
    // Nested type written by hand (Libraries/Race/Source/RacingGame/SinMovementController_SinMovementData.inl):
    // Hand-written (docs/Overrides.csv: nested), pasted into Weapons::SinMovementController's body by the
    // generator. One sine movement of the controller. Its members are defined in
    // recon/RacingGame/WeaponSinMovement.cpp.
    class SinMovementData
    {
    public:
    	void Initialise(const Weapons::SinMovementSetup& setup);  // 0x007F7570
    	float CalculateOffset(float time);                          // 0x007F75E0

    	const Weapons::SinMovementSetup* m_pSetup;    // +0x00
    	float m_amplitude;          // +0x04 the current random amplitude
    	float m_lastPeriodStart;    // +0x08 time the amplitude was last drawn, negative = never
    	float m_phaseOffset;        // +0x0C random start offset, 0 when the setup does not ask for one
    };

    void SetBlend(float blend) { if (blend < 0.0f) { blend = 0.0f; } else if (blend > 1.0f) { blend = 1.0f; } m_blend = blend; }  // 0x007DC230 (out of line in WeaponObject_Rocket, its only user; name guessed: no matched symbol)
    SinMovementController();  // 0x007F7520
    void Initialise(const Weapons::SinMovementSetup&, const Weapons::SinMovementSetup&);  // 0x007F7730
    SlSimdMath::SlVector4 CalculateSinMovementOffset(float, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x007F7770

    SinMovementData m_data[2]; // +0x0
    SlSimdMath::SlVector4 m_offset; // +0x20
    float m_blend; // +0x30
};
}

namespace Weapons {
class SinMovementSetup
{
public:
    SinMovementSetup();  // 0x007F74F0

    unsigned int m_enabled; // +0x0
    float m_initialDelay; // +0x4
    float m_baseOffset; // +0x8
    float m_waveLength; // +0xC
    unsigned int m_abSin; // +0x10
    float m_minAmplitude; // +0x14
    float m_maxAmplitude; // +0x18
    unsigned int m_randomiseInitialAmp; // +0x1C
    unsigned int m_fadeInAmplitude; // +0x20
};
}
