// The VLC lookup tables (MPEG-2 video, ISO/IEC 13818-2 Annex B), built once at start-up. Each table
// is indexed by the next bits of the stream; an entry gives what the code decodes to and its length
// (how many bits to consume). Several codes share the entries their prefix covers, so the builders
// fill runs of equal entries. The encodings:
//   address increment (MbAddrInc*): increment << 4 | flags | length; the plain tables give each
//     increment's codes in two runs (bit 14 set with the code's length, then length - 1); the B / C
//     variants also carry the macroblock type in bits 11 .. 15 (0x240: no code, 0x23B escape,
//     0x22B stuffing)
//   macroblock type (MbType*), DCT coefficients (Dct*): value << 8 | length
//   motion code (MotionCode*): length << 8 | the code as a signed byte (0x7F: no code)
//   DC size (DcSize*, bytes): size << 4 | length
// The tables share one block at 0x00DF7A98; the decoder reaches them through the pointers at
// 0x00EECDAC (mpvvlc_SetDflPtr) or through copies in its work (mpvvlc_SetupVlc).
#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <string.h>

struct MpvVlcTables
{
	unsigned char dcSizeChrominanceLong[0x400];   // +0x0000 (pointer 0xC)
	unsigned short codedBlockPattern[0x200];      // +0x0400 (pointer 0xD)
	unsigned int intRunLevel[0x80];               // +0x0800 (pointer 0x15)
	unsigned short mbAddrIncC[0x80];              // +0x0A00 (pointer 0x5)
	unsigned short mbTypeB[0x40];                 // +0x0B00 (pointer 0xA)
	unsigned short motionCode[0x80];              // +0x0B80 (pointer 0x10)
	unsigned short mbAddrIncBShort[0x20];         // +0x0C80 (pointer 0x8)
	unsigned short mbAddrIncShort[0x40];          // +0x0CC0 (pointer 0x7)
	unsigned short motionCodeShort[0x20];         // +0x0D40 (pointer 0x2)
	unsigned short mbTypeP[0x20];                 // +0x0D80 (pointer 0x3)
	unsigned char dcSizeLuminance[0x80];          // +0x0DC0 (pointer 0x6)
	unsigned short mbAddrIncCShort[0x20];         // +0x0E40 (pointer 0x4)
	unsigned char dcSizeChrominance[0x80];        // +0x0E80 (pointer 0xE)
	unsigned char dcSizeLuminanceLong[0x400];     // +0x0F00 (pointer 0x12)
	unsigned short mbAddrInc[0x100];              // +0x1300 (pointer 0xF)
	unsigned short mbAddrIncB[0x80];              // +0x1500 (pointer 0x9)
};

extern "C"
{
	MpvVlcTables g_mpvvlc_Tables;                                          // 0x00DF7A98
	// the constant DCT code tables, run << 8 | level, from their first code (mpvvlc_SetDflPtr points
	// g_mpvvlc_Pointers at them)
	extern const short g_mpvvlc_Codes17[0x10] = { 0x1201, 0x1101, 0x1001, 0xF01, 0x306, 0x210, 0x20F, 0x20E, 0x20D, 0x20C, 0x20B, 0x11F, 0x11E, 0x11D, 0x11C, 0x11B };  // 0x00A5E808
	extern const short g_mpvvlc_Codes16[0x10] = { 0x2800, 0x2700, 0x2600, 0x2500, 0x2400, 0x2300, 0x2200, 0x2100, 0x2000, 0xE01, 0xD01, 0xC01, 0xB01, 0xA01, 0x901, 0x801 };  // 0x00A5E828
	extern const short g_mpvvlc_Codes15[0x10] = { 0x1F00, 0x1E00, 0x1D00, 0x1C00, 0x1B00, 0x1A00, 0x1900, 0x1800, 0x1700, 0x1600, 0x1500, 0x1400, 0x1300, 0x1200, 0x1100, 0x1000 };  // 0x00A5E848
	extern const short g_mpvvlc_Codes14[0x10] = { 0x20A, 0x209, 0x305, 0x403, 0x502, 0x701, 0x601, 0xF00, 0xE00, 0xD00, 0xC00, 0x11A, 0x119, 0x118, 0x117, 0x116 };  // 0x00A5E868
	extern const short g_mpvvlc_Codes13[0x10] = { 0xB00, 0x208, 0x304, 0xA00, 0x402, 0x207, 0x115, 0x114, 0x900, 0x113, 0x112, 0x501, 0x303, 0x800, 0x206, 0x111 };  // 0x00A5E888
	extern const short g_mpvvlc_Codes11[0x8] = { 0x110, 0x205, 0x700, 0x302, 0x401, 0x10F, 0x10E, 0x204 };  // 0x00A5E8A8
}

