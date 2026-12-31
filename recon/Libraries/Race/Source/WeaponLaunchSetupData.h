#pragma once
#include "WeaponLaunchData.h"

class SlXMLAttribute;

class WeaponLaunchSetupData
{
public:
	void GetLaunchData(int count, int index, unsigned int forward, float* first, float* second, float* third) const;  // 0x008AE070
	void Serialise(SlXMLAttribute* parent, unsigned int flags, const char* name);  // 0x008AE280

	WeaponLaunchData m_launchData[3]; // +0x0
};
