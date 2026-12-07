#pragma once
// Hand-written: where SlXML's savers write their text. Without a buffer they only count its length.
// The name comes from the map; the members are descriptive.

class SlXMLFileSaver
{
public:
	unsigned int m_totalLength;     // +0x00
	char* m_pBuffer;                // +0x04
	unsigned int m_writePosition;   // +0x08

	// the text appended; without a buffer only its length is counted
	void WriteString(const char* text);
};
