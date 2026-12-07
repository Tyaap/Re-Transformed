#pragma once
// Hand-written. What CarControls::UpdateControls is given each step by CarPhysics::ApplyControls: the car's speed in miles per hour (its velocity
// change length times 2.2367573) and its slip angle, and the platform's control type (the car's
// +0x1680, zero from its constructor).
// ePlatformControlType: only Default (0) is seen on the PC. Not verified against the running game.

struct CarControlsUpdateParams
{
	float m_speedMph;
	float m_slipAngle;
};
