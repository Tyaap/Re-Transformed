#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

class SlXMLAttribute;

class SlXMLFileLoader
{
public:
	unsigned int ReadBytes(unsigned char* buffer, unsigned int count);
	SlXMLFileLoader();  // 0x00429FF0
	SlXMLFileLoader(const unsigned char* data, unsigned int size);  // 0x0042A030
	~SlXMLFileLoader();  // 0x0042A0C0
	SlXMLAttribute* FindAttribute(const char* name, unsigned int recurse);  // 0x0042A180
	void LoadFile(const unsigned char* data, unsigned int size);  // 0x0042A330
	bool ReadAttributeName();  // 0x0042A490
	bool Parse(SlXMLAttribute* attribute, unsigned int depth);  // 0x0042A610
	bool ReadAttribute();  // 0x0042A740

	SlStringT<char> m_value; // +0x0
	SlStringT<char> m_tag; // +0x20
	SlCoreArray<SlXMLAttribute*> m_roots; // +0x40
	const unsigned char* m_pData; // +0x4C
	unsigned int m_size; // +0x50
	unsigned int m_position; // +0x54
};
