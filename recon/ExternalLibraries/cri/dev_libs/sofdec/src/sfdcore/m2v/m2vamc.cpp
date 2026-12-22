// CRI M2V: the IDCT of a macroblock's blocks into the picture (SSE2 intrinsics; assembly in the original, put or added to the prediction).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <emmintrin.h>

void m2vamc_Func_a0_sse2(const MpvIdctBlock* block);
void m2vamc_Func_a1_sse2(const MpvIdctBlock* block);

extern "C"
{
	MpvIdctFn g_mpvmc_IdctTableSse[2] = { m2vamc_Func_a0_sse2, m2vamc_Func_a1_sse2 };  // 0x00A5D8A8
	MpvIdctFn* g_mpvmc_IdctTable;  // 0x00FDF90C
}

extern "C"
{
	// the inverse DCT: SSE2, which every processor the game runs on has
	void mpvmc_SelectIdct()
	{
		g_mpvmc_IdctTable = g_mpvmc_IdctTableSse;
	}
}  // extern "C"

// The blocks of residuals to write out: a list ended by a block without coefficients. Each block is eight rows of
// eight 16 bit values. a0 stores the values (a picture of its own), a1 adds them to the prediction already in the
// target; each byte is clamped to 0-255.
void m2vamc_Func_a0_sse2(const MpvIdctBlock* block)
{
	do
	{
		const __m128i* const rows = reinterpret_cast<const __m128i*>(block->m_pCoefficients);
		unsigned char* target = block->m_target;
		for (int i = 0; i < 8; ++i, target += block->m_stride)
		{
			const __m128i row = _mm_loadu_si128(rows + i);
			_mm_storel_epi64(reinterpret_cast<__m128i*>(target), _mm_packus_epi16(row, row));
		}
		++block;
	} while (block->m_pCoefficients != 0);
}

void m2vamc_Func_a1_sse2(const MpvIdctBlock* block)
{
	do
	{
		const __m128i* const rows = reinterpret_cast<const __m128i*>(block->m_pCoefficients);
		unsigned char* target = block->m_target;
		for (int i = 0; i < 8; ++i, target += block->m_stride)
		{
			const __m128i prediction = _mm_unpacklo_epi8(_mm_loadl_epi64(reinterpret_cast<const __m128i*>(target)), _mm_setzero_si128());
			const __m128i row = _mm_add_epi16(prediction, _mm_loadu_si128(rows + i));
			_mm_storel_epi64(reinterpret_cast<__m128i*>(target), _mm_packus_epi16(row, row));
		}
		++block;
	} while (block->m_pCoefficients != 0);
}
