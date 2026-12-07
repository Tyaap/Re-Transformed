// CRI M2V: the inverse transform of a macroblock's coded blocks.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"

extern "C"
{
	void mpvm2v_IdctCodedBlocksSse2(MpvM2v* m2v);
	void mpvm2v_IdctCodedBlocks(MpvM2v* m2v);
	void mpvidct_TransformXmm(const short* coefficients, short* out, int hasAc);
	void mpvm2v_TransformCodedBlocks(MpvM2v* m2v);

	// the marking output of a macroblock: each coded block's DC scaled down by 8, rounded away from zero
	void mpvm2v_RoundCodedDCs(MpvM2v* m2v)
	{
		if (m2v->m_markingOff != 0)
		{
			for (int i = 0; i < 6; ++i)
			{
				if ((m2v->m_codedBlocks & (1u << i)) != 0)
				{
					const short dc = m2v->m_blocks[i][0];
					m2v->m_blocks[i][0] = dc >= 0 ? static_cast<short>((dc + 4) / 8) : static_cast<short>(-((4 - dc) / 8));
				}
			}
		}
	}

	// the block pointers for the macroblock decoder in use (+0x1B28)
	void M2VIDCT_SetWork(MpvM2v* m2v)
	{
		const MpvM2vFn decoder = m2v->m_outputMacroblock;
		if (decoder == mpvm2v_RoundCodedDCs)
		{
			for (int i = 0; i < 6; ++i)
			{
				m2v->m_blockPointers[i] = m2v->m_blocks[i];
			}
		}
		if (decoder == mpvm2v_IdctCodedBlocksSse2)
		{
			for (int i = 0; i < 6; ++i)
			{
				m2v->m_blockPointers[i] = m2v->m_blocks2[i];
			}
		}
		if (decoder == mpvm2v_IdctCodedBlocks)
		{
			for (int i = 0; i < 6; ++i)
			{
				m2v->m_blockPointers[i] = m2v->m_blocks2[i];
			}
		}
		if (decoder == mpvm2v_TransformCodedBlocks)
		{
			mpvsl_ClearState(&m2v->m_slice);
			m2v->m_slice.m_buffer = m2v->m_blocks2;
			m2v->m_blockPointers[0] = m2v->m_blocks[0];
			m2v->m_slice.m_work = m2v->m_work;
			m2v->m_slice.m_blockPointers = m2v->m_blockPointers;
			for (int i = 1; i < 6; ++i)
			{
				m2v->m_blockPointers[i] = m2v->m_blocks[i];
			}
		}
	}

	// the same with the SSE2 transform (mpv_support.cpp)
	void mpvm2v_IdctCodedBlocksSse2(MpvM2v* m2v)
	{
		for (int i = 0; i < 6; ++i)
		{
			if ((m2v->m_codedBlocks & (1 << i)) != 0)
			{
				mpvidct_TransformSse2(m2v->m_blockPointers[i], m2v->m_blocks[i], m2v->m_blockHasAc[i]);
			}
		}
	}

	// The macroblock output that transforms the coded blocks itself: each coded block's coefficients
	// (m_blocks2, by the block pointers) are inverse-transformed into m_blocks.
	void mpvm2v_IdctCodedBlocks(MpvM2v* m2v)
	{
		for (int i = 0; i < 6; ++i)
		{
			if ((m2v->m_codedBlocks & (1 << i)) != 0)
			{
				mpvidct_TransformXmm(m2v->m_blockPointers[i], m2v->m_blocks[i], m2v->m_blockHasAc[i]);
			}
		}
	}

	void mpvm2v_TransformCodedBlocks(MpvM2v* m2v)
	{
		mpvlib_TransformCodedBlocks(&m2v->m_slice);
	}
}  // extern "C"