namespace
{
	// table entries as constant expressions
#define VLC(value, length) static_cast<unsigned short>((value) << 8 | (length))
#define MOTION(length, code) static_cast<unsigned short>((length) << 8 | static_cast<unsigned char>(code))
#define DCSIZE(size, length) static_cast<unsigned char>((size) << 4 | (length))

	const unsigned short kNoIncrement = 0x240;
	const unsigned short kEscape = 0x23B;
	const unsigned short kStuffing = 0x22B;
	const unsigned short kNoMotionCode = 0x7F;
}

// The intra run / level table (0x80 words at 0x00DF8298, by the code's next 7 bits): each entry
// holds the code's length (bits 16 ..), the run (bits 8 ..) and the level (bits 0 ..).
extern "C"
{
	void mpvvlc_InitIntRunLevel()
	{
		g_mpvvlc_Tables.intRunLevel[0x00] = 0x0;
		g_mpvvlc_Tables.intRunLevel[0x01] = 0x0;
		g_mpvvlc_Tables.intRunLevel[0x02] = 0x0;
		g_mpvvlc_Tables.intRunLevel[0x03] = 0x0;
		g_mpvvlc_Tables.intRunLevel[0x04] = 0x64040;
		g_mpvvlc_Tables.intRunLevel[0x05] = 0x64040;
		g_mpvvlc_Tables.intRunLevel[0x06] = 0x64040;
		g_mpvvlc_Tables.intRunLevel[0x07] = 0x64040;
		g_mpvvlc_Tables.intRunLevel[0x08] = 0x80202;
		g_mpvvlc_Tables.intRunLevel[0x09] = 0x80202;
		g_mpvvlc_Tables.intRunLevel[0x0A] = 0x80109;
		g_mpvvlc_Tables.intRunLevel[0x0B] = 0x80109;
		g_mpvvlc_Tables.intRunLevel[0x0C] = 0x80400;
		g_mpvvlc_Tables.intRunLevel[0x0D] = 0x80400;
		g_mpvvlc_Tables.intRunLevel[0x0E] = 0x80108;
		g_mpvvlc_Tables.intRunLevel[0x0F] = 0x80108;
		g_mpvvlc_Tables.intRunLevel[0x10] = 0x70107;
		g_mpvvlc_Tables.intRunLevel[0x11] = 0x70107;
		g_mpvvlc_Tables.intRunLevel[0x12] = 0x70107;
		g_mpvvlc_Tables.intRunLevel[0x13] = 0x70107;
		g_mpvvlc_Tables.intRunLevel[0x14] = 0x70106;
		g_mpvvlc_Tables.intRunLevel[0x15] = 0x70106;
		g_mpvvlc_Tables.intRunLevel[0x16] = 0x70106;
		g_mpvvlc_Tables.intRunLevel[0x17] = 0x70106;
		g_mpvvlc_Tables.intRunLevel[0x18] = 0x70201;
		g_mpvvlc_Tables.intRunLevel[0x19] = 0x70201;
		g_mpvvlc_Tables.intRunLevel[0x1A] = 0x70201;
		g_mpvvlc_Tables.intRunLevel[0x1B] = 0x70201;
		g_mpvvlc_Tables.intRunLevel[0x1C] = 0x70105;
		g_mpvvlc_Tables.intRunLevel[0x1D] = 0x70105;
		g_mpvvlc_Tables.intRunLevel[0x1E] = 0x70105;
		g_mpvvlc_Tables.intRunLevel[0x1F] = 0x70105;
		g_mpvvlc_Tables.intRunLevel[0x28] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x29] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x2A] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x2B] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x2C] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x2D] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x2E] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x2F] = 0x60300;
		g_mpvvlc_Tables.intRunLevel[0x30] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x31] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x32] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x33] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x34] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x35] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x36] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x37] = 0x60104;
		g_mpvvlc_Tables.intRunLevel[0x38] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x39] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x3A] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x3B] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x3C] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x3D] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x3E] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x3F] = 0x60103;
		g_mpvvlc_Tables.intRunLevel[0x20] = 0x9010D;
		g_mpvvlc_Tables.intRunLevel[0x21] = 0x90600;
		g_mpvvlc_Tables.intRunLevel[0x22] = 0x9010C;
		g_mpvvlc_Tables.intRunLevel[0x23] = 0x9010B;
		g_mpvvlc_Tables.intRunLevel[0x24] = 0x90203;
		g_mpvvlc_Tables.intRunLevel[0x25] = 0x90301;
		g_mpvvlc_Tables.intRunLevel[0x26] = 0x90500;
		g_mpvvlc_Tables.intRunLevel[0x27] = 0x9010A;
		g_mpvvlc_Tables.intRunLevel[0x40] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x41] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x42] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x43] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x44] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x45] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x46] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x47] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x48] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x49] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x4A] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x4B] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x4C] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x4D] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x4E] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x4F] = 0x50200;
		g_mpvvlc_Tables.intRunLevel[0x50] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x51] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x52] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x53] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x54] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x55] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x56] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x57] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x58] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x59] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x5A] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x5B] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x5C] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x5D] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x5E] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x5F] = 0x50102;
		g_mpvvlc_Tables.intRunLevel[0x60] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x61] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x62] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x63] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x64] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x65] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x66] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x67] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x68] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x69] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x6A] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x6B] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x6C] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x6D] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x6E] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x6F] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x70] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x71] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x72] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x73] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x74] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x75] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x76] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x77] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x78] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x79] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x7A] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x7B] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x7C] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x7D] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x7E] = 0x40101;
		g_mpvvlc_Tables.intRunLevel[0x7F] = 0x40101;
	}
}  // extern "C"

