#pragma once
// Hand-written. One entry of a ResourceList (0x28 bytes): the resource type to load it as (0: by
// its extension), its name and the flag passed to the loader. The entry's copies (the vector helpers
// copy_backward, copy) copy the type, the name and the flag.
// The names are descriptive; not verified against the running game.
#include "SlCore/Common/SlStringT.h"
#include "eResourceType.h"

struct ResourceListEntry
{
	::eResourceType m_type;             // +0x0
	SlStringT<char> m_name;           // +0x4
	bool m_flag;                        // +0x24
	unsigned char m_pad25[3];

	ResourceListEntry()
	{
	}

	ResourceListEntry(const ResourceListEntry& other)
		: m_type(other.m_type), m_name(other.m_name), m_flag(other.m_flag)
	{
	}

	ResourceListEntry& operator=(const ResourceListEntry& other)
	{
		m_type = other.m_type;
		m_name = other.m_name;
		m_flag = other.m_flag;
		return *this;
	}
};
