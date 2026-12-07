// CRI MPV: the block decoder.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <string.h>

extern "C"
{
	void DCT_FsriInitScanTbl(const signed char* coefficients, unsigned char* positions);   // 0x009109D0
	extern const unsigned int g_mpvbdec_CodeMasks[8] = { 0x7FFFFFFFu, 0x1FFF3FFFu, 0x7FF0FFFu, 0x1FF03FFu, 0x7F00FFu, 0x1F003Fu, 0x7000Fu, 0x10003u };                       // 0x00A5E968
	// The scan orders the block decoder uses: each table is one of the two standard orders passed through the
	// block position map, and its companion the inverse.
	extern const signed char g_mpvbdec_ZigzagScan[0x40] = {
		0, 1, 8, 16, 9, 2, 3, 10,
		17, 24, 32, 25, 18, 11, 4, 5,
		12, 19, 26, 33, 40, 48, 41, 34,
		27, 20, 13, 6, 7, 14, 21, 28,
		35, 42, 49, 56, 57, 50, 43, 36,
		29, 22, 15, 23, 30, 37, 44, 51,
		58, 59, 52, 45, 38, 31, 39, 46,
		53, 60, 61, 54, 47, 55, 62, 63
	};                    // 0x00A5E988
	extern const signed char g_mpvbdec_AlternateScan[0x40] = {
		8, 16, 19, 22, 26, 27, 29, 34,
		16, 16, 22, 24, 27, 29, 34, 37,
		19, 22, 26, 27, 29, 34, 34, 38,
		22, 22, 26, 27, 29, 34, 37, 40,
		22, 26, 27, 29, 32, 35, 40, 48,
		26, 27, 29, 32, 35, 40, 48, 58,
		26, 27, 29, 34, 38, 46, 56, 69,
		27, 29, 35, 38, 46, 56, 69, 83
	};                 // 0x00A5E9C8
	extern const unsigned char g_mpvbdec_CodeLengths[0x20] =
	{
		5, 4, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	};    // 0x00A5EA08
	extern const unsigned char* g_mpvhdec_ZigzagTables[];                   // 0x00EECD90
	extern const unsigned char* g_mpvhdec_IntraMatrices[];                  // 0x00EECDA0

	const MpvBlockDecodeFn* g_mpvbdec_Tables[3];                                // 0x00EECD80
	unsigned char g_mpvbdec_InverseZigzag[0x40];                     // 0x00DFD318
	unsigned char g_mpvbdec_InverseAlternate[0x40];                  // 0x00DFD358

	// the block decoder's tables for the picture's coding
	void MPVBDEC_StartFrame(MpvDecoder* dec)
	{
		int mode = dec->m_cond.m_mode;
		if (mode == 0)
		{
			mode = 1;
		}
		const MpvBlockDecodeFn* const tables = g_mpvbdec_Tables[mode];
		if (dec->m_timing0 != 8)
		{
			MpvBlockDecodeFn table;
			if (dec->m_dcPrecision == 0)
			{
				table = tables[0];
			}
			else
			{
				table = tables[1];
			}
			dec->m_decodeIntraBlock = table;
			dec->m_decodeInterBlock = tables[2];
			dec->m_unknown1644 = 0;
		}
		if (dec->m_dcPrecision == 0)
		{
			dec->m_dcTableLuma = g_mpvvlc_Pointers.dcSizeLuminance;
			dec->m_dcTableChroma = g_mpvvlc_Pointers.dcSizeChrominance;
			return;
		}
		dec->m_dcTableLuma = g_mpvvlc_Pointers.dcSizeLuminanceLong;
		dec->m_dcTableChroma = g_mpvvlc_Pointers.dcSizeChrominanceLong;
	}

	static void mpvbdec_MakeTable(unsigned char* table, const signed char* positions, unsigned char* inverse)
	{
		for (int i = 0; i < 0x40; ++i)
		{
			table[i] = positions[g_mpvbdec_ZigzagScan[i]];
			inverse[positions[i]] = g_mpvbdec_AlternateScan[i];
		}
	}

	// the block decoder's code masks, code lengths and coefficient lookup, longest codes first (each
	// table from before its first code: the index keeps the code's leading bits)
	void mpvbdec_SetupIxa(MpvSharedWork* shared)
	{
		UTY_MemcpyDword(shared->m_dcCodeMasks, g_mpvbdec_CodeMasks, 8);
		memcpy(shared->m_codeLengths, g_mpvbdec_CodeLengths, sizeof(g_mpvbdec_CodeLengths));
		shared->m_vlcSteps[0].m_table = g_mpvvlc_Pointers.codes11 - 8;
		shared->m_vlcSteps[0].m_shift = 0x15;
		shared->m_vlcSteps[1].m_table = g_mpvvlc_Pointers.codes13 - 0x10;
		shared->m_vlcSteps[1].m_shift = 0x13;
		shared->m_vlcSteps[2].m_table = g_mpvvlc_Pointers.codes14 - 0x10;
		shared->m_vlcSteps[2].m_shift = 0x12;
		shared->m_vlcSteps[3].m_table = g_mpvvlc_Pointers.codes15 - 0x10;
		shared->m_vlcSteps[3].m_shift = 0x11;
		shared->m_vlcSteps[4].m_table = g_mpvvlc_Pointers.codes16 - 0x10;
		shared->m_vlcSteps[4].m_shift = 0x10;
		shared->m_vlcSteps[5].m_table = g_mpvvlc_Pointers.codes17 - 0x10;
		shared->m_vlcSteps[5].m_shift = 0xF;
	}

	void mpvbdec_InitZigzagTable(MpvSharedWork* shared)
	{
		signed char identity[0x40];
		signed char transformed[0x40];
		for (int i = 0; i < 0x40; ++i)
		{
			identity[i] = static_cast<signed char>(i);
		}
		mpvbdec_MakeTable(shared->m_zigzag, identity, g_mpvbdec_InverseZigzag);
		g_mpvhdec_ZigzagTables[2] = shared->m_zigzag;
		g_mpvhdec_IntraMatrices[2] = g_mpvbdec_InverseZigzag;
		DCT_FsriInitScanTbl(identity, reinterpret_cast<unsigned char*>(transformed));
		mpvbdec_MakeTable(shared->m_zigzagAlternate, transformed, g_mpvbdec_InverseAlternate);
		g_mpvhdec_IntraMatrices[1] = g_mpvbdec_InverseAlternate;
		g_mpvhdec_ZigzagTables[1] = shared->m_zigzagAlternate;
	}

	// the shared work's zigzag and motion compensation tables, the block decoder's tables
	void MPVBDEC_Init(MpvSharedWork* shared)
	{
		mpvbdec_InitZigzagTable(shared);
		mpvbdec_SetupIxa(shared);
		mpvbdec_InitTables2();
	}
}  // extern "C"
