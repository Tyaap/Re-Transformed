#pragma once
// Hand-written (docs/Overrides.csv: include). The element and list types an SeAttribute holds.
// Known: the layouts (SeAttribute's constructor and destructor), the 0x20 distance of the enum strings
// and the flag values. Assumed: all the names. Not verified against the running game.
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"

// one enumeration choice's name
class SeAttributeEnumName
{
public:
	SeAttributeEnumName()
	{
	}

	explicit SeAttributeEnumName(const char* text) : m_text(text)
	{
	}
	explicit SeAttributeEnumName(const SlStringT<char>& text) : m_text(text)
	{
	}
	// the string copied with its length (the picker fill and the copies when the names grow)
	SeAttributeEnumName(const SeAttributeEnumName& other) : m_text(other.m_text)
	{
	}

	SlStringT<char> m_text;       // +0x00
};
