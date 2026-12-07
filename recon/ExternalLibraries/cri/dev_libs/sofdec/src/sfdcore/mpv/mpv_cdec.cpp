// CRI MPV: the coefficient decoder (the transform and block functions).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"

int MpvDecoder_DecodeIntraBlocks(MpvDecoder* dec);                         // mpv_mc.cpp
int MpvDecoder_DecodeInterBlocks(MpvDecoder* dec);
int MpvDecoder_DecodeIntraBlocksToSlice(MpvDecoder* dec);
int MpvDecoder_DecodeInterBlocksToSlice(MpvDecoder* dec);

extern "C"
{
	void mpvlib_Init();                                                     // 0x009110C0
	void mpvlib_FillZigzagFloats(float* table);                             // 0x00910F90
	void mpvlib_TransformAllBlocks(MpvSliceState* slice);
	void mpvlib_TransformAllBlocksDcOnly(MpvSliceState* slice);
	void mpvlib_TransformCodedBlocksDcOnly(MpvSliceState* slice);
	// a macroblock's blocks decoded (intra / inter): into the picture, and into the slice buffer
	MpvBlocksFn g_mpvcdec_BlocksFuncTable[2] =
	{
		&MpvDecoder_DecodeIntraBlocks, &MpvDecoder_DecodeInterBlocks
	};    // 0x00A5E958
	MpvBlocksFn g_mpvcdec_BlocksFuncTable2[2] =
	{
		&MpvDecoder_DecodeIntraBlocksToSlice, &MpvDecoder_DecodeInterBlocksToSlice
	};    // 0x00A5E960

	const MpvBlocksFn* g_mpvcdec_BlocksFuncs[3];                         // 0x00DFD300
	MpvBlockOutputFn g_mpvcdec_ThumbnailOutput;                                // 0x00DFD30C
	MpvSharedWork* g_mpvcdec_Work;                                  // 0x00DFD310
	MpvBlockOutputFn g_mpvcdec_FullOutput;                                     // 0x00DFD314

	void mpvcdec_SetBlocksFunc(MpvDecoder* dec, int mode)
	{
		dec->m_decodeMacroblock = g_mpvcdec_BlocksFuncs[mode][0];
		dec->m_decodeMacroblock2 = g_mpvcdec_BlocksFuncs[mode][1];
	}

	void MPVCDEC_Init(void* work)
	{
		g_mpvcdec_Work = static_cast<MpvSharedWork*>(work);
		mpvcdec_InitDct(work);
		mpvcdec_InitFuncsIdct();
	}

	void MPVCDEC_StartFrame(MpvDecoder* dec)
	{
		int mode = dec->m_cond.m_mode;
		if (mode == 0)
		{
			mode = 1;
		}
		mpvcdec_SetDctFunc(dec, mode);
		mpvcdec_SetBlocksFunc(dec, mode);
	}

	// The transforms for the processor, the scales in the shared work.
	void mpvcdec_InitDct(void* work)
	{
		mpvlib_Init();
		mpvlib_FillZigzagFloats(static_cast<MpvSharedWork*>(work)->m_scales);
		if (cft_IsSse() != 0)
		{
			DCT_IsseInit();
			g_mpvcdec_FullOutput = mpvidct_TransformXmm;
			g_mpvcdec_ThumbnailOutput = mpvcdec_dct_isse_transthumbnail;
		}
		if (cft_IsSse2() != 0)
		{
			DCT_Isse2Init();
			g_mpvcdec_FullOutput = mpvidct_TransformSse2;
			g_mpvcdec_ThumbnailOutput = mpvcdec_dct_isse_transthumbnail;
		}
	}

	// The inverse transform of the decoder's mode: 1 by the slice, 2 by the block.
	void mpvcdec_SetDctFunc(MpvDecoder* dec, int mode)
	{
		if (dec->m_cond.m_cond10 != 0)
		{
			if (mode == 2)
			{
				dec->m_outputBlock = g_mpvcdec_ThumbnailOutput;
				return;
			}
			if (mode == 1)
			{
				MpvSharedWork* const work = g_mpvcdec_Work;
				dec->m_outputAllBlocks = mpvlib_TransformAllBlocksDcOnly;
				dec->m_outputSlice = mpvlib_TransformCodedBlocksDcOnly;
				dec->m_scales = work->m_scales;
			}
			return;
		}
		if (mode == 1)
		{
			MpvSharedWork* const work = g_mpvcdec_Work;
			dec->m_outputAllBlocks = mpvlib_TransformAllBlocks;
			dec->m_outputSlice = mpvlib_TransformCodedBlocks;
			dec->m_scales = work->m_scales;
			return;
		}
		if (mode == 2)
		{
			dec->m_outputBlock = g_mpvcdec_FullOutput;
		}
	}

	void mpvcdec_InitFuncsIdct()
	{
		g_mpvcdec_BlocksFuncs[2] = g_mpvcdec_BlocksFuncTable;
		g_mpvcdec_BlocksFuncs[1] = g_mpvcdec_BlocksFuncTable2;
	}
}  // extern "C"
