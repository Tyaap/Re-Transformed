// CRI DCT: the SSE2 inverse transform (Intel AP-945) and the thumbnail pel.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <emmintrin.h>

extern "C"
{
	// the SSE2 transform's constants (Intel AP-945): the row tables, roundings and tangents
	__declspec(align(16)) short g_mpvidct_OneCorrection[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };  // 0x00BBEC80
	__declspec(align(16)) int g_mpvidct_RowRounding[4] = { 2048, 2048, 2048, 2048 };  // 0x00BBEC90
	__declspec(align(16)) short g_mpvidct_ColumnRounding[8] = { 16, 16, 16, 16, 16, 16, 16, 16 };  // 0x00BBECA0
	__declspec(align(16)) short g_mpvidct_ColumnCorrection[8] = { 15, 15, 15, 15, 15, 15, 15, 15 };  // 0x00BBECB0
	__declspec(align(16)) short g_mpvidct_Tan1_16[8] = { 13036, 13036, 13036, 13036, 13036, 13036, 13036, 13036 };  // 0x00BBECC0
	__declspec(align(16)) short g_mpvidct_Tan2_16[8] = { 27146, 27146, 27146, 27146, 27146, 27146, 27146, 27146 };  // 0x00BBECD0
	__declspec(align(16)) short g_mpvidct_Tan3_16[8] = { -21746, -21746, -21746, -21746, -21746, -21746, -21746, -21746 };  // 0x00BBECE0
	__declspec(align(16)) short g_mpvidct_Cos4_16[8] = { -19195, -19195, -19195, -19195, -19195, -19195, -19195, -19195 };  // 0x00BBECF0
	__declspec(align(16)) short g_mpvidct_TableRows04[32] = {
		16384, 21407, 16384, 8867, 16384, -8867, 16384, -21407,
		16384, 8867, -16384, -21407, -16384, 21407, 16384, -8867,
		22725, 19266, 19266, -4520, 12873, -22725, 4520, -12873,
		12873, 4520, -22725, -12873, 4520, 19266, 19266, -22725
	};  // 0x00BBED00
	__declspec(align(16)) short g_mpvidct_TableRows17[32] = {
		22725, 29692, 22725, 12299, 22725, -12299, 22725, -29692,
		22725, 12299, -22725, -29692, -22725, 29692, 22725, -12299,
		31521, 26722, 26722, -6270, 17855, -31521, 6270, -17855,
		17855, 6270, -31521, -17855, 6270, 26722, 26722, -31521
	};  // 0x00BBED40
	__declspec(align(16)) short g_mpvidct_TableRows26[32] = {
		21407, 27969, 21407, 11585, 21407, -11585, 21407, -27969,
		21407, 11585, -21407, -27969, -21407, 27969, 21407, -11585,
		29692, 25172, 25172, -5906, 16819, -29692, 5906, -16819,
		16819, 5906, -29692, -16819, 5906, 25172, 25172, -29692
	};  // 0x00BBED80
	__declspec(align(16)) short g_mpvidct_TableRows35[32] = {
		19266, 25172, 19266, 10426, 19266, -10426, 19266, -25172,
		19266, 10426, -19266, -25172, -19266, 25172, 19266, -10426,
		26722, 22654, 22654, -5315, 15137, -26722, 5315, -15137,
		15137, 5315, -26722, -15137, 5315, 22654, 22654, -26722
	};  // 0x00BBEDC0

	// nothing to set up in this version
	void DCT_Isse2Init()
	{
	}

	namespace
	{
		inline const __m128i& Constant(const short* words)
		{
			return *reinterpret_cast<const __m128i*>(words);
		}

		// a row against its cosine table
		inline __m128i TransformRow(const short* coefficients, const short* table)
		{
			const __m128i in = _mm_shufflehi_epi16(_mm_shufflelo_epi16(_mm_loadu_si128(reinterpret_cast<const __m128i*>(coefficients)), 0xD8), 0xD8);
			const __m128i even = _mm_add_epi32(_mm_add_epi32(_mm_madd_epi16(_mm_shuffle_epi32(in, 0), Constant(table)),
				*reinterpret_cast<const __m128i*>(g_mpvidct_RowRounding)), _mm_madd_epi16(_mm_shuffle_epi32(in, 0xAA), Constant(table + 8)));
			const __m128i odd = _mm_add_epi32(_mm_madd_epi16(_mm_shuffle_epi32(in, 0x55), Constant(table + 16)),
				_mm_madd_epi16(_mm_shuffle_epi32(in, 0xFF), Constant(table + 24)));
			return _mm_packs_epi32(_mm_srai_epi32(_mm_add_epi32(even, odd), 12),
				_mm_shuffle_epi32(_mm_srai_epi32(_mm_sub_epi32(even, odd), 12), 0x1B));
		}
	}

	// The SSE2 inverse DCT of an 8x8 block (signed 16-bit coefficients to 16-bit pels), assembly in the original
	// (the Intel AP-945 transform): without AC coefficients (hasAc 0) every pel is the DC coefficient / 8 rounded
	// half away from zero; otherwise the rows are transformed with pmaddwd against the cosine tables (rows 0/4, 1/7,
	// 2/6, 3/5 share one), rounded and shifted by 12, then the columns with the tangent constants, rounded and
	// shifted by 5.
	void mpvidct_TransformSse2(const short* coefficients, short* out, int hasAc)
	{
		__m128i* const block = reinterpret_cast<__m128i*>(out);
		if (hasAc == 0)
		{
			const int dc = coefficients[0];
			const __m128i fill = _mm_set1_epi16(static_cast<short>(dc >= 0 ? (dc + 4) >> 3 : -((4 - dc) >> 3)));
			for (int i = 0; i < 8; ++i)
			{
				_mm_storeu_si128(block + i, fill);
			}
			return;
		}
		const __m128i x0 = TransformRow(coefficients, g_mpvidct_TableRows04);
		const __m128i x1 = TransformRow(coefficients + 8, g_mpvidct_TableRows17);
		const __m128i x2 = TransformRow(coefficients + 16, g_mpvidct_TableRows26);
		const __m128i x3 = TransformRow(coefficients + 24, g_mpvidct_TableRows35);
		const __m128i x4 = TransformRow(coefficients + 32, g_mpvidct_TableRows04);
		const __m128i x5 = TransformRow(coefficients + 40, g_mpvidct_TableRows35);
		const __m128i x6 = TransformRow(coefficients + 48, g_mpvidct_TableRows26);
		const __m128i x7 = TransformRow(coefficients + 56, g_mpvidct_TableRows17);
		const __m128i one = Constant(g_mpvidct_OneCorrection);
		const __m128i tan1 = Constant(g_mpvidct_Tan1_16);
		const __m128i tan2 = Constant(g_mpvidct_Tan2_16);
		const __m128i tan3 = Constant(g_mpvidct_Tan3_16);
		const __m128i cos4 = Constant(g_mpvidct_Cos4_16);
		const __m128i round = Constant(g_mpvidct_ColumnRounding);
		const __m128i correction = Constant(g_mpvidct_ColumnCorrection);
		const __m128i tm765 = _mm_adds_epi16(_mm_adds_epi16(_mm_mulhi_epi16(x5, tan3), x5), x3);
		const __m128i tm465 = _mm_subs_epi16(x5, _mm_adds_epi16(_mm_mulhi_epi16(tan3, x3), x3));
		const __m128i tp17 = _mm_adds_epi16(_mm_mulhi_epi16(x7, tan1), x1);
		const __m128i tm17 = _mm_subs_epi16(_mm_mulhi_epi16(tan1, x1), x7);
		const __m128i tp26 = _mm_adds_epi16(_mm_mulhi_epi16(x6, tan2), x2);
		const __m128i tm26 = _mm_subs_epi16(_mm_mulhi_epi16(tan2, x2), x6);
		const __m128i b0 = _mm_adds_epi16(_mm_adds_epi16(tm765, tp17), one);
		const __m128i b3 = _mm_adds_epi16(_mm_subs_epi16(tm17, tm465), one);
		const __m128i s = _mm_adds_epi16(tm17, tm465);
		const __m128i t = _mm_subs_epi16(tp17, tm765);
		const __m128i sum = _mm_adds_epi16(t, b3);
		const __m128i difference = _mm_subs_epi16(t, b3);
		const __m128i b1 = _mm_or_si128(_mm_adds_epi16(sum, _mm_mulhi_epi16(cos4, sum)), one);
		const __m128i b2 = _mm_or_si128(_mm_adds_epi16(_mm_mulhi_epi16(cos4, difference), difference), one);
		const __m128i tp04 = _mm_adds_epi16(x4, x0);
		const __m128i tm04 = _mm_subs_epi16(x0, x4);
		const __m128i a0 = _mm_adds_epi16(_mm_adds_epi16(tp04, tp26), round);
		const __m128i a3 = _mm_adds_epi16(_mm_subs_epi16(tp04, tp26), correction);
		const __m128i a1 = _mm_adds_epi16(_mm_adds_epi16(tm04, tm26), round);
		const __m128i a2 = _mm_adds_epi16(_mm_subs_epi16(tm04, tm26), correction);
		_mm_storeu_si128(block, _mm_srai_epi16(_mm_adds_epi16(b0, a0), 5));
		_mm_storeu_si128(block + 1, _mm_srai_epi16(_mm_adds_epi16(a1, b1), 5));
		_mm_storeu_si128(block + 2, _mm_srai_epi16(_mm_adds_epi16(a2, b2), 5));
		_mm_storeu_si128(block + 3, _mm_srai_epi16(_mm_adds_epi16(s, a3), 5));
		_mm_storeu_si128(block + 4, _mm_srai_epi16(_mm_subs_epi16(a3, s), 5));
		_mm_storeu_si128(block + 5, _mm_srai_epi16(_mm_subs_epi16(a2, b2), 5));
		_mm_storeu_si128(block + 6, _mm_srai_epi16(_mm_subs_epi16(a1, b1), 5));
		_mm_storeu_si128(block + 7, _mm_srai_epi16(_mm_subs_epi16(a0, b0), 5));
	}

	// a block's thumbnail pel: its DC coefficient / 8, rounded half away from zero (a block output: the
	// count is not needed)
	void mpvcdec_dct_isse_transthumbnail(const short* coefficients, short* pel, int)
	{
		const int dc = coefficients[0];
		if (dc >= 0)
		{
			*pel = static_cast<short>((dc + 4) >> 3);
		}
		else
		{
			*pel = static_cast<short>(-((4 - dc) >> 3));
		}
	}
}  // extern "C"
