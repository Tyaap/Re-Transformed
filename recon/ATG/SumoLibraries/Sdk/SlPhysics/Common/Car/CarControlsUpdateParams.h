#pragma once
// What CarControls::UpdateControls is given each step by CarPhysics::ApplyControls: the car's speed in miles per hour
// (its velocity change length times 2.2367573) and its slip angle.

struct CarControlsUpdateParams
{
	float m_speedMph;
	float m_slipAngle;
};
