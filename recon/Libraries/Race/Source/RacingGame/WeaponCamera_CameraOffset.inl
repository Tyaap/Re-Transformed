// Hand-written (docs/Overrides.csv: nested), pasted into WeaponCamera's body by the generator.
// Where the camera sits behind and above what it follows (WeaponCamera::TrackObject 0x00686480:
// back + backNoise * noise along -forward, up + upNoise * noise along up, looking lookAhead ahead).
// Original signatures: TrackObject(const SlMatrix4&, const CameraOffset&), static BlendOffsets(const CameraOffset&,
// const CameraOffset&, float) 0x00685520 (the PC passes the result in a hidden pointer).
//
// Known: five floats and their uses. Assumed: the member names.
class CameraOffset
{
public:
	static CameraOffset BlendOffsets(const CameraOffset& a, const CameraOffset& b, float t);  // 0x00685520

	float m_back;           // +0x00
	float m_backNoise;      // +0x04
	float m_up;             // +0x08
	float m_upNoise;        // +0x0C
	float m_lookAhead;      // +0x10
};
