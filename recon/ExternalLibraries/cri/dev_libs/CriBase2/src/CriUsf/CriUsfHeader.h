#pragma once
#include <stddef.h>
// Hand-written. A USF chunk's header as criUsfCmn_ParseUsfHeaderStd (cri_usfcmn.cpp) reads it
// from the big-endian chunk (0x24 bytes): its ID, its size (after these 8 bytes), the header's
// size, the padding at its end, the channel, the type (low 2 bits of byte 0xF; 0 data, 1 header,
// 2 end, ...), its high bits, then four words (the time and its unit first, as the players use
// them).
struct CriUsfHeader
{
	unsigned int m_id;
	unsigned int m_size;
	unsigned char m_unknown8;
	unsigned char m_headerSize;
	unsigned short m_padding;
	union
	{
		struct
		{
			unsigned char m_channel;
			unsigned char m_unknownD;
			unsigned char m_unknownE;
			unsigned char m_type;
		};
		unsigned int m_channelWord;  // the four bytes as one word (what the header callback is given)
	};
	unsigned char m_unknown10;  // the high bits of byte 0xF
	unsigned char m_unused11[3];
	unsigned int m_time;
	unsigned int m_timeUnit;
	unsigned int m_unknown1C;
	unsigned int m_unknown20;
};

// a USF chunk's payload (criUsfCmn_GetContents): where it starts and its size
struct CriUsfContents
{
	const unsigned char* m_data;
	int m_size;
};

// a subtitle chunk's payload: its channel, time unit, time and duration, then the text
// (crimvply_GetContents reads it; the three times are sign-extended to 64 bits)
struct CriUsfSubtitle
{
	unsigned int m_channel;             // +0x00
	int m_timeUnit;                     // +0x04
	int m_time;                         // +0x08
	int m_duration;                     // +0x0C
	unsigned int m_size;                // +0x10
	unsigned char m_text[1];            // +0x14 (m_size bytes)
};

extern "C" unsigned int criUsfCmn_ParseUsfHeaderStd(const unsigned char* data, unsigned int len, CriUsfHeader* header);  // 0x00901525 (cri_usfcmn.cpp)
