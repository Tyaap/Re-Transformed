#pragma once

// SlCore.cpp: its free functions
int SlLowestBit_Slow(unsigned int value);  // 0x00602DC0
int SlHighestBit_Slow(unsigned int value);  // 0x00602D80

class SlFallBackHeader
{
public:
	unsigned int GetExpectedSignature();  // 0x00602E00
	static SlFallBackHeader* Create(void* block, unsigned int, unsigned int alignment, unsigned int flags);  // 0x00602E90

	unsigned int m_alignAndFlags; // +0x0
	unsigned int m_dataOffset; // +0x4
	unsigned int m_signature; // +0x8
};
