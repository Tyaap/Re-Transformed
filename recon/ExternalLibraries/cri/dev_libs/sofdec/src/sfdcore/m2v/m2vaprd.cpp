// CRI M2V: the motion compensation prediction blocks (put or average, whole or half pel, 8 or 16 wide) and their selection.
// SSE2 intrinsics that give the same bytes as the original's SSE assembly.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <emmintrin.h>

namespace
{
	inline __m128i LoadPels(const unsigned char* source, int width)
	{
		return width == 16 ? _mm_loadu_si128(reinterpret_cast<const __m128i*>(source)) : _mm_loadl_epi64(reinterpret_cast<const __m128i*>(source));
	}

	// A prediction block: half pel across (kX) and down (kY), stored or
	// averaged with the target. Both half pels: (a + b + c + d + 2) / 4, from the two averages less their excess rounding.
	template <int kWidth, bool kAverage, bool kX, bool kY>
	void PredictBlock(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		for (; rows > 0; --rows, source += stride, target += stride)
		{
			__m128i pels = LoadPels(source, kWidth);
			if (kX && kY)
			{
				const __m128i right = LoadPels(source + 1, kWidth);
				const __m128i below = LoadPels(source + lineOffset, kWidth);
				const __m128i belowRight = LoadPels(source + lineOffset + 1, kWidth);
				const __m128i top = _mm_avg_epu8(pels, right);
				const __m128i bottom = _mm_avg_epu8(below, belowRight);
				const __m128i odd = _mm_or_si128(_mm_xor_si128(pels, right), _mm_xor_si128(below, belowRight));
				const __m128i excess = _mm_and_si128(_mm_and_si128(odd, _mm_xor_si128(top, bottom)), _mm_set1_epi8(1));
				pels = _mm_sub_epi8(_mm_avg_epu8(top, bottom), excess);
			}
			else if (kX || kY)
			{
				pels = _mm_avg_epu8(pels, LoadPels(source + (kX ? 1 : lineOffset), kWidth));
			}
			if (kAverage)
			{
				pels = _mm_avg_epu8(pels, LoadPels(target, kWidth));
			}
			if (kWidth == 16)
			{
				_mm_storeu_si128(reinterpret_cast<__m128i*>(target), pels);
			}
			else
			{
				_mm_storel_epi64(reinterpret_cast<__m128i*>(target), pels);
			}
		}
	}
}

extern "C"
{
	// the motion compensation block functions by half-pel x and y, width 8 / 16 and put / average
	// (index = average * 8 + wide * 4 + x * 2 + y)
	MpvMcBlockFn g_mpvmc_TableSse[16] =
	{
		&PredictBlock<8, false, false, false>, &PredictBlock<8, false, false, true>, &PredictBlock<8, false, true, false>, &PredictBlock<8, false, true, true>,
		&PredictBlock<16, false, false, false>, &PredictBlock<16, false, false, true>, &PredictBlock<16, false, true, false>, &PredictBlock<16, false, true, true>,
		&PredictBlock<8, true, false, false>, &PredictBlock<8, true, false, true>, &PredictBlock<8, true, true, false>, &PredictBlock<8, true, true, true>,
		&PredictBlock<16, true, false, false>, &PredictBlock<16, true, false, true>, &PredictBlock<16, true, true, false>, &PredictBlock<16, true, true, true>
	};  // 0x00A5D8F0
	MpvMcBlockFn* g_mpvmc_Table;  // 0x00FDF908

	void mpvmc_SelectMc()
	{
		g_mpvmc_Table = g_mpvmc_TableSse;
	}
}  // extern "C"
