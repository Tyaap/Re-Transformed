namespace SlSimdMath { class SlVector4; }

// the velocities the response works on
class Output
{
public:
	SlSimdMath::SlVector4 m_velocity;         // +0x00
	SlSimdMath::SlVector4 m_angularVelocity;  // +0x10
};
