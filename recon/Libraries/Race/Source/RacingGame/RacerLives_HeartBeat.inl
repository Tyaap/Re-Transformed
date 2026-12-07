// One heart's beat over a racer in the battle modes.
class HeartBeat
{
public:
	float m_value;          // +0x0: the scale the heart is drawn at
	float m_timer;          // +0x4: time left in this phase
	unsigned int m_phase;   // +0x8: 0 waiting, 1 swelling, 2 shrinking

	// at rest, small (inlined into RacerLives' constructor)
	HeartBeat() : m_value(0.25f), m_timer(0.8f), m_phase(0) {}

	void Update(float dt, float panic);     // 0x007BDC10
};
