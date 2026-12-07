// Hand-written (docs/Overrides.csv: nested), pasted into RacerHoverSetup's body by the generator.
// RacerHoverSetup::ControlSchemeSetup (0x58 bytes): the tilt, flick and assist tuning of one control
// scheme. RacerHoverSetup holds eight of them from +0x48 (its constructor runs this constructor over
// the array, then sets some entries again); Racer reads [5] or [6] by the active alternative control.
class ControlSchemeSetup
{
public:
	ControlSchemeSetup();  // 0x006D83C0

	float m_tiltSteerRange;             // +0x00
	float m_tiltSteerDeadZone;          // +0x04
	float m_tiltPitchRange;             // +0x08
	float m_tiltPitchDeadZone;          // +0x0C
	float m_planeTiltRudderPower;       // +0x10
	float m_planeTiltElevatorPower;     // +0x14
	float m_carTiltControlPower;        // +0x18
	float m_boatTiltControlPower;       // +0x1C
	unsigned int m_flickEnabled;        // +0x20 (a flag: BehaviourHuman::UpdateFlicks 0x0083B59D tests it as an integer)
	float m_sideFlickThreshold;         // +0x24
	float m_verticalFlickThreshold;     // +0x28
	float m_flickCrossFraction;         // +0x2C
	float m_flickRearmFraction;         // +0x30
	unsigned int m_flickWindowFrames;   // +0x34
	float m_steerWindowMax;             // +0x38
	float m_steerRecordTime;            // +0x3C
	float m_tiltCameraRoll;             // +0x40
	float m_tiltCameraRollStiffness;    // +0x44
	float m_tiltCameraRollDamping;      // +0x48
	float m_tiltCameraRollMaxSpeed;     // +0x4C
	float m_steerAssist;                // +0x50
	float m_pilotAidAssist;             // +0x54
};
