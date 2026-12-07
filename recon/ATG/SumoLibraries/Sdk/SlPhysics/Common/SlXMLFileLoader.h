#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

class SlXMLAttribute;

class SlXMLFileLoader
{
public:
    unsigned int ReadBytes(unsigned char *buffer, unsigned int count);  // Defined in the class body.
    SlXMLFileLoader();  // 0x00429FF0
    SlXMLFileLoader(const unsigned char*, unsigned int);  // 0x0042A030
    ~SlXMLFileLoader();  // 0x0042A0C0
    SlXMLAttribute * FindAttribute(const char*, unsigned int);  // 0x0042A180 [callgraph2]
    void LoadFile(const unsigned char*, unsigned int);  // 0x0042A330 [callgraph2]
    bool ReadAttributeName();  // 0x0042A490 [file-fp]
    bool Parse(SlXMLAttribute*, unsigned int);  // 0x0042A610 [scored]
    bool ReadValue();  // 0x0042A740

    SlStringT<char> m_value; // +0x0
    SlStringT<char> m_tag; // +0x20
    SlCoreArray<SlXMLAttribute *> m_roots; // +0x40
    const unsigned char * m_pData; // +0x4C
    unsigned int m_size; // +0x50
    unsigned int m_position; // +0x54
};
