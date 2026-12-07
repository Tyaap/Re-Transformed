// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. Several helpers take the handle in a register in the
// original (whole-program optimisation); here it is an ordinary parameter.
//
// The handles (0x1700 bytes each) are in the work given to MPV_Init, followed by the shared work;
// a handle's state is at +0x1408 (1 free, 2 in use), its conditions at +0x1410 (16 words).
#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <string.h>
#include <mmintrin.h>
#include <math.h>

// the processor check: never fatal in this build
static int mpvlib_CpuFatal()
{
	return 0;
}

extern "C"
{
	void mpvlib_InitMulti();                // 0x00910020
	void mpvlib_InitFuncs();
	void MPV_SetUserBuffer(MpvDecoder* dec, int index, SJ stream, MpvUserDataFn callback, unsigned int context);
	void MPV_SetPicUsrBuffer(MpvDecoder* dec, void* buffer, int size);

	MpvDecoder* g_mpvlib_CurHn;                                          // 0x00CDBDB0
	const char* g_mpvlib_VersionString;                             // 0x00CDBDB4
	// the saturation table: 0x180 zeros, 0 .. 255, 0x180 bytes of 255 (read from its middle, 0x00CDBF38)
	unsigned char g_mpvlib_Clip[0x400];                                    // 0x00CDBDB8
	int mpvlib_libwork[0x10];                                       // 0x00CDC1B8
	MpvMacroblockFuncs g_mpvlib_Funcs;                              // 0x00CDC238
	char* g_mpvlib_WorkEnd;                                         // 0x00CDC204
	MpvSharedWork* g_mpvlib_Shared;                                     // 0x00CDC208
	int g_mpvlib_NumHn;                                             // 0x00CDC20C
	MpvDecoder* g_mpvlib_Handles;                                        // 0x00CDC210
	const unsigned char* g_mpvlib_ClipTable;                        // 0x00FF02A0
	extern const int g_mpvlib_DefaultCond[0x10] = {
		0, 1, 1, 0, 0, 0, 3, 0,
		0, 0, 0, 0, 0, 0, 0, 0
	};                           // 0x00A5CF28
	extern const char g_mpvlib_Version[8] = "2.062";                // 0x00A5CF78

	int MPVLIB_CheckHn(MpvDecoder* dec);
}

// MPV_Init's step that sets up the multi-stream decoding (MPVMULTI_Init, tail-called)
extern "C" void mpvlib_InitMulti()
{
	MPVMULTI_Init();
}