extern "C"
{
	// macroblock_address_increment, plain: the long table (11-bit codes and shorter, 0x100 entries)
	// and the short one (0x40 entries)
	void mpvvlc_InitMbAddrIncTables()
	{
		unsigned short* entry = g_mpvvlc_Tables.mbAddrInc;
		for (int i = 0; i < 0x30; ++i)
		{
			entry[i] = kNoIncrement;
		}
		entry[0x10] = entry[0x11] = kEscape;
		entry[0x1E] = entry[0x1F] = kStuffing;
		entry += 0x30;
		for (int increment = 0x21; increment >= 0x16; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 13);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 12);
		}
		for (int increment = 0x15; increment >= 0x10; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 12);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 12);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 11);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 11);
		}
		for (int increment = 0xF; increment >= 10; --increment)
		{
			for (int i = 0; i < 8; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 10);
			}
			for (int i = 0; i < 8; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 9);
			}
		}
		for (int increment = 9; increment >= 8; --increment)
		{
			for (int i = 0; i < 16; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 9);
			}
			for (int i = 0; i < 16; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 8);
			}
		}

		entry = g_mpvvlc_Tables.mbAddrIncShort;
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = kNoIncrement;
		}
		for (int increment = 7; increment >= 6; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 7);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 6);
		}
		for (int increment = 5; increment >= 4; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 6);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 6);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 5);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 5);
		}
		for (int increment = 3; increment >= 2; --increment)
		{
			for (int i = 0; i < 4; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x4400 | 5);
			}
			for (int i = 0; i < 4; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x0400 | 4);
			}
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = static_cast<unsigned short>(1 << 4 | 0x4400 | 3);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = static_cast<unsigned short>(1 << 4 | 0x0400 | 2);
		}
	}

	// macroblock_address_increment with the macroblock type, B variant
	void mpvvlc_InitMbAddrIncTablesB()
	{
		unsigned short* entry = g_mpvvlc_Tables.mbAddrIncB;
		for (int i = 0; i < 24; ++i)
		{
			entry[i] = kNoIncrement;
		}
		entry[8] = kEscape;
		entry[15] = kStuffing;
		entry += 24;
		for (int increment = 0x21; increment >= 0x16; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x000B);
		}
		for (int increment = 0x15; increment >= 0x10; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x000A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA80B);
		}
		for (int increment = 0xF; increment >= 10; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0008);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA00B);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x880A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x880A);
			for (int i = 0; i < 4; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0xA809);
			}
		}
		for (int increment = 9; increment >= 8; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0007);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0007);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA00A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA00A);
			for (int i = 0; i < 4; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0x8809);
			}
			for (int i = 0; i < 8; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0xA808);
			}
		}

		entry = g_mpvvlc_Tables.mbAddrIncBShort;
		*entry++ = kNoIncrement;
		*entry++ = kNoIncrement;
		for (int increment = 7; increment >= 6; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0005);
		}
		for (int increment = 5; increment >= 4; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0004);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA805);
		}
		for (int increment = 3; increment >= 2; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0003);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x8805);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA804);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA804);
		}
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x0001);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x0001);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0xA004);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0xA004);
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = static_cast<unsigned short>(1 << 4 | 0x8803);
		}
		for (int i = 0; i < 8; ++i)
		{
			*entry++ = static_cast<unsigned short>(1 << 4 | 0xA802);
		}
	}

	// macroblock_address_increment with the macroblock type, C variant
	void mpvvlc_InitMbAddrIncTablesC()
	{
		unsigned short* entry = g_mpvvlc_Tables.mbAddrIncC;
		for (int i = 0; i < 24; ++i)
		{
			entry[i] = kNoIncrement;
		}
		entry[8] = kEscape;
		entry[15] = kStuffing;
		entry += 24;
		for (int increment = 0x21; increment >= 0x16; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x000B);
		}
		for (int increment = 0x15; increment >= 0x10; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x000A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x000A);
		}
		for (int increment = 0xF; increment >= 10; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0008);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0008);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x900B);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x980B);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xB00A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xB00A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xB80A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xB80A);
		}
		for (int increment = 9; increment >= 8; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0007);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0007);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA00B);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xA80B);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x900A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x900A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x980A);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x980A);
			for (int i = 0; i < 4; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0xB009);
			}
			for (int i = 0; i < 4; ++i)
			{
				*entry++ = static_cast<unsigned short>(increment << 4 | 0xB809);
			}
		}

		entry = g_mpvvlc_Tables.mbAddrIncCShort;
		*entry++ = kNoIncrement;
		*entry++ = kNoIncrement;
		for (int increment = 7; increment >= 6; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0005);
		}
		for (int increment = 5; increment >= 4; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0004);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0004);
		}
		for (int increment = 3; increment >= 2; --increment)
		{
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0003);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0x0003);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xB005);
			*entry++ = static_cast<unsigned short>(increment << 4 | 0xB805);
		}
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x0001);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x0001);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0xA005);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0xA805);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x9004);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x9004);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x9804);
		*entry++ = static_cast<unsigned short>(1 << 4 | 0x9804);
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = static_cast<unsigned short>(1 << 4 | 0xB003);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = static_cast<unsigned short>(1 << 4 | 0xB803);
		}
	}

	// macroblock_type, P pictures (Table B-3, 5-bit index)
	void mpvvlc_InitMbTypeP()
	{
		unsigned short* entry = g_mpvvlc_Tables.mbTypeP;
		*entry++ = VLC(0x11, 6);
		*entry++ = VLC(0x12, 5);
		*entry++ = VLC(0x1A, 5);
		*entry++ = VLC(0x01, 5);
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = VLC(0x08, 3);
		}
		for (int i = 0; i < 8; ++i)
		{
			*entry++ = VLC(0x02, 2);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = VLC(0x0A, 1);
		}
	}

	// macroblock_type, B pictures (Table B-4, 6-bit index; the first entry: no code)
	void mpvvlc_InitMbTypeB()
	{
		unsigned short* entry = g_mpvvlc_Tables.mbTypeB;
		*entry++ = VLC(0x1F, 0);
		*entry++ = VLC(0x11, 6);
		*entry++ = VLC(0x16, 6);
		*entry++ = VLC(0x1A, 6);
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = VLC(0x1E, 5);
		}
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = VLC(0x01, 5);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = VLC(0x08, 4);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = VLC(0x0A, 4);
		}
		for (int i = 0; i < 8; ++i)
		{
			*entry++ = VLC(0x04, 3);
		}
		for (int i = 0; i < 8; ++i)
		{
			*entry++ = VLC(0x06, 3);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = VLC(0x0C, 2);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = VLC(0x0E, 2);
		}
	}

	// motion_code (Table B-10): the long table (codes of 7 to 11 bits, 0x80 entries) and the short one
	// (up to 5 bits, 0x20 entries); each code's run comes for +code, then -code
	void mpvvlc_InitMotionCode()
	{
		unsigned short* entry = g_mpvvlc_Tables.motionCode;
		for (int i = 0; i < 24; ++i)
		{
			*entry++ = kNoMotionCode;
		}
		for (int code = 16; code > 10; --code)
		{
			*entry++ = MOTION(11, code);
			*entry++ = MOTION(11, -code);
		}
		for (int code = 10; code > 7; --code)
		{
			for (int i = 0; i < 2; ++i)
			{
				*entry++ = MOTION(10, code);
			}
			for (int i = 0; i < 2; ++i)
			{
				*entry++ = MOTION(10, -code);
			}
		}
		for (int code = 7; code > 4; --code)
		{
			for (int i = 0; i < 8; ++i)
			{
				*entry++ = MOTION(8, code);
			}
			for (int i = 0; i < 8; ++i)
			{
				*entry++ = MOTION(8, -code);
			}
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = MOTION(7, 4);
		}
		for (int i = 0; i < 16; ++i)
		{
			entry[i] = MOTION(7, -4);
		}

		entry = g_mpvvlc_Tables.motionCodeShort;
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = kNoMotionCode;
		}
		*entry++ = MOTION(5, 3);
		*entry++ = MOTION(5, -3);
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = MOTION(4, 2);
		}
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = MOTION(4, -2);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = MOTION(3, 1);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = MOTION(3, -1);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = MOTION(1, 0);
		}
	}

	// dct_dc_size_luminance (Table B-12), the 7-bit table
	void mpvvlc_InitDcSizY()
	{
		unsigned char* entry = g_mpvvlc_Tables.dcSizeLuminance;
		for (int i = 0; i < 32; ++i)
		{
			*entry++ = DCSIZE(1, 2);
		}
		for (int i = 0; i < 32; ++i)
		{
			*entry++ = DCSIZE(2, 2);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = DCSIZE(0, 3);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = DCSIZE(3, 3);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = DCSIZE(4, 3);
		}
		for (int i = 0; i < 8; ++i)
		{
			*entry++ = DCSIZE(5, 4);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = DCSIZE(6, 5);
		}
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = DCSIZE(7, 6);
		}
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = DCSIZE(8, 7);
		}
	}

	// dct_dc_size_chrominance (Table B-13), the 7-bit table
	void mpvvlc_InitDcSizC()
	{
		unsigned char* entry = g_mpvvlc_Tables.dcSizeChrominance;
		for (int i = 0; i < 32; ++i)
		{
			*entry++ = DCSIZE(0, 2);
		}
		for (int i = 0; i < 32; ++i)
		{
			*entry++ = DCSIZE(1, 2);
		}
		for (int i = 0; i < 32; ++i)
		{
			*entry++ = DCSIZE(2, 2);
		}
		for (int i = 0; i < 16; ++i)
		{
			*entry++ = DCSIZE(3, 3);
		}
		for (int i = 0; i < 8; ++i)
		{
			*entry++ = DCSIZE(4, 4);
		}
		for (int i = 0; i < 4; ++i)
		{
			*entry++ = DCSIZE(5, 5);
		}
		for (int i = 0; i < 2; ++i)
		{
			*entry++ = DCSIZE(6, 6);
		}
		*entry++ = DCSIZE(7, 7);
		*entry++ = DCSIZE(8, 8);
	}

	// dct_dc_size_luminance, the 10-bit table (sizes up to 11)
	void mpvvlc2_InitDcSizY()
	{
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong, DCSIZE(1, 2), 0x100);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x100, DCSIZE(2, 2), 0x100);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x200, DCSIZE(0, 3), 0x80);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x280, DCSIZE(3, 3), 0x80);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x300, DCSIZE(4, 3), 0x80);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x380, DCSIZE(5, 4), 0x40);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x3C0, DCSIZE(6, 5), 0x20);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x3E0, DCSIZE(7, 6), 0x10);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x3F0, DCSIZE(8, 7), 8);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x3F8, DCSIZE(9, 8), 4);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x3FC, DCSIZE(10, 9), 2);
		memset(g_mpvvlc_Tables.dcSizeLuminanceLong + 0x3FE, DCSIZE(11, 9), 2);
	}

	// dct_dc_size_chrominance, the 10-bit table (sizes up to 11)
	void mpvvlc2_InitDcSizC()
	{
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong, DCSIZE(0, 2), 0x100);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x100, DCSIZE(1, 2), 0x100);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x200, DCSIZE(2, 2), 0x100);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x300, DCSIZE(3, 3), 0x80);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x380, DCSIZE(4, 4), 0x40);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3C0, DCSIZE(5, 5), 0x20);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3E0, DCSIZE(6, 6), 0x10);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3F0, DCSIZE(7, 7), 8);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3F8, DCSIZE(8, 8), 4);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3FC, DCSIZE(9, 9), 2);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3FE, DCSIZE(10, 10), 1);
		memset(g_mpvvlc_Tables.dcSizeChrominanceLong + 0x3FF, DCSIZE(11, 10), 1);
	}

	// the DCT coefficient table's first 0x40 entries (the longest codes); returns where it ends
	unsigned short* mpvvlc_InitDctTableLong(unsigned short* table)
	{
		*table++ = static_cast<unsigned short>(0);
		*table++ = static_cast<unsigned short>(0);
		*table++ = VLC(0xE7, 9);
		*table++ = VLC(0xDB, 9);
		*table++ = VLC(0xFB, 9);
		*table++ = VLC(0xF7, 9);
		*table++ = VLC(0xEF, 9);
		*table++ = VLC(0xDF, 9);
		*table++ = VLC(0xBA, 8);
		*table++ = VLC(0xBA, 8);
		*table++ = VLC(0xB6, 8);
		*table++ = VLC(0xB6, 8);
		*table++ = VLC(0xAE, 8);
		*table++ = VLC(0xAE, 8);
		*table++ = VLC(0x9E, 8);
		*table++ = VLC(0x9E, 8);
		*table++ = VLC(0x79, 8);
		*table++ = VLC(0x79, 8);
		*table++ = VLC(0x75, 8);
		*table++ = VLC(0x75, 8);
		*table++ = VLC(0x6D, 8);
		*table++ = VLC(0x6D, 8);
		*table++ = VLC(0x5D, 8);
		*table++ = VLC(0x5D, 8);
		*table++ = VLC(0xA6, 8);
		*table++ = VLC(0xA6, 8);
		*table++ = VLC(0x9A, 8);
		*table++ = VLC(0x9A, 8);
		*table++ = VLC(0x65, 8);
		*table++ = VLC(0x65, 8);
		*table++ = VLC(0x59, 8);
		*table++ = VLC(0x59, 8);
		*table++ = VLC(0xEB, 8);
		*table++ = VLC(0xEB, 8);
		*table++ = VLC(0xD7, 8);
		*table++ = VLC(0xD7, 8);
		*table++ = VLC(0xF3, 8);
		*table++ = VLC(0xF3, 8);
		*table++ = VLC(0xCF, 8);
		*table++ = VLC(0xCF, 8);
		*table++ = VLC(0xAA, 8);
		*table++ = VLC(0xAA, 8);
		*table++ = VLC(0x96, 8);
		*table++ = VLC(0x96, 8);
		*table++ = VLC(0xB2, 8);
		*table++ = VLC(0xB2, 8);
		*table++ = VLC(0x8E, 8);
		*table++ = VLC(0x8E, 8);
		*table++ = VLC(0x69, 8);
		*table++ = VLC(0x69, 8);
		*table++ = VLC(0x55, 8);
		*table++ = VLC(0x55, 8);
		*table++ = VLC(0x71, 8);
		*table++ = VLC(0x71, 8);
		*table++ = VLC(0x4D, 8);
		*table++ = VLC(0x4D, 8);
		*table++ = VLC(0xE3, 8);
		*table++ = VLC(0xE3, 8);
		*table++ = VLC(0xD3, 8);
		*table++ = VLC(0xD3, 8);
		*table++ = VLC(0xCB, 8);
		*table++ = VLC(0xCB, 8);
		*table++ = VLC(0xC7, 8);
		*table++ = VLC(0xC7, 8);
		return table;
	}

	// the rest of the DCT coefficient table (0x1C0 entries); returns where it ends
	unsigned short* mpvvlc_InitDctTable(unsigned short* table)
	{
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0xA2, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x92, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x8A, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x86, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x61, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x51, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x49, 7);
		}
		for (int i = 0; i < 4; ++i)
		{
			*table++ = VLC(0x45, 7);
		}
		for (int i = 0; i < 8; ++i)
		{
			*table++ = VLC(0xFF, 6);
		}
		for (int i = 0; i < 8; ++i)
		{
			*table++ = VLC(0xC3, 6);
		}
		for (int i = 0; i < 8; ++i)
		{
			*table++ = VLC(0x24, 6);
		}
		for (int i = 0; i < 8; ++i)
		{
			*table++ = VLC(0x18, 6);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0xBE, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x82, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x7D, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x41, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x38, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x34, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x2C, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x1C, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x28, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x14, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x30, 5);
		}
		for (int i = 0; i < 16; ++i)
		{
			*table++ = VLC(0x0C, 5);
		}
		for (int i = 0; i < 32; ++i)
		{
			*table++ = VLC(0x20, 4);
		}
		for (int i = 0; i < 32; ++i)
		{
			*table++ = VLC(0x10, 4);
		}
		for (int i = 0; i < 32; ++i)
		{
			*table++ = VLC(0x08, 4);
		}
		for (int i = 0; i < 32; ++i)
		{
			*table++ = VLC(0x04, 4);
		}
		for (int i = 0; i < 64; ++i)
		{
			*table++ = VLC(0x3C, 3);
		}
		return table;
	}

	// the tables' addresses kept for the decoder (0x00EECDAC ..; the constant tables at 0x00A5E808)
	void mpvvlc_SetDflPtr()
	{
		MpvVlcTables& t = g_mpvvlc_Tables;
		MpvVlcPointers& p = g_mpvvlc_Pointers;
		p.mbAddrInc = t.mbAddrInc;
		p.mbAddrIncShort = t.mbAddrIncShort;
		p.mbAddrIncB = t.mbAddrIncB;
		p.mbAddrIncBShort = t.mbAddrIncBShort;
		p.mbAddrIncC = t.mbAddrIncC;
		p.mbAddrIncCShort = t.mbAddrIncCShort;
		p.mbTypeP = t.mbTypeP;
		p.mbTypeB = t.mbTypeB;
		p.motionCode = t.motionCode;
		p.motionCodeShort = t.motionCodeShort;
		p.codedBlockPattern = t.codedBlockPattern;
		p.dcSizeLuminance = t.dcSizeLuminance;
		p.dcSizeChrominance = t.dcSizeChrominance;
		p.dcSizeLuminanceLong = t.dcSizeLuminanceLong;
		p.dcSizeChrominanceLong = t.dcSizeChrominanceLong;
		p.codes17 = g_mpvvlc_Codes17;
		p.codes16 = g_mpvvlc_Codes16;
		p.codes15 = g_mpvvlc_Codes15;
		p.codes14 = g_mpvvlc_Codes14;
		p.codes13 = g_mpvvlc_Codes13;
		p.codes11 = g_mpvvlc_Codes11;
		p.intRunLevel = t.intRunLevel;
	}

	// The tables the decoder reads most copied into its work, downwards from the address given (the
	// pointers then point at the copies); each returns where its copies start.
	unsigned char* mpvvlc_SetVlcRunLevel(unsigned char* top)
	{
		top -= sizeof(g_mpvvlc_Tables.intRunLevel);
		g_mpvvlc_Pointers.intRunLevel = reinterpret_cast<const unsigned int*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.intRunLevel, sizeof(g_mpvvlc_Tables.intRunLevel) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Codes11);
		g_mpvvlc_Pointers.codes11 = reinterpret_cast<const short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Codes11, sizeof(g_mpvvlc_Codes11) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Codes13);
		g_mpvvlc_Pointers.codes13 = reinterpret_cast<const short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Codes13, sizeof(g_mpvvlc_Codes13) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Codes14);
		g_mpvvlc_Pointers.codes14 = reinterpret_cast<const short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Codes14, sizeof(g_mpvvlc_Codes14) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Codes15);
		g_mpvvlc_Pointers.codes15 = reinterpret_cast<const short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Codes15, sizeof(g_mpvvlc_Codes15) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Codes16);
		g_mpvvlc_Pointers.codes16 = reinterpret_cast<const short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Codes16, sizeof(g_mpvvlc_Codes16) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Codes17);
		g_mpvvlc_Pointers.codes17 = reinterpret_cast<const short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Codes17, sizeof(g_mpvvlc_Codes17) / sizeof(unsigned int));
		return top;
	}

	unsigned char* mpvvlc_SetVlcDcSiz(unsigned char* top)
	{
		top -= sizeof(g_mpvvlc_Tables.dcSizeLuminance);
		g_mpvvlc_Pointers.dcSizeLuminance = reinterpret_cast<const unsigned char*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.dcSizeLuminance, sizeof(g_mpvvlc_Tables.dcSizeLuminance) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Tables.dcSizeChrominance);
		g_mpvvlc_Pointers.dcSizeChrominance = reinterpret_cast<const unsigned char*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.dcSizeChrominance, sizeof(g_mpvvlc_Tables.dcSizeChrominance) / sizeof(unsigned int));
		return top;
	}

	unsigned char* mpvvlc_SetVlcMotion(unsigned char* top)
	{
		top -= sizeof(g_mpvvlc_Tables.motionCode);
		g_mpvvlc_Pointers.motionCode = reinterpret_cast<const unsigned short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.motionCode, sizeof(g_mpvvlc_Tables.motionCode) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Tables.motionCodeShort);
		g_mpvvlc_Pointers.motionCodeShort = reinterpret_cast<const unsigned short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.motionCodeShort, sizeof(g_mpvvlc_Tables.motionCodeShort) / sizeof(unsigned int));
		return top;
	}

	unsigned char* mpvvlc_SetVlcMbType(unsigned char* top)
	{
		top -= sizeof(g_mpvvlc_Tables.mbTypeP);
		g_mpvvlc_Pointers.mbTypeP = reinterpret_cast<const unsigned short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.mbTypeP, sizeof(g_mpvvlc_Tables.mbTypeP) / sizeof(unsigned int));
		top -= sizeof(g_mpvvlc_Tables.mbTypeB);
		g_mpvvlc_Pointers.mbTypeB = reinterpret_cast<const unsigned short*>(top);
		UTY_MemcpyDword(top, g_mpvvlc_Tables.mbTypeB, sizeof(g_mpvvlc_Tables.mbTypeB) / sizeof(unsigned int));
		return top;
	}

	void mpvvlc_InitMbAddrIncAll()
	{
		mpvvlc_InitMbAddrIncTables();
		mpvvlc_InitMbAddrIncTablesB();
		mpvvlc_InitMbAddrIncTablesC();
	}

	void mpvvlc_InitMbTypes()
	{
		mpvvlc_InitMbTypeP();
		mpvvlc_InitMbTypeB();
	}

	// the DCT coefficient table: its longest codes, then the rest
	void mpvvlc_InitDctTables()
	{
		mpvvlc_InitDctTable(mpvvlc_InitDctTableLong(g_mpvvlc_Tables.codedBlockPattern));
	}

	void mpvvlc_InitRunLevel()
	{
		mpvvlc_InitIntRunLevel();
	}

	void mpvvlc_InitDcSiz()
	{
		mpvvlc_InitDcSizY();
		mpvvlc_InitDcSizC();
		mpvvlc2_InitDcSizY();
		mpvvlc2_InitDcSizC();
	}

	// the copies fill the work's first 0x5B0 bytes, from its end down
	void mpvvlc_SetupVlc(MpvVlcWorkCopy* work)
	{
		unsigned char* top = reinterpret_cast<unsigned char*>(work + 1);
		top = mpvvlc_SetVlcRunLevel(top);
		top = mpvvlc_SetVlcDcSiz(top);
		top = mpvvlc_SetVlcMotion(top);
		mpvvlc_SetVlcMbType(top);
	}

	// the VLC tables built (and copied into the work given, when there is one); the shared work is
	// passed along but not used
	void MPVVLC_Init(MpvVlcWorkCopy* work, MpvSharedWork*)
	{
		mpvvlc_InitMbAddrIncAll();
		mpvvlc_InitMbTypes();
		mpvvlc_InitMotionCode();
		mpvvlc_InitDctTables();
		mpvvlc_InitDcSiz();
		mpvvlc_InitRunLevel();
		mpvvlc_SetDflPtr();
		if (work != 0)
		{
			mpvvlc_SetupVlc(work);
		}
	}
}  // extern "C"
