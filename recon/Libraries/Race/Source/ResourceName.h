#pragma once
#include "SlCore/Common/SlStringT.h"

// one file name
struct ResourceName
{
	ResourceName()                  // inline (0x00404390, shared with the string list entries)
	{
	}

	SlStringT<char> name;
};
