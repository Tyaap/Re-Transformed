// CRI DCT: the SSE2 inverse transform (Intel AP-945) and the thumbnail pel.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <emmintrin.h>

extern "C"
{
	// the SSE2 transform's constants (Intel AP-945): the row tables, roundings and tangents
	__declspec(align(16)) short g_mpvidct_OneCorrection[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };      // 0x00BBEC80
	__declspec(align(16)) int g_mpvidct_RowRounding[4] = { 2048, 2048, 2048, 2048 };          // 0x00BBEC90
	__declspec(align(16)) short g_mpvidct_ColumnRounding[8] = { 16, 16, 16, 16, 16, 16, 16, 16 };     // 0x00BBECA0
	__declspec(align(16)) short g_mpvidct_ColumnCorrection[8] = { 15, 15, 15, 15, 15, 15, 15, 15 };   // 0x00BBECB0
	__declspec(align(16)) short g_mpvidct_Tan1_16[8] = { 13036, 13036, 13036, 13036, 13036, 13036, 13036, 13036 };            // 0x00BBECC0
	__declspec(align(16)) short g_mpvidct_Tan2_16[8] = { 27146, 27146, 27146, 27146, 27146, 27146, 27146, 27146 };            // 0x00BBECD0
	__declspec(align(16)) short g_mpvidct_Tan3_16[8] = { -21746, -21746, -21746, -21746, -21746, -21746, -21746, -21746 };            // 0x00BBECE0
	__declspec(align(16)) short g_mpvidct_Cos4_16[8] = { -19195, -19195, -19195, -19195, -19195, -19195, -19195, -19195 };            // 0x00BBECF0
	__declspec(align(16)) short g_mpvidct_TableRows04[32] = {
		16384, 21407, 16384, 8867, 16384, -8867, 16384, -21407,
		16384, 8867, -16384, -21407, -16384, 21407, 16384, -8867,
		22725, 19266, 19266, -4520, 12873, -22725, 4520, -12873,
		12873, 4520, -22725, -12873, 4520, 19266, 19266, -22725
	};       // 0x00BBED00
	__declspec(align(16)) short g_mpvidct_TableRows17[32] = {
		22725, 29692, 22725, 12299, 22725, -12299, 22725, -29692,
		22725, 12299, -22725, -29692, -22725, 29692, 22725, -12299,
		31521, 26722, 26722, -6270, 17855, -31521, 6270, -17855,
		17855, 6270, -31521, -17855, 6270, 26722, 26722, -31521
	};       // 0x00BBED40
	__declspec(align(16)) short g_mpvidct_TableRows26[32] = {
		21407, 27969, 21407, 11585, 21407, -11585, 21407, -27969,
		21407, 11585, -21407, -27969, -21407, 27969, 21407, -11585,
		29692, 25172, 25172, -5906, 16819, -29692, 5906, -16819,
		16819, 5906, -29692, -16819, 5906, 25172, 25172, -29692
	};       // 0x00BBED80
	__declspec(align(16)) short g_mpvidct_TableRows35[32] = {
		19266, 25172, 19266, 10426, 19266, -10426, 19266, -25172,
		19266, 10426, -19266, -25172, -19266, 25172, 19266, -10426,
		26722, 22654, 22654, -5315, 15137, -26722, 5315, -15137,
		15137, 5315, -26722, -15137, 5315, 22654, 22654, -26722
	};       // 0x00BBEDC0

	// nothing to set up in this version
	void DCT_Isse2Init()
	{
	}

	// The SSE2 inverse DCT of an 8x8 block (signed 16-bit coefficients to 16-bit pels), written in
	// assembly (the Intel AP-945 transform): without AC coefficients (hasAc 0) every pel is
	// the DC coefficient / 8 rounded half away from zero; otherwise the rows are transformed with
	// pmaddwd against the cosine tables (rows 0/4, 1/7, 2/6, 3/5 share one), rounded and shifted by
	// 12, then the columns with the tangent constants, rounded and shifted by 5.
	__declspec(naked) void mpvidct_TransformSse2(const short* coefficients, short* out, int hasAc)
	{
		__asm
		{
			cmp dword ptr[esp + 0xc], 0
			jne transform
			; the DC coefficient alone : (dc + 4) >> 3, or -((4 - dc) >> 3) when negative, kept in hasAc's slot
			mov eax, dword ptr[esp + 4]
			movzx eax, word ptr[eax]
			test ax, ax
			movsx ecx, ax
			jge positive
			mov edx, 4
			sub edx, ecx
			sar edx, 3
			neg edx
			movzx eax, dx
			mov dword ptr[esp + 0xc], eax
			jmp splat
			positive :
			add ecx, 4
				sar ecx, 3
				movzx edx, cx
				mov dword ptr[esp + 0xc], edx
				splat :
			mov cx, word ptr[esp + 0xc]
				pinsrw xmm0, ecx, 0
				pshuflw xmm1, xmm0, 0
				pshufd xmm1, xmm1, 0
				mov edx, dword ptr[esp + 8]
				movdqa xmmword ptr[edx], xmm1
				movdqa xmmword ptr[edx + 0x10], xmm1
				movdqa xmmword ptr[edx + 0x20], xmm1
				movdqa xmmword ptr[edx + 0x30], xmm1
				movdqa xmmword ptr[edx + 0x40], xmm1
				movdqa xmmword ptr[edx + 0x50], xmm1
				movdqa xmmword ptr[edx + 0x60], xmm1
				movdqa xmmword ptr[edx + 0x70], xmm1
				emms
				ret
				transform :
			push esi
				mov eax, dword ptr[esp + 8]
				mov edx, dword ptr[esp + 0xc]
				; the row pass, two rows at a time : rows 0 and 2, 4 and 6, 3 and 1, 5 and 7 (to the pels)
				movdqa xmm0, xmmword ptr[eax]
				lea esi, g_mpvidct_TableRows04
				movdqa xmm4, xmmword ptr[eax + 0x20]
				lea ecx, g_mpvidct_TableRows26
				pshuflw xmm0, xmm0, 0xd8
				pshufd xmm1, xmm0, 0
				pmaddwd xmm1, xmmword ptr[esi]
				pshufd xmm3, xmm0, 0x55
				pshufhw xmm0, xmm0, 0xd8
				pmaddwd xmm3, xmmword ptr[esi + 0x20]
				pshufd xmm2, xmm0, 0xaa
				pshufd xmm0, xmm0, 0xff
				pmaddwd xmm2, xmmword ptr[esi + 0x10]
				pshufhw xmm4, xmm4, 0xd8
				paddd xmm1, xmmword ptr g_mpvidct_RowRounding
				pshuflw xmm4, xmm4, 0xd8
				pmaddwd xmm0, xmmword ptr[esi + 0x30]
				pshufd xmm5, xmm4, 0
				pshufd xmm6, xmm4, 0xaa
				pmaddwd xmm5, xmmword ptr[ecx]
				paddd xmm1, xmm2
				movdqa xmm2, xmm1
				pshufd xmm7, xmm4, 0x55
				pmaddwd xmm6, xmmword ptr[ecx + 0x10]
				paddd xmm0, xmm3
				pshufd xmm4, xmm4, 0xff
				psubd xmm2, xmm0
				pmaddwd xmm7, xmmword ptr[ecx + 0x20]
				paddd xmm0, xmm1
				psrad xmm2, 0xc
				paddd xmm5, xmmword ptr g_mpvidct_RowRounding
				pmaddwd xmm4, xmmword ptr[ecx + 0x30]
				paddd xmm5, xmm6
				movdqa xmm6, xmm5
				psrad xmm0, 0xc
				pshufd xmm2, xmm2, 0x1b
				packssdw xmm0, xmm2
				paddd xmm4, xmm7
				psubd xmm6, xmm4
				paddd xmm4, xmm5
				psrad xmm6, 0xc
				psrad xmm4, 0xc
				pshufd xmm6, xmm6, 0x1b
				packssdw xmm4, xmm6
				movdqa xmmword ptr[edx], xmm0
				movdqa xmmword ptr[edx + 0x20], xmm4
				movdqa xmm0, xmmword ptr[eax + 0x40]
				movdqa xmm4, xmmword ptr[eax + 0x60]
				pshuflw xmm0, xmm0, 0xd8
				pshufd xmm1, xmm0, 0
				pmaddwd xmm1, xmmword ptr[esi]
				pshufd xmm3, xmm0, 0x55
				pshufhw xmm0, xmm0, 0xd8
				pmaddwd xmm3, xmmword ptr[esi + 0x20]
				pshufd xmm2, xmm0, 0xaa
				pshufd xmm0, xmm0, 0xff
				pmaddwd xmm2, xmmword ptr[esi + 0x10]
				pshufhw xmm4, xmm4, 0xd8
				paddd xmm1, xmmword ptr g_mpvidct_RowRounding
				pshuflw xmm4, xmm4, 0xd8
				pmaddwd xmm0, xmmword ptr[esi + 0x30]
				pshufd xmm5, xmm4, 0
				pshufd xmm6, xmm4, 0xaa
				pmaddwd xmm5, xmmword ptr[ecx]
				paddd xmm1, xmm2
				movdqa xmm2, xmm1
				pshufd xmm7, xmm4, 0x55
				pmaddwd xmm6, xmmword ptr[ecx + 0x10]
				paddd xmm0, xmm3
				pshufd xmm4, xmm4, 0xff
				psubd xmm2, xmm0
				pmaddwd xmm7, xmmword ptr[ecx + 0x20]
				paddd xmm0, xmm1
				psrad xmm2, 0xc
				paddd xmm5, xmmword ptr g_mpvidct_RowRounding
				pmaddwd xmm4, xmmword ptr[ecx + 0x30]
				paddd xmm5, xmm6
				movdqa xmm6, xmm5
				psrad xmm0, 0xc
				pshufd xmm2, xmm2, 0x1b
				packssdw xmm0, xmm2
				paddd xmm4, xmm7
				psubd xmm6, xmm4
				paddd xmm4, xmm5
				psrad xmm6, 0xc
				psrad xmm4, 0xc
				pshufd xmm6, xmm6, 0x1b
				packssdw xmm4, xmm6
				movdqa xmmword ptr[edx + 0x40], xmm0
				movdqa xmmword ptr[edx + 0x60], xmm4
				movdqa xmm0, xmmword ptr[eax + 0x30]
				lea esi, g_mpvidct_TableRows35
				movdqa xmm4, xmmword ptr[eax + 0x10]
				lea ecx, g_mpvidct_TableRows17
				pshuflw xmm0, xmm0, 0xd8
				pshufd xmm1, xmm0, 0
				pmaddwd xmm1, xmmword ptr[esi]
				pshufd xmm3, xmm0, 0x55
				pshufhw xmm0, xmm0, 0xd8
				pmaddwd xmm3, xmmword ptr[esi + 0x20]
				pshufd xmm2, xmm0, 0xaa
				pshufd xmm0, xmm0, 0xff
				pmaddwd xmm2, xmmword ptr[esi + 0x10]
				pshufhw xmm4, xmm4, 0xd8
				paddd xmm1, xmmword ptr g_mpvidct_RowRounding
				pshuflw xmm4, xmm4, 0xd8
				pmaddwd xmm0, xmmword ptr[esi + 0x30]
				pshufd xmm5, xmm4, 0
				pshufd xmm6, xmm4, 0xaa
				pmaddwd xmm5, xmmword ptr[ecx]
				paddd xmm1, xmm2
				movdqa xmm2, xmm1
				pshufd xmm7, xmm4, 0x55
				pmaddwd xmm6, xmmword ptr[ecx + 0x10]
				paddd xmm0, xmm3
				pshufd xmm4, xmm4, 0xff
				psubd xmm2, xmm0
				pmaddwd xmm7, xmmword ptr[ecx + 0x20]
				paddd xmm0, xmm1
				psrad xmm2, 0xc
				paddd xmm5, xmmword ptr g_mpvidct_RowRounding
				pmaddwd xmm4, xmmword ptr[ecx + 0x30]
				paddd xmm5, xmm6
				movdqa xmm6, xmm5
				psrad xmm0, 0xc
				pshufd xmm2, xmm2, 0x1b
				packssdw xmm0, xmm2
				paddd xmm4, xmm7
				psubd xmm6, xmm4
				paddd xmm4, xmm5
				psrad xmm6, 0xc
				psrad xmm4, 0xc
				pshufd xmm6, xmm6, 0x1b
				packssdw xmm4, xmm6
				movdqa xmmword ptr[edx + 0x30], xmm0
				movdqa xmmword ptr[edx + 0x10], xmm4
				movdqa xmm0, xmmword ptr[eax + 0x50]
				movdqa xmm4, xmmword ptr[eax + 0x70]
				pshuflw xmm0, xmm0, 0xd8
				pshufd xmm1, xmm0, 0
				pmaddwd xmm1, xmmword ptr[esi]
				pshufd xmm3, xmm0, 0x55
				pshufhw xmm0, xmm0, 0xd8
				pmaddwd xmm3, xmmword ptr[esi + 0x20]
				pshufd xmm2, xmm0, 0xaa
				pshufd xmm0, xmm0, 0xff
				pmaddwd xmm2, xmmword ptr[esi + 0x10]
				pshufhw xmm4, xmm4, 0xd8
				paddd xmm1, xmmword ptr g_mpvidct_RowRounding
				pshuflw xmm4, xmm4, 0xd8
				pmaddwd xmm0, xmmword ptr[esi + 0x30]
				pshufd xmm5, xmm4, 0
				pshufd xmm6, xmm4, 0xaa
				pmaddwd xmm5, xmmword ptr[ecx]
				paddd xmm1, xmm2
				movdqa xmm2, xmm1
				pshufd xmm7, xmm4, 0x55
				pmaddwd xmm6, xmmword ptr[ecx + 0x10]
				paddd xmm0, xmm3
				pshufd xmm4, xmm4, 0xff
				psubd xmm2, xmm0
				pmaddwd xmm7, xmmword ptr[ecx + 0x20]
				paddd xmm0, xmm1
				psrad xmm2, 0xc
				paddd xmm5, xmmword ptr g_mpvidct_RowRounding
				pmaddwd xmm4, xmmword ptr[ecx + 0x30]
				paddd xmm5, xmm6
				movdqa xmm6, xmm5
				psrad xmm0, 0xc
				pshufd xmm2, xmm2, 0x1b
				packssdw xmm0, xmm2
				paddd xmm4, xmm7
				psubd xmm6, xmm4
				paddd xmm4, xmm5
				psrad xmm6, 0xc
				psrad xmm4, 0xc
				pshufd xmm6, xmm6, 0x1b
				packssdw xmm4, xmm6
				; the column pass, all eight columns at once(rows 1 and 7, 3 and 5 still in xmm0 / xmm4)
				movdqa xmm1, xmmword ptr g_mpvidct_Tan3_16
				movdqa xmm2, xmm0
				movdqa xmm3, xmmword ptr[edx + 0x30]
				pmulhw xmm0, xmm1
				pmulhw xmm1, xmm3
				movdqa xmm5, xmmword ptr g_mpvidct_Tan1_16
				movdqa xmm6, xmm4
				pmulhw xmm4, xmm5
				paddsw xmm0, xmm2
				pmulhw xmm5, xmmword ptr[edx + 0x10]
				paddsw xmm1, xmm3
				movdqa xmm7, xmmword ptr[edx + 0x60]
				paddsw xmm0, xmm3
				movdqa xmm3, xmmword ptr g_mpvidct_Tan2_16
				psubsw xmm2, xmm1
				pmulhw xmm7, xmm3
				movdqa xmm1, xmm0
				pmulhw xmm3, xmmword ptr[edx + 0x20]
				psubsw xmm5, xmm6
				paddsw xmm4, xmmword ptr[edx + 0x10]
				paddsw xmm0, xmm4
				paddsw xmm0, xmmword ptr g_mpvidct_OneCorrection
				psubsw xmm4, xmm1
				movdqa xmm6, xmm5
				psubsw xmm5, xmm2
				paddsw xmm5, xmmword ptr g_mpvidct_OneCorrection
				paddsw xmm6, xmm2
				movdqa xmmword ptr[edx + 0x70], xmm0
				movdqa xmm1, xmm4
				movdqa xmm0, xmmword ptr g_mpvidct_Cos4_16
				paddsw xmm4, xmm5
				movdqa xmm2, xmmword ptr g_mpvidct_Cos4_16
				pmulhw xmm2, xmm4
				movdqa xmmword ptr[edx + 0x30], xmm6
				psubsw xmm1, xmm5
				paddsw xmm7, xmmword ptr[edx + 0x20]
				psubsw xmm3, xmmword ptr[edx + 0x60]
				movdqa xmm6, xmmword ptr[edx]
				pmulhw xmm0, xmm1
				movdqa xmm5, xmmword ptr[edx + 0x40]
				paddsw xmm5, xmm6
				psubsw xmm6, xmmword ptr[edx + 0x40]
				paddsw xmm4, xmm2
				por xmm4, xmmword ptr g_mpvidct_OneCorrection
				paddsw xmm0, xmm1
				por xmm0, xmmword ptr g_mpvidct_OneCorrection
				movdqa xmm2, xmm5
				paddsw xmm5, xmm7
				movdqa xmm1, xmm6
				paddsw xmm5, xmmword ptr g_mpvidct_ColumnRounding
				psubsw xmm2, xmm7
				movdqa xmm7, xmmword ptr[edx + 0x70]
				paddsw xmm6, xmm3
				paddsw xmm6, xmmword ptr g_mpvidct_ColumnRounding
				paddsw xmm7, xmm5
				psraw xmm7, 5
				psubsw xmm1, xmm3
				paddsw xmm1, xmmword ptr g_mpvidct_ColumnCorrection
				movdqa xmm3, xmm6
				paddsw xmm2, xmmword ptr g_mpvidct_ColumnCorrection
				paddsw xmm6, xmm4
				movdqa xmmword ptr[edx], xmm7
				psraw xmm6, 5
				movdqa xmm7, xmm1
				paddsw xmm1, xmm0
				movdqa xmmword ptr[edx + 0x10], xmm6
				psraw xmm1, 5
				movdqa xmm6, xmmword ptr[edx + 0x30]
				psubsw xmm7, xmm0
				psraw xmm7, 5
				movdqa xmmword ptr[edx + 0x20], xmm1
				psubsw xmm5, xmmword ptr[edx + 0x70]
				psraw xmm5, 5
				movdqa xmmword ptr[edx + 0x70], xmm5
				psubsw xmm3, xmm4
				paddsw xmm6, xmm2
				psubsw xmm2, xmmword ptr[edx + 0x30]
				psraw xmm6, 5
				psraw xmm2, 5
				movdqa xmmword ptr[edx + 0x30], xmm6
				psraw xmm3, 5
				movdqa xmmword ptr[edx + 0x40], xmm2
				movdqa xmmword ptr[edx + 0x50], xmm7
				movdqa xmmword ptr[edx + 0x60], xmm3
				emms
				pop esi
				ret
		}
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
