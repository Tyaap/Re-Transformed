#pragma once
// Files that destroy a CSizedStringGen include this.
#include "CSizedStringGen.h"
#include "SlMemory/Common/SlMemory.h"

inline CSizedStringGen::~CSizedStringGen()
{
	delete[] m_pBuffer;
}
