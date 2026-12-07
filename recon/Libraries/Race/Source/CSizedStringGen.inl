#pragma once
// Hand-written. CSizedStringGen's destructor (0x004968C0) frees its buffer with delete[] and is inlined
// into the destructors of the classes that hold one (the HUD game-mode objects, e.g. 0x00713790);
// files that destroy a CSizedStringGen include this.
#include "CSizedStringGen.h"
#include "SlMemory/Common/SlMemory.h"

inline CSizedStringGen::~CSizedStringGen()
{
	delete[] m_pBuffer;
}
