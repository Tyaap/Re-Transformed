#pragma once

// SlCore.cpp: its free functions
int SlLowestBit_Slow(unsigned int value);   // 0x00602DC0
int SlHighestBit_Slow(unsigned int value);  // 0x00602D80

class SlFallBackHeader
{
public:
    unsigned int GetExpectedSignature();  // 0x00602E00 (a member: both callers pass the header as this)
    static SlFallBackHeader* Create(void*, unsigned int, unsigned int, unsigned int);  // 0x00602E90

    unsigned int m_alignAndFlags; // +0x0
    unsigned int m_dataOffset; // +0x4
    unsigned int m_signature; // +0x8
};
