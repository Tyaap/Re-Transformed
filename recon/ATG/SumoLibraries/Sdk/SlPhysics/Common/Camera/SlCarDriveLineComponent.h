#pragma once
// Hand-written. The drive line parts' base (the original's CarDriveLineComponent): a rotation speed
// kept within its limits (min, max) and changed by its acceleration each step,
// with a ratio to the next part, an inertia and its inverse.
// The deleting destructor, Reset, Integrate. Derived (base rows): CarEngine, CarGearbox, CarDifferential, CarDriveDifferential, CarWheel.
// Guessed: nothing beyond the original's names. Not verified against the running game.

class CarDriveLineComponent
{
public:
	// unlimited and still, 1:1 with a unit inertia
	CarDriveLineComponent()
	{
		m_minRotations = -3.4028235e+37f;
		m_maxRotations = 3.4028235e+37f;
		m_velocity = 0.0f;
		m_acceleration = 0.0f;
		m_ratio = 1.0f;
		m_inertia = 1.0f;
		m_inverseInertia = 1.0f;
	}

	virtual ~CarDriveLineComponent() {}     // 0x004A59B0 (the scalar deleting destructor)

	virtual void Reset()                    // 0x004A5920
	{
		m_maxRotations = 3.4028235e+37f;
		m_minRotations = -3.4028235e+37f;
		m_acceleration = 0.0f;
		m_velocity = 0.0f;
	}

	// the speed changed by the acceleration over the step, kept within the limits
	virtual void Integrate(float dt)        // 0x004A5940
	{
		m_velocity = ClampRotations(m_acceleration * dt + m_velocity);
	}

	// a speed kept within the limits
	float ClampRotations(float value) const
	{
		if (value < m_minRotations)
		{
			return m_minRotations;
		}
		return m_maxRotations < value ? m_maxRotations : value;
	}

	float m_minRotations;                       // +0x04
	float m_maxRotations;                       // +0x08
	float m_velocity;                           // +0x0C
	float m_acceleration;                       // +0x10
	float m_ratio;                              // +0x14 to the part it drives
	float m_inertia;                            // +0x18
	float m_inverseInertia;                     // +0x1C
};

// no limit (a top speed / rotation rate)
const float kUnlimited = 3.4028235e37f;
