// CRI DCT: the ISSE (MMX) inverse transform.
//
// The 8x8 inverse DCT with MMX and SSE integer instructions (the AP-922 row/column method): each
// row through its cosine table (rows 0-7 use tables 0 1 2 3 0 3 2 1) with 12 bits of rounding,
// then four columns at a time with the tangent constants, 5 bits down. A DC-only block is filled
// with its rounded DC / 8.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <xmmintrin.h>

extern "C"
{
	// the transform's constants (four words each)
	__m64 g_mpvidct_OneCorr = { 0x0001000100010001ULL };           // 0x00BBEE00
	__m64 g_mpvidct_RowRounder = { 0x0000080000000800ULL };        // 0x00BBEE08
	__m64 g_mpvidct_ColumnRound0 = { 0x0010001000100010ULL };      // 0x00BBEE10
	__m64 g_mpvidct_ColumnRound1 = { 0x000F000F000F000FULL };      // 0x00BBEE18
	__m64 g_mpvidct_Tan1 = { 0x32EC32EC32EC32ECULL };              // 0x00BBEE20 tan(pi/16)
	__m64 g_mpvidct_Tan2 = { 0x6A0A6A0A6A0A6A0AULL };              // 0x00BBEE28 tan(2pi/16)
	__m64 g_mpvidct_Tan3 = { 0xAB0EAB0EAB0EAB0EULL };              // 0x00BBEE30 tan(3pi/16) - 1
	__m64 g_mpvidct_Cos4 = { 0xB505B505B505B505ULL };              // 0x00BBEE38 cos(4pi/16) - 1
	// the row tables (x0 x2 / x4 x6 / x1 x3 / x5 x7 against each output pair)
	__m64 g_mpvidct_RowTables[4][8] =
	{
		{
			{ 0x22A34000539F4000ULL },{ 0xAC61C00022A34000ULL },{ 0xAC614000DD5D4000ULL },{ 0xDD5D4000539FC000ULL },
			{ 0xEE584B424B4258C5ULL },{ 0xCDB7A73B11A83249ULL },{ 0xCDB711A8A73B3249ULL },{ 0xA73B4B424B4211A8ULL }
		},
		{
			{ 0x300B58C573FC58C5ULL },{ 0x8C04A73B300B58C5ULL },{ 0x8C0458C5CFF558C5ULL },{ 0xCFF558C573FCA73BULL },
			{ 0xE782686268627B21ULL },{ 0xBA4184DF187E45BFULL },{ 0xBA41187E84DF45BFULL },{ 0x84DF68626862187EULL }
		},
		{
			{ 0x2D41539F6D41539FULL },{ 0x92BFAC612D41539FULL },{ 0x92BF539FD2BF539FULL },{ 0xD2BF539F6D41AC61ULL },
			{ 0xE8EE6254625473FCULL },{ 0xBE4D8C04171241B3ULL },{ 0xBE4D17128C0441B3ULL },{ 0x8C04625462541712ULL }
		},
		{
			{ 0x28BA4B4262544B42ULL },{ 0x9DACB4BE28BA4B42ULL },{ 0x9DAC4B42D7464B42ULL },{ 0xD7464B426254B4BEULL },
			{ 0xEB3D587E587E6862ULL },{ 0xC4DF979E14C33B21ULL },{ 0xC4DF14C3979E3B21ULL },{ 0x979E587E587E14C3ULL }
		}
	};    // 0x00BBEE40

	// nothing to set up in this version
	void DCT_IsseInit()
	{
	}

	void mpvidct_TransformXmm(const short* coefficients, short* out, int hasAc)
	{
		__m64* const block = reinterpret_cast<__m64*>(out);
		if (hasAc == 0)
		{
			const short dc = coefficients[0];
			const unsigned short value = dc < 0 ? static_cast<unsigned short>(-((4 - dc) >> 3))
				: static_cast<unsigned short>((dc + 4) >> 3);
			const __m64 fill = _mm_shuffle_pi16(_mm_cvtsi32_si64(value), 0);
			for (int i = 0; i < 16; ++i)
			{
				block[i] = fill;
			}
			_mm_empty();
			return;
		}
		const __m64* const in = reinterpret_cast<const __m64*>(coefficients);
		{
			const __m64 even0 = _mm_shuffle_pi16(in[0], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[1], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[0], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[1], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[0][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[0][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[0][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[0][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[0][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[0][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[0][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[0][7]));
			block[0] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[1] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[2], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[3], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[2], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[3], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[1][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[1][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[1][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[1][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[1][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[1][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[1][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[1][7]));
			block[2] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[3] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[4], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[5], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[4], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[5], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[2][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[2][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[2][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[2][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[2][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[2][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[2][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[2][7]));
			block[4] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[5] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[6], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[7], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[6], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[7], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[3][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[3][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[3][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[3][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[3][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[3][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[3][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[3][7]));
			block[6] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[7] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[8], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[9], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[8], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[9], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[0][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[0][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[0][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[0][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[0][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[0][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[0][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[0][7]));
			block[8] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[9] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[10], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[11], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[10], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[11], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[3][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[3][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[3][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[3][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[3][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[3][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[3][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[3][7]));
			block[10] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[11] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[12], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[13], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[12], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[13], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[2][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[2][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[2][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[2][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[2][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[2][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[2][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[2][7]));
			block[12] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[13] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 even0 = _mm_shuffle_pi16(in[14], 0x88);
			const __m64 even1 = _mm_shuffle_pi16(in[15], 0x88);
			const __m64 odd0 = _mm_shuffle_pi16(in[14], 0xDD);
			const __m64 odd1 = _mm_shuffle_pi16(in[15], 0xDD);
			const __m64 a01 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[1][0], even0), g_mpvidct_RowRounder),
				_mm_madd_pi16(g_mpvidct_RowTables[1][1], even1));
			const __m64 a23 = _mm_add_pi32(_mm_add_pi32(_mm_madd_pi16(even0, g_mpvidct_RowTables[1][2]), g_mpvidct_RowRounder),
				_mm_madd_pi16(even1, g_mpvidct_RowTables[1][3]));
			const __m64 b01 = _mm_add_pi32(_mm_madd_pi16(g_mpvidct_RowTables[1][4], odd0), _mm_madd_pi16(g_mpvidct_RowTables[1][5], odd1));
			const __m64 b23 = _mm_add_pi32(_mm_madd_pi16(odd0, g_mpvidct_RowTables[1][6]), _mm_madd_pi16(odd1, g_mpvidct_RowTables[1][7]));
			block[14] = _mm_packs_pi32(_mm_srai_pi32(_mm_add_pi32(a01, b01), 12), _mm_srai_pi32(_mm_add_pi32(a23, b23), 12));
			block[15] = _mm_shuffle_pi16(
				_mm_packs_pi32(_mm_srai_pi32(_mm_sub_pi32(a23, b23), 12), _mm_srai_pi32(_mm_sub_pi32(a01, b01), 12)), 0xB1);
		}
		{
			const __m64 x0 = block[0];
			const __m64 x1 = block[2];
			const __m64 x2 = block[4];
			const __m64 x3 = block[6];
			const __m64 x4 = block[8];
			const __m64 x5 = block[10];
			const __m64 x6 = block[12];
			const __m64 x7 = block[14];
			const __m64 tm765 = _mm_adds_pi16(_mm_adds_pi16(_mm_mulhi_pi16(x5, g_mpvidct_Tan3), x5), x3);
			const __m64 tm465 = _mm_subs_pi16(x5, _mm_adds_pi16(_mm_mulhi_pi16(g_mpvidct_Tan3, x3), x3));
			const __m64 tp17 = _mm_adds_pi16(_mm_mulhi_pi16(x7, g_mpvidct_Tan1), x1);
			const __m64 tm17 = _mm_subs_pi16(_mm_mulhi_pi16(g_mpvidct_Tan1, x1), x7);
			const __m64 tp26 = _mm_adds_pi16(_mm_mulhi_pi16(x6, g_mpvidct_Tan2), x2);
			const __m64 tm26 = _mm_subs_pi16(_mm_mulhi_pi16(g_mpvidct_Tan2, x2), x6);
			const __m64 b0 = _mm_adds_pi16(_mm_adds_pi16(tp17, tm765), g_mpvidct_OneCorr);
			const __m64 b3 = _mm_adds_pi16(_mm_subs_pi16(tm17, tm465), g_mpvidct_OneCorr);
			const __m64 s = _mm_adds_pi16(tm17, tm465);
			const __m64 t = _mm_subs_pi16(tp17, tm765);
			const __m64 sum = _mm_adds_pi16(t, b3);
			const __m64 difference = _mm_subs_pi16(t, b3);
			const __m64 b1 = _mm_or_si64(_mm_adds_pi16(sum, _mm_mulhi_pi16(g_mpvidct_Cos4, sum)), g_mpvidct_OneCorr);
			const __m64 b2 = _mm_or_si64(_mm_adds_pi16(_mm_mulhi_pi16(g_mpvidct_Cos4, difference), difference), g_mpvidct_OneCorr);
			const __m64 tp04 = _mm_adds_pi16(x4, x0);
			const __m64 tm04 = _mm_subs_pi16(x0, x4);
			const __m64 a0 = _mm_adds_pi16(_mm_adds_pi16(tp04, tp26), g_mpvidct_ColumnRound0);
			const __m64 a3 = _mm_adds_pi16(_mm_subs_pi16(tp04, tp26), g_mpvidct_ColumnRound1);
			const __m64 a1 = _mm_adds_pi16(_mm_adds_pi16(tm04, tm26), g_mpvidct_ColumnRound0);
			const __m64 a2 = _mm_adds_pi16(_mm_subs_pi16(tm04, tm26), g_mpvidct_ColumnRound1);
			block[0] = _mm_srai_pi16(_mm_adds_pi16(b0, a0), 5);
			block[2] = _mm_srai_pi16(_mm_adds_pi16(a1, b1), 5);
			block[4] = _mm_srai_pi16(_mm_adds_pi16(a2, b2), 5);
			block[6] = _mm_srai_pi16(_mm_adds_pi16(s, a3), 5);
			block[8] = _mm_srai_pi16(_mm_subs_pi16(a3, s), 5);
			block[10] = _mm_srai_pi16(_mm_subs_pi16(a2, b2), 5);
			block[12] = _mm_srai_pi16(_mm_subs_pi16(a1, b1), 5);
			block[14] = _mm_srai_pi16(_mm_subs_pi16(a0, b0), 5);
		}
		{
			const __m64 x0 = block[1];
			const __m64 x1 = block[3];
			const __m64 x2 = block[5];
			const __m64 x3 = block[7];
			const __m64 x4 = block[9];
			const __m64 x5 = block[11];
			const __m64 x6 = block[13];
			const __m64 x7 = block[15];
			const __m64 tm765 = _mm_adds_pi16(_mm_adds_pi16(_mm_mulhi_pi16(x5, g_mpvidct_Tan3), x5), x3);
			const __m64 tm465 = _mm_subs_pi16(x5, _mm_adds_pi16(_mm_mulhi_pi16(g_mpvidct_Tan3, x3), x3));
			const __m64 tp17 = _mm_adds_pi16(_mm_mulhi_pi16(x7, g_mpvidct_Tan1), x1);
			const __m64 tm17 = _mm_subs_pi16(_mm_mulhi_pi16(g_mpvidct_Tan1, x1), x7);
			const __m64 tp26 = _mm_adds_pi16(_mm_mulhi_pi16(x6, g_mpvidct_Tan2), x2);
			const __m64 tm26 = _mm_subs_pi16(_mm_mulhi_pi16(g_mpvidct_Tan2, x2), x6);
			const __m64 b0 = _mm_adds_pi16(_mm_adds_pi16(tp17, tm765), g_mpvidct_OneCorr);
			const __m64 b3 = _mm_adds_pi16(_mm_subs_pi16(tm17, tm465), g_mpvidct_OneCorr);
			const __m64 s = _mm_adds_pi16(tm17, tm465);
			const __m64 t = _mm_subs_pi16(tp17, tm765);
			const __m64 sum = _mm_adds_pi16(t, b3);
			const __m64 difference = _mm_subs_pi16(t, b3);
			const __m64 b1 = _mm_or_si64(_mm_adds_pi16(sum, _mm_mulhi_pi16(g_mpvidct_Cos4, sum)), g_mpvidct_OneCorr);
			const __m64 b2 = _mm_or_si64(_mm_adds_pi16(_mm_mulhi_pi16(g_mpvidct_Cos4, difference), difference), g_mpvidct_OneCorr);
			const __m64 tp04 = _mm_adds_pi16(x4, x0);
			const __m64 tm04 = _mm_subs_pi16(x0, x4);
			const __m64 a0 = _mm_adds_pi16(_mm_adds_pi16(tp04, tp26), g_mpvidct_ColumnRound0);
			const __m64 a3 = _mm_adds_pi16(_mm_subs_pi16(tp04, tp26), g_mpvidct_ColumnRound1);
			const __m64 a1 = _mm_adds_pi16(_mm_adds_pi16(tm04, tm26), g_mpvidct_ColumnRound0);
			const __m64 a2 = _mm_adds_pi16(_mm_subs_pi16(tm04, tm26), g_mpvidct_ColumnRound1);
			block[1] = _mm_srai_pi16(_mm_adds_pi16(b0, a0), 5);
			block[3] = _mm_srai_pi16(_mm_adds_pi16(a1, b1), 5);
			block[5] = _mm_srai_pi16(_mm_adds_pi16(a2, b2), 5);
			block[7] = _mm_srai_pi16(_mm_adds_pi16(s, a3), 5);
			block[9] = _mm_srai_pi16(_mm_subs_pi16(a3, s), 5);
			block[11] = _mm_srai_pi16(_mm_subs_pi16(a2, b2), 5);
			block[13] = _mm_srai_pi16(_mm_subs_pi16(a1, b1), 5);
			block[15] = _mm_srai_pi16(_mm_subs_pi16(a0, b0), 5);
		}
		_mm_empty();
	}
}  // extern "C"
