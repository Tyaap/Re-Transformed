#pragma once
// The element and list types an SeAttribute holds. Guessed: all the names.
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeTArray.h"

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

	SlStringT<char> m_text; // +0x00
};
