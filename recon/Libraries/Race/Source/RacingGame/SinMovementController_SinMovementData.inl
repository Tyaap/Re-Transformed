namespace Weapons { class SinMovementSetup; }

// Hand-written (docs/Overrides.csv: nested), pasted into Weapons::SinMovementController's body by the
// generator. One sine movement of the controller (+0x00 and +0x10). Its members are defined in
// recon/RacingGame/WeaponSinMovement.cpp. The original also has its constructor (inlined on the PC).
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