extern "C"
{
	// the processor and the decoder core's version checked
	int mpvlib_ChkFatal()
	{
		if (mpvlib_CpuFatal() != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF03FF03));
		}
		if (MPVDEC_CheckVersion(g_mpvlib_Version, 0x16C0, 0x80) != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF03FF07));
		}
		return 0;
	}

	// the work address as given
	char* MPVLIB_ConvWorkAddr(char* work)
	{
		return work;
	}

	// the saturation table: 0 below, the value in 0 .. 255, 255 above
	void mpvlib_InitClip0255()
	{
		memset(g_mpvlib_Clip, 0, 0x180);
		unsigned char* at = g_mpvlib_Clip + 0x180;
		for (int i = 0; i < 0x100; ++i)
		{
			*at = static_cast<unsigned char>(i);
			++at;
		}
		memset(at, 0xFF, 0x180);
		g_mpvlib_ClipTable = g_mpvlib_Clip + 0x180;
	}

	void mpvlib_FreeAllHn()
	{
		MpvDecoder* hn = g_mpvlib_Handles;
		for (int i = 0; i < g_mpvlib_NumHn; i += 4)
		{
			hn->m_state = 1;
			hn += 4;
		}
	}

	void MPVLIB_InitObjSelfReferential(MpvDecoder* dec)
	{
		dec->m_sources.m_clipTable = dec->m_clipTable;
		dec->m_sources.m_prediction0 = dec->m_predictionBuffer0;
		dec->m_sources.m_coefficients = dec->m_blocks[0];
		dec->m_sources.m_prediction1 = dec->m_predictionBuffer1;
		dec->m_blockPointers[0] = dec->m_blocks[2];
		dec->m_blockPointers[1] = dec->m_blocks[3];
		dec->m_blockPointers[2] = dec->m_blocks[4];
		dec->m_blockPointers[3] = dec->m_blocks[5];
		dec->m_blockPointers[4] = dec->m_blocks[0];
		dec->m_blockPointers[5] = dec->m_blocks[1];
	}

	// the picture attributes' defaults
	static void mpvlib_InitPicAtr(MpvPicAtr* atr)
	{
		atr->m_useMpeg2Decoder = 1;
		atr->m_unknown40 = 1;
		atr->m_unknown44 = 1;
		atr->m_aspectRatio = 1;
		atr->m_unknown5D = 0xFF;
		atr->m_unknown62 = 0xFF;
		atr->m_unknown63 = 0xFF;
		atr->m_unknown64 = 0xFF;
		atr->m_width = 0;
		atr->m_height = 0;
		atr->m_macroblockColumns = 0;
		atr->m_macroblockRows = 0;
		atr->m_bitRate = 0;
		atr->m_temporalReference = 0;
		atr->m_pictureType = 0;
		atr->m_dropFrame = 0;
		atr->m_hours = 0;
		atr->m_minutes = 0;
		atr->m_seconds = 0;
		atr->m_pictures = 0;
		atr->m_gopCount = 0;
		atr->m_sequenceCount = 0;
		atr->m_unknown38 = 3;
		atr->m_frameRateCode = 0;
		atr->m_bitRate2 = 0;
		atr->m_unknown50 = 0xFFFF;
		atr->m_unknown52 = 0xFFFF;
		atr->m_unknown54 = 0;
		atr->m_unknown55 = 0xFF;
		atr->m_unknown56 = 0xFF;
		atr->m_unknown57 = 0xFF;
		atr->m_unknown58 = 0;
		atr->m_vbvSize = 0;
		atr->m_unknown5B = 0;
		atr->m_unknown5C = 0;
		atr->m_unknown5E = 0xFF;
		atr->m_unknown5F = 0xFF;
		atr->m_unknown60 = 0xFF;
		atr->m_unknown61 = 0;
		atr->m_pictureNumber = 0;
	}

	MpvDecoder* mpvlib_SearchFreeHn()
	{
		MpvDecoder* hn = g_mpvlib_Handles;
		for (int i = 0; i < g_mpvlib_NumHn; i += 4)
		{
			if (hn->m_state == 1)
			{
				return hn;
			}
			hn += 4;
		}
		return 0;
	}

	void MPVLIB_InitDctPaSelfReferential(MpvDecoder* dec)
	{
		dec->m_slice.m_buffer = dec->m_predictionBuffer0;
		dec->m_slice.m_work = dec->m_work;
		dec->m_slice.m_blockPointers = dec->m_blockPointers;
	}

	// a condition set on every handle in use
	void mpvlib_SetCondAll(int condition, int value)
	{
		MpvDecoder* hn = g_mpvlib_Handles;
		for (int i = 0; i < g_mpvlib_NumHn; i += 4)
		{
			if (hn->m_state == 2)
			{
				hn->m_conditions[condition] = value;
			}
			hn += 4;
		}
	}

	// a handle in use (kept as the current one)
	int MPVLIB_CheckHn(MpvDecoder* dec)
	{
		if (dec != 0 && dec->m_state == 2)
		{
			g_mpvlib_CurHn = dec;
			return 0;
		}
		return -1;
	}

	// the saturation table, copied into the work given when there is one
	void mpvlib_InitClip(unsigned char* table)
	{
		mpvlib_InitClip0255();
		if (table != 0)
		{
			UTY_MemcpyDword(table, g_mpvlib_Clip, 0x100);
			g_mpvlib_ClipTable = table + 0x180;
		}
	}

	// a handle's tables: the library's and the shared work's
	void mpvlib_InitObj(MpvDecoder* dec)
	{
		MpvSharedWork* const shared = g_mpvlib_Shared;
		const MpvVlcPointers& vlc = g_mpvvlc_Pointers;
		dec->m_codesByByte = vlc.intRunLevel;
		// the tables start at their first code (the indexes include the code's leading bits)
		dec->m_codes11 = vlc.codes11 - 8;
		dec->m_codes13 = vlc.codes13 - 0x10;
		dec->m_codes14 = vlc.codes14 - 0x10;
		dec->m_codes15 = vlc.codes15;
		dec->m_codes16 = vlc.codes16;
		dec->m_codes17 = vlc.codes17;
		dec->m_shared12A0 = shared->m_codeLengths;
		dec->m_vlcSteps = shared->m_vlcSteps;
		dec->m_dcCodeMasks = shared->m_dcCodeMasks;
		dec->m_clipTable = g_mpvlib_ClipTable;
		MPVLIB_InitObjSelfReferential(dec);
	}

	// the work (aligned to 128 bytes) cleared and split into the handles and the shared work; the
	// default conditions
	static void mpvlib_InitWork(int count, char* work)
	{
		char* const handles = reinterpret_cast<char*>(reinterpret_cast<unsigned int>(work + 0x7F) & 0xFFFFFF80);
		UTY_MemsetDword(handles, 0, static_cast<unsigned int>((count + 1) * 0x2000) >> 2);
		char* const end = handles + count * 0x1700;
		char* const shared = end + 0x360;  // the shared work follows the handles
		MEM_Copy(mpvlib_libwork, g_mpvlib_DefaultCond, 0x40);
		g_mpvlib_WorkEnd = end;
		g_mpvlib_Handles = reinterpret_cast<MpvDecoder*>(handles);
		g_mpvlib_Shared = reinterpret_cast<MpvSharedWork*>(shared);
		g_mpvlib_NumHn = count;
	}

	void MPV_Finish()
	{
		MPVUMC_Finish();
		MPVMULTI_Finish();
		mpvm2v_Finish();
	}

	void mpvlib_InitDctPa(MpvDecoder* dec)
	{
		mpvsl_ClearState(&dec->m_slice);
		MPVLIB_InitDctPaSelfReferential(dec);
	}

	int MPV_Destroy(MpvDecoder* dec)
	{
		if (MPVLIB_CheckHn(dec) != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF030201));
		}
		MPVM2V_Destroy(dec);
		MPVSL_Destroy(dec);
		MPVCONCEAL_Finish(dec);
		dec->m_state = 1;
		return 0;
	}

	// a condition on one handle, or (none given) the default for all
	int MPV_SetCond(MpvDecoder* dec, int condition, int value)
	{
		if (dec == 0)
		{
			mpvlib_SetCondAll(condition, value);
			mpvlib_libwork[condition] = value;
			MPVM2V_SetCond(0, condition, value);
			return 0;
		}
		if (MPVLIB_CheckHn(dec) != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF030202));
		}
		dec->m_conditions[condition] = value;
		MPVM2V_SetCond(dec, condition, value);
		return 0;
	}

	// the library set up for the handles asked for in the work given
	int MPV_Init(int count, char* work)
	{
		g_mpvlib_VersionString = "\nCRI MPV/PCx86 Ver.2.062 Build:Mar 19 2009 16:01:17\n\0Append: MSC1400\n";
		const int fatal = mpvlib_ChkFatal();
		if (fatal == 0)
		{
			MPVLIB_ConvWorkAddr(work);
			mpvlib_InitWork(count, work);
			MpvSharedWork* const shared = g_mpvlib_Shared;
			MPVERR_Init();
			mpvdeli_CheckStartCodeTable();
			mpvlib_InitFuncs();
			MPVFRM_Init();
			mpvlib_InitMulti();
			MPVVLC_Init(&shared->m_vlcTables, shared);
			MPVBDEC_Init(shared);
			mpvlib_ResetTables();
			MPVCDEC_Init(shared);
			mpvlib_InitClip(shared->m_clipTable);
			mpvlib_FreeAllHn();
			mpvm2v_Init();
			return 0;
		}
		if (fatal == -0xFC00FB)
		{
			return static_cast<int>(0xFF03FF05);
		}
		for (;;)
		{
		}
	}

	// a handle's defaults: its tables, the default conditions, the picture attributes, the user data
	// buffers, the slice and macroblock decoders
	MpvDecoder* mpvlib_InitHn(MpvDecoder* dec)
	{
		mpvlib_InitObj(dec);
		dec->m_unknown140C = 0;
		MEM_Copy(dec->m_conditions, mpvlib_libwork, 0x40);
		dec->m_progressCallback = 0;
		dec->m_progressArgument = 0;
		dec->m_progressInterval = 0x7FFFFFFF;
		mpverr_InitRecord(&dec->m_error);
		MPVCMC_InitObj(dec);
		mpvlib_InitDctPa(dec);
		mpvlib_InitPicAtr(&dec->m_picAtr);
		dec->m_errorPending = 0;
		dec->m_errorCount = 0;
		dec->m_codec = 0;
		dec->m_timing0 = 0;
		dec->m_timing1 = 0;
		dec->m_timing2 = 0;
		dec->m_dcPrecision = 0;
		for (int i = 0; i < 4; ++i)
		{
			MPV_SetUserBuffer(dec, i, 0, 0, 0);
		}
		MPV_SetPicUsrBuffer(dec, 0, 0);
		mpvlib_ResetPictureCount(dec);
		dec->m_aborted = 0;
		mpvlib_CreateMultiDecoder(dec);
		dec->m_m2v = mpvm2v_Create(dec);
		dec->m_state = 2;
		return dec;
	}

	MpvDecoder* MPV_Create()
	{
		MpvDecoder* const dec = mpvlib_SearchFreeHn();
		if (dec == 0)
		{
			return 0;
		}
		return mpvlib_InitHn(dec);
	}
}  // extern "C"
