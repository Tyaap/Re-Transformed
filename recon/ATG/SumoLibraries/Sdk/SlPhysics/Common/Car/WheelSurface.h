#pragma once
// Hand-written. The wheel's surface callback (the original's DefaultSurfaceFunction):
// CarWheel::SetContact fills the input on its stack and reads the result back; the
// default advances the phase by the speed and keeps full friction on a flat surface.
// Known: the layout from SetContact and the default. Assumed: the member names (the original build
// has the type names only). Not verified against the running game.

struct WheelSurfaceInput
{
	float m_speed;                  // +0x00 the car body's speed
	float m_phaseRate;              // +0x04 the wheel setup's surface phase rate (+0x40)
	float m_phase;                  // +0x08 the wheel's surface phase (CarWheel +0xD4)
	unsigned int m_surface;         // +0x0C the contact's surface (0: none)
	unsigned int m_surfaceType;     // +0x10
	float m_dt;                     // +0x14
};

struct WheelSurfaceResult
{
	float m_phase;                  // +0x00 the wheel's new surface phase
	float m_friction;               // +0x04 the wheel's friction scale (CarWheel +0xB4)
	float m_reserved;                 // +0x08 (0 from the default; the wheel does not read it)
	float m_height;                 // +0x0C the contact point moved along the normal by this
};

typedef void (*WheelSurfaceFunction)(const WheelSurfaceInput& input, WheelSurfaceResult& result);
