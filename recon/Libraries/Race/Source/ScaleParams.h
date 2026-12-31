#pragma once

class SlXMLAttribute;

namespace VehicleScalingSetup
{
class ScaleParams
{
public:
	void Serialise(SlXMLAttribute* attribute, unsigned int flags, const char* name);  // 0x007C21B0

	unsigned int m_bEnabled; // +0x0
	float m_maxScale; // +0x4
	float m_minDist; // +0x8
	float m_maxDist; // +0xC
};
}
