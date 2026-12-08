// CRI MPV: the start code delimiter (the start code class table).
//
// Every name is a descriptive guess, as are the
// parameter lists.
#include "CriApi.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>

extern "C"
{
	extern const unsigned char g_crivmpv_StartCodeClass[0x100];  // 0x00A5D310
}

extern "C"
{
	// the class of each start code (00 00 01 xx): picture 4, the first slice row (code 01) 3, slices 1, user data
	// 0x20, sequence 0x40, extension 0x10, sequence end 0x80, group 8
	void mpvdeli_MakeStartCodeTable(unsigned char* table)
	{
		for (unsigned int i = 0; i < 0x100; ++i)
		{
			const unsigned int code = i | 0x100;
			unsigned char value;
			if (code == 0x100)
			{
				value = 4;
			}
			else if (code == 0x101)
			{
				value = 3;
			}
			else if (code - 0x102 <= 0xAD)
			{
				value = 1;
			}
			else if (code == 0x1B2)
			{
				value = 0x20;
			}
			else if (code == 0x1B3)
			{
				value = 0x40;
			}
			else if (code == 0x1B5)
			{
				value = 0x10;
			}
			else if (code == 0x1B7)
			{
				value = 0x80;
			}
			else
			{
				value = code == 0x1B8 ? 8 : 0;
			}
			table[i] = value;
		}
	}

	// the start code table checked against the one built (it must be the same)
	void mpvdeli_CheckStartCodeTable()
	{
		unsigned char table[0x100];
		mpvdeli_MakeStartCodeTable(table);
		if (memcmp(table, g_crivmpv_StartCodeClass, 0x100) == 0)
		{
			return;
		}
		for (;;)
		{
		}
	}

	// the class of the start code at the data (00 00 01 xx), or 0
	int MPV_CheckDelim(const unsigned char* data)
	{
		if ((data[0] << 16 | data[1] << 8 | data[2]) != 1)
		{
			return 0;
		}
		return g_crivmpv_StartCodeClass[data[3]];
	}

	// the first start code (00 00 01 xx) whose class has a bit of the mask
	const unsigned char* MPV_SearchDelim(const unsigned char* data, int len, int mask)
	{
		unsigned int last = 0xFFFFFF00;
		for (int i = 0; i < len; ++i)
		{
			if (last == 0x100 && (g_crivmpv_StartCodeClass[data[i]] & mask) != 0)
			{
				return data + i - 3;
			}
			last = (data[i] | last) << 8;
		}
		return 0;
	}
}  // extern "C"
