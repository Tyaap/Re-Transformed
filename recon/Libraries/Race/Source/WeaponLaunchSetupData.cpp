#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/Vector3f.h"
#include "WeaponLaunchSetupData.h"
#include "WeaponLaunchData.h"
#include "SlPhysics/Common/SlXML.h"
#include "SlCore/Common/SlStringT.h"

class SlXMLAttribute;

namespace
{
	const int kMaxCount = 3;
}

// Serialising: the setup's group holds the three records as "X1", "X2" and "X3"; each record
// writes a gap named after itself, then "<name>_LaunchAngle" (0..90, step 1) and
// "<name>_LaunchOffsetX" (0..5, step 0.01) unless it is a single shot record's mirror (the last
// argument set for the first record), and "<name>_LaunchElevation" (-90..90, step 1).

Vector3f::Vector3f()
{
	m_v[0] = 0.0f;
	m_v[1] = 0.0f;
	m_v[2] = 0.0f;
}

// (an empty out-of-line destructor)
Vector3f::~Vector3f()
{
}

void WeaponLaunchSetupData::GetLaunchData(int count, int index, unsigned int forward, float* first, float* second, float* third) const
{
	if (count >= kMaxCount)
	{
		count = kMaxCount;
	}

	const int slot = index % count;
	const WeaponLaunchData& record = m_launchData[count - 1];

	*first = record.m_launchAngle;
	*third = record.m_launchOffsetX;
	*second = record.m_launchElevation;

	if (forward == 0)
	{
		*third = -*third;
	}

	if (count == 2)
	{
		if (slot == 0)
		{
			*first = -*first;
			*third = -*third;
		}
	}
	else if (count == kMaxCount)
	{
		if (slot == 0)
		{
			*first = -*first;
			*third = -*third;
		}
		else if (slot == 1)
		{
			*first = 0.0f;
			*third = 0.0f;
		}
	}
}

void WeaponLaunchData::Serialise(SlXMLAttribute* group, unsigned int flags, const char* name, unsigned int first)
{
	SlXML::AccessGap(group, name, flags);
	SlStringT<char> label;
	if (first == 0)
	{
		label.Sprintf("%s_LaunchAngle", name);
		SlXML::AccessF32(group, label.AsChar(), &m_launchAngle, flags, 0.0f, 90.0f, 1.0f);
		label.Sprintf("%s_LaunchOffsetX", name);
		SlXML::AccessF32(group, label.AsChar(), &m_launchOffsetX, flags, 0.0f, 5.0f, 0.01f);
	}
	label.Sprintf("%s_LaunchElevation", name);
	SlXML::AccessF32(group, label.AsChar(), &m_launchElevation, flags, -90.0f, 90.0f, 1.0f);
}

void WeaponLaunchSetupData::Serialise(SlXMLAttribute* parent, unsigned int flags, const char* name)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	if (group == 0)
	{
		return;
	}
	SlStringT<char> label;
	for (int i = 0; i < kMaxCount; ++i)
	{
		label.Sprintf("X%u", i + 1);
		m_launchData[i].Serialise(group, flags, label.AsChar(), i == 0);
	}
}

// One launch vector starts all zero.
WeaponLaunchData::WeaponLaunchData()
{
	m_launchAngle = 0.0f;
	m_launchElevation = 0.0f;
	m_launchOffsetX = 0.0f;
}
