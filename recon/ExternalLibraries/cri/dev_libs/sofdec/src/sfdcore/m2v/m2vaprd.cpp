// CRI M2V: the motion compensation prediction blocks (MMX / SSE: put or average, whole or half pel, 8 or 16 wide) and their selection.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"

extern "C"
{
	extern MpvMcBlockFn g_mpvmc_TableMmx[16];                                       // 0x00A5D8B0
	extern MpvMcBlockFn g_mpvmc_TableSse[16];                                       // 0x00A5D8F0
	// the MMX constants of the hand-written blocks: the rounding of a four-pel sum (+2 per word), the low
	// bit cleared from every byte (before a halving shift) and one per byte
	extern const unsigned __int64 g_mpvmc_RoundWords2;   // 0x00A5D930
	extern const unsigned __int64 g_mpvmc_BytesFE;       // 0x00A5D938
	extern const unsigned __int64 g_mpvmc_Bytes01;       // 0x00A5D940
	MpvMcBlockFn* g_mpvmc_Table;                                           // 0x00FDF908
}

extern "C"
{
	// the motion compensation for the processor
	void mpvmc_SelectMc()
	{
		if (cft_IsSse() != 0)
		{
			g_mpvmc_Table = g_mpvmc_TableSse;
			return;
		}
		if (cft_IsMmx() != 0)
		{
			g_mpvmc_Table = g_mpvmc_TableMmx;
			return;
		}
		for (;;)
		{
		}
	}

	void mpvmc_mmx_PutV8(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				add esi, eax
L1:
				movq mm2, qword ptr [ebx]
				add ebx, eax
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, mm2
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [ebx]
				add ebx, eax
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w08_a0_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
L1:
			movq mm0, qword ptr [esi]
			add esi, eax
			movq mm2, qword ptr [ebx]
			add ebx, eax
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq qword ptr [edi], mm0
			add edi, eax
			loop L1
			emms
		}
	}

	void m2vaprd_Func_h1v1_w08_a0_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov esi, source
			mov edi, target
			mov ebx, lineOffset
			add ebx, esi
			movq mm7, qword ptr g_mpvmc_RoundWords2
			mov ecx, rows
L1:
			pxor mm0, mm0
			movq mm1, qword ptr [esi]
			movq mm3, mm1
			movq mm2, qword ptr [esi + 1]
			movq mm4, mm2
			punpcklbw mm1, mm0
			punpcklbw mm2, mm0
			add esi, eax
			punpckhbw mm3, mm0
			punpckhbw mm4, mm0
			paddw mm1, mm2
			paddw mm3, mm4
			movq mm2, qword ptr [ebx]
			movq mm5, mm2
			movq mm4, qword ptr [ebx + 1]
			movq mm6, mm4
			punpcklbw mm2, mm0
			punpcklbw mm4, mm0
			add ebx, eax
			punpckhbw mm5, mm0
			punpckhbw mm6, mm0
			paddw mm1, mm2
			paddw mm3, mm5
			paddw mm1, mm4
			paddw mm3, mm6
			paddw mm1, mm7
			paddw mm3, mm7
			psrlw mm1, 2
			psrlw mm3, 2
			packuswb mm1, mm0
			packuswb mm0, mm3
			por mm1, mm0
			movq qword ptr [edi], mm1
			add edi, eax
			loop L1
			emms
		}
	}

	void mpvmc_mmx_PutV16(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
L1:
				movq mm2, qword ptr [ebx]
				movq mm3, qword ptr [ebx + edx]
				add ebx, eax
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, mm2
				movq mm1, mm3
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [ebx]
				movq mm3, qword ptr [ebx + edx]
				add ebx, eax
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w16_a0_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
L1:
			movq mm0, qword ptr [esi]
			movq mm1, qword ptr [esi + edx]
			add esi, eax
			movq mm2, qword ptr [ebx]
			movq mm3, qword ptr [ebx + edx]
			add ebx, eax
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq mm4, mm1
			pand mm4, mm3
			pxor mm1, mm3
			movq mm3, mm1
			pand mm1, mm5
			pand mm3, mm6
			psrlq mm1, 1
			paddusb mm1, mm3
			paddusb mm1, mm4
			movq qword ptr [edi], mm0
			movq qword ptr [edi + edx], mm1
			add edi, eax
			loop L1
			emms
		}
	}

	void m2vaprd_Func_h1v1_w16_a0_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			mov ebx, lineOffset
			add ebx, esi
			movq mm7, qword ptr g_mpvmc_RoundWords2
			mov ecx, rows
L1:
			pxor mm0, mm0
			movq mm1, qword ptr [esi]
			movq mm3, mm1
			movq mm2, qword ptr [esi + 1]
			movq mm4, mm2
			punpcklbw mm1, mm0
			punpcklbw mm2, mm0
			punpckhbw mm3, mm0
			punpckhbw mm4, mm0
			paddw mm1, mm2
			paddw mm3, mm4
			movq mm2, qword ptr [ebx]
			movq mm5, mm2
			movq mm4, qword ptr [ebx + 1]
			movq mm6, mm4
			punpcklbw mm2, mm0
			punpcklbw mm4, mm0
			punpckhbw mm5, mm0
			punpckhbw mm6, mm0
			paddw mm1, mm2
			paddw mm3, mm5
			paddw mm1, mm4
			paddw mm3, mm6
			paddw mm1, mm7
			paddw mm3, mm7
			psrlw mm1, 2
			psrlw mm3, 2
			packuswb mm1, mm0
			packuswb mm0, mm3
			por mm1, mm0
			movq qword ptr [edi], mm1
			pxor mm0, mm0
			movq mm1, qword ptr [esi + edx]
			movq mm3, mm1
			movq mm2, qword ptr [esi + edx + 1]
			movq mm4, mm2
			punpcklbw mm1, mm0
			punpcklbw mm2, mm0
			add esi, eax
			punpckhbw mm3, mm0
			punpckhbw mm4, mm0
			paddw mm1, mm2
			paddw mm3, mm4
			movq mm2, qword ptr [ebx + edx]
			movq mm5, mm2
			movq mm4, qword ptr [ebx + edx + 1]
			movq mm6, mm4
			punpcklbw mm2, mm0
			punpcklbw mm4, mm0
			add ebx, eax
			punpckhbw mm5, mm0
			punpckhbw mm6, mm0
			paddw mm1, mm2
			paddw mm3, mm5
			paddw mm1, mm4
			paddw mm3, mm6
			paddw mm1, mm7
			paddw mm3, mm7
			psrlw mm1, 2
			psrlw mm3, 2
			packuswb mm1, mm0
			packuswb mm0, mm3
			por mm1, mm0
			movq qword ptr [edi + edx], mm1
			add edi, eax
			sub cx, 1
			jne L1
			emms
		}
	}

	void m2vaprd_Func_h0v0_w08_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (rows == 8)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				emms
			}
		}
	}

	void mpvmc_mmx_AvgV8(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				add esi, eax
L1:
				movq mm1, qword ptr [ebx]
				add ebx, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm1
				pxor mm0, mm1
				movq mm1, mm0
				pand mm0, mm5
				pand mm1, mm6
				psrlq mm0, 1
				paddusb mm0, mm1
				paddusb mm0, mm4
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, mm1
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm1, qword ptr [ebx]
				add ebx, eax
				movq mm2, qword ptr [edi]
				movq mm4, mm0
				pand mm4, mm1
				pxor mm0, mm1
				movq mm1, mm0
				pand mm0, mm5
				pand mm1, mm6
				psrlq mm0, 1
				paddusb mm0, mm1
				paddusb mm0, mm4
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq qword ptr [edi], mm0
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w08_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
L1:
			movq mm0, qword ptr [esi]
			add esi, eax
			movq mm1, qword ptr [ebx]
			add ebx, eax
			movq mm2, qword ptr [edi]
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq mm4, mm1
			pand mm4, mm3
			pxor mm1, mm3
			movq mm3, mm1
			pand mm1, mm5
			pand mm3, mm6
			psrlq mm1, 1
			paddusb mm1, mm3
			paddusb mm1, mm4
			movq qword ptr [edi], mm0
			add edi, eax
			loop L1
			emms
		}
	}

	void m2vaprd_Func_h1v1_w08_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov esi, source
			mov edi, target
			mov ebx, lineOffset
			add ebx, esi
			movq mm7, qword ptr g_mpvmc_RoundWords2
			mov ecx, rows
L1:
			pxor mm0, mm0
			movq mm1, qword ptr [esi]
			movq mm3, mm1
			movq mm2, qword ptr [esi + 1]
			movq mm4, mm2
			punpcklbw mm1, mm0
			punpcklbw mm2, mm0
			add esi, eax
			punpckhbw mm3, mm0
			punpckhbw mm4, mm0
			paddw mm1, mm2
			paddw mm3, mm4
			movq mm2, qword ptr [ebx]
			movq mm5, mm2
			movq mm4, qword ptr [ebx + 1]
			movq mm6, mm4
			punpcklbw mm2, mm0
			punpcklbw mm4, mm0
			add ebx, eax
			punpckhbw mm5, mm0
			punpckhbw mm6, mm0
			paddw mm1, mm2
			paddw mm3, mm5
			paddw mm1, mm4
			paddw mm3, mm6
			paddw mm1, mm7
			paddw mm3, mm7
			psrlw mm1, 2
			psrlw mm3, 2
			packuswb mm1, mm0
			packuswb mm0, mm3
			por mm1, mm0
			movq mm2, qword ptr [edi]
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
			movq mm4, mm1
			pand mm4, mm2
			pxor mm1, mm2
			movq mm2, mm1
			pand mm1, mm5
			pand mm2, mm6
			psrlq mm1, 1
			paddusb mm1, mm2
			paddusb mm1, mm4
			movq qword ptr [edi], mm1
			add edi, eax
			sub ecx, 1
			jne L1
			emms
		}
	}

	// The whole-pixel copies and averages of 16 wide blocks (this, h0v0_w16_a0 / a1 _sse) and the SSE 8
	// wide average (h0v0_w08_a1_sse).
	void m2vaprd_Func_h0v0_w16_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (rows == 16)
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				movq mm5, qword ptr g_mpvmc_BytesFE
				movq mm6, qword ptr g_mpvmc_Bytes01
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				movq mm4, mm0
				pand mm4, mm2
				pxor mm0, mm2
				movq mm2, mm0
				pand mm0, mm5
				pand mm2, mm6
				psrlq mm0, 1
				paddusb mm0, mm2
				paddusb mm0, mm4
				movq mm4, mm1
				pand mm4, mm3
				pxor mm1, mm3
				movq mm3, mm1
				pand mm1, mm5
				pand mm3, mm6
				psrlq mm1, 1
				paddusb mm1, mm3
				paddusb mm1, mm4
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				emms
			}
		}
	}

	void m2vaprd_Func_h0v1_w16_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			mov ebx, lineOffset
			add ebx, esi
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
			mov ecx, rows
L1:
			movq mm0, qword ptr [esi]
			movq mm1, qword ptr [esi + edx]
			add esi, eax
			movq mm2, qword ptr [ebx]
			movq mm3, qword ptr [ebx + edx]
			add ebx, eax
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq mm4, mm1
			pand mm4, mm3
			pxor mm1, mm3
			movq mm3, mm1
			pand mm1, mm5
			pand mm3, mm6
			psrlq mm1, 1
			paddusb mm1, mm3
			paddusb mm1, mm4
			movq mm2, qword ptr [edi]
			movq mm3, qword ptr [edi + edx]
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq mm4, mm1
			pand mm4, mm3
			pxor mm1, mm3
			movq mm3, mm1
			pand mm1, mm5
			pand mm3, mm6
			psrlq mm1, 1
			paddusb mm1, mm3
			paddusb mm1, mm4
			movq qword ptr [edi], mm0
			movq qword ptr [edi + edx], mm1
			add edi, eax
			sub ecx, 1
			jne L1
			emms
		}
	}

	void m2vaprd_Func_h1v0_w16_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
L1:
			movq mm0, qword ptr [esi]
			movq mm1, qword ptr [esi + edx]
			add esi, eax
			movq mm2, qword ptr [ebx]
			movq mm3, qword ptr [ebx + edx]
			add ebx, eax
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq mm4, mm1
			pand mm4, mm3
			pxor mm1, mm3
			movq mm3, mm1
			pand mm1, mm5
			pand mm3, mm6
			psrlq mm1, 1
			paddusb mm1, mm3
			paddusb mm1, mm4
			movq mm2, qword ptr [edi]
			movq mm3, qword ptr [edi + edx]
			movq mm4, mm0
			pand mm4, mm2
			pxor mm0, mm2
			movq mm2, mm0
			pand mm0, mm5
			pand mm2, mm6
			psrlq mm0, 1
			paddusb mm0, mm2
			paddusb mm0, mm4
			movq mm4, mm1
			pand mm4, mm3
			pxor mm1, mm3
			movq mm3, mm1
			pand mm1, mm5
			pand mm3, mm6
			psrlq mm1, 1
			paddusb mm1, mm3
			paddusb mm1, mm4
			movq qword ptr [edi], mm0
			movq qword ptr [edi + edx], mm1
			add edi, eax
			sub ecx, 1
			jne L1
			emms
		}
	}

	void m2vaprd_Func_h1v1_w16_a1_mmx(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			mov ebx, lineOffset
			add ebx, esi
			movq mm7, qword ptr g_mpvmc_RoundWords2
			mov ecx, rows
L1:
			pxor mm0, mm0
			movq mm1, qword ptr [esi]
			movq mm3, mm1
			movq mm2, qword ptr [esi + 1]
			movq mm4, mm2
			punpcklbw mm1, mm0
			punpcklbw mm2, mm0
			punpckhbw mm3, mm0
			punpckhbw mm4, mm0
			paddw mm1, mm2
			paddw mm3, mm4
			movq mm2, qword ptr [ebx]
			movq mm5, mm2
			movq mm4, qword ptr [ebx + 1]
			movq mm6, mm4
			punpcklbw mm2, mm0
			punpcklbw mm4, mm0
			punpckhbw mm5, mm0
			punpckhbw mm6, mm0
			paddw mm1, mm2
			paddw mm3, mm5
			paddw mm1, mm4
			paddw mm3, mm6
			paddw mm1, mm7
			paddw mm3, mm7
			psrlw mm1, 2
			psrlw mm3, 2
			packuswb mm1, mm0
			packuswb mm0, mm3
			por mm1, mm0
			movq mm2, qword ptr [edi]
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
			movq mm4, mm1
			pand mm4, mm2
			pxor mm1, mm2
			movq mm2, mm1
			pand mm1, mm5
			pand mm2, mm6
			psrlq mm1, 1
			paddusb mm1, mm2
			paddusb mm1, mm4
			movq qword ptr [edi], mm1
			pxor mm0, mm0
			movq mm1, qword ptr [esi + edx]
			movq mm3, mm1
			movq mm2, qword ptr [esi + edx + 1]
			movq mm4, mm2
			punpcklbw mm1, mm0
			punpcklbw mm2, mm0
			add esi, eax
			punpckhbw mm3, mm0
			punpckhbw mm4, mm0
			paddw mm1, mm2
			paddw mm3, mm4
			movq mm2, qword ptr [ebx + edx]
			movq mm5, mm2
			movq mm4, qword ptr [ebx + edx + 1]
			movq mm6, mm4
			punpcklbw mm2, mm0
			punpcklbw mm4, mm0
			add ebx, eax
			punpckhbw mm5, mm0
			punpckhbw mm6, mm0
			paddw mm1, mm2
			paddw mm3, mm5
			paddw mm1, mm4
			paddw mm3, mm6
			paddw mm1, mm7
			paddw mm3, mm7
			psrlw mm1, 2
			psrlw mm3, 2
			packuswb mm1, mm0
			packuswb mm0, mm3
			por mm1, mm0
			movq mm2, qword ptr [edi + edx]
			movq mm5, qword ptr g_mpvmc_BytesFE
			movq mm6, qword ptr g_mpvmc_Bytes01
			movq mm4, mm1
			pand mm4, mm2
			pxor mm1, mm2
			movq mm2, mm1
			pand mm1, mm5
			pand mm2, mm6
			psrlq mm1, 1
			paddusb mm1, mm2
			paddusb mm1, mm4
			movq qword ptr [edi + edx], mm1
			add edi, eax
			sub cx, 1
			jne L1
			emms
		}
	}

	void m2vaprd_Func_h0v0_w08_a0_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (rows == 8)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq qword ptr [edi], mm0
				add edi, eax
				emms
			}
		}
	}

	void mpvmc_sse_PutV8(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
				movq mm0, qword ptr [esi]
				add esi, eax
L1:
				movq mm2, qword ptr [ebx]
				add ebx, eax
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, mm2
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [ebx]
				add ebx, eax
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w08_a0_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
L1:
			movq mm0, qword ptr [esi]
			add esi, eax
			movq mm2, qword ptr [ebx]
			add ebx, eax
			pavgb mm0, mm2
			movq qword ptr [edi], mm0
			add edi, eax
			loop L1
			emms
		}
	}

	void mpvmc_sse_PutHV8(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, eax
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
L1:
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm1, mm6
				por mm6, mm0
				movq mm5, mm4
				movq mm3, mm4
				pxor mm4, mm2
				pavgb mm5, mm2
				pand mm6, mm4
				pand mm6, mm7
				psubb mm5, mm6
				movq qword ptr [edi], mm5
				add edi, eax
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm0, mm6
				por mm6, mm1
				movq mm5, mm4
				movq mm2, mm4
				pxor mm4, mm3
				pavgb mm5, mm3
				pand mm6, mm4
				pand mm6, mm7
				psubb mm5, mm6
				movq qword ptr [edi], mm5
				add edi, eax
				sub ecx, 2
				jne L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
				movq mm3, qword ptr [ebx]
				movq mm4, qword ptr [ebx + 1]
				add ebx, eax
				movq mm5, mm3
				pavgb mm3, mm4
				pxor mm5, mm4
				por mm5, mm0
				movq mm4, mm3
				pxor mm3, mm2
				pavgb mm4, mm2
				pand mm5, mm3
				pand mm5, mm7
				psubb mm4, mm5
				movq qword ptr [edi], mm4
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h0v0_w16_a0_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (rows == 16)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 8]
				add esi, eax
				movq qword ptr [edi], mm0
				movq qword ptr [edi + 8], mm1
				add edi, eax
				emms
			}
		}
	}

	void mpvmc_sse_PutV16(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
L1:
				movq mm2, qword ptr [ebx]
				movq mm3, qword ptr [ebx + edx]
				add ebx, eax
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, mm2
				movq mm1, mm3
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [ebx]
				movq mm3, qword ptr [ebx + edx]
				add ebx, eax
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w16_a0_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
L1:
			movq mm0, qword ptr [esi]
			movq mm1, qword ptr [esi + edx]
			add esi, eax
			movq mm2, qword ptr [ebx]
			movq mm3, qword ptr [ebx + edx]
			add ebx, eax
			pavgb mm0, mm2
			pavgb mm1, mm3
			movq qword ptr [edi], mm0
			movq qword ptr [edi + edx], mm1
			add edi, eax
			loop L1
			emms
		}
	}

	void mpvmc_sse_PutHV16(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, eax
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
L1:
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm1, mm6
				por mm6, mm0
				movq mm5, mm4
				movq mm3, mm4
				pxor mm4, mm2
				pavgb mm5, mm2
				pand mm6, mm4
				pand mm6, mm7
				psubb mm5, mm6
				movq qword ptr [edi], mm5
				add edi, eax
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm0, mm6
				por mm6, mm1
				movq mm5, mm4
				movq mm2, mm4
				pxor mm4, mm3
				pavgb mm5, mm3
				pand mm6, mm4
				pand mm6, mm7
				psubb mm5, mm6
				movq qword ptr [edi], mm5
				add edi, eax
				sub ecx, 2
				jne L1
				mov esi, source
				mov edi, target
				mov ebx, eax
				add ebx, esi
				add esi, 8
				add edi, 8
				add ebx, 8
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
L2:
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm1, mm6
				por mm6, mm0
				movq mm5, mm4
				movq mm3, mm4
				pxor mm4, mm2
				pavgb mm5, mm2
				pand mm6, mm4
				pand mm6, mm7
				psubb mm5, mm6
				movq qword ptr [edi], mm5
				add edi, eax
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm0, mm6
				por mm6, mm1
				movq mm5, mm4
				movq mm2, mm4
				pxor mm4, mm3
				pavgb mm5, mm3
				pand mm6, mm4
				pand mm6, mm7
				psubb mm5, mm6
				movq qword ptr [edi], mm5
				add edi, eax
				sub ecx, 2
				jne L2
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L3:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
				movq mm3, qword ptr [ebx]
				movq mm4, qword ptr [ebx + 1]
				movq mm5, mm3
				pavgb mm3, mm4
				pxor mm5, mm4
				por mm5, mm0
				movq mm4, mm3
				pxor mm3, mm2
				pavgb mm4, mm2
				pand mm5, mm3
				pand mm5, mm7
				psubb mm4, mm5
				movq qword ptr [edi], mm4
				movq mm0, qword ptr [esi + 8]
				movq mm1, qword ptr [esi + 9]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
				movq mm3, qword ptr [ebx + 8]
				movq mm4, qword ptr [ebx + 9]
				add ebx, eax
				movq mm5, mm3
				pavgb mm3, mm4
				pxor mm5, mm4
				por mm5, mm0
				movq mm4, mm3
				pxor mm3, mm2
				pavgb mm4, mm2
				pand mm5, mm3
				pand mm5, mm7
				psubb mm4, mm5
				movq qword ptr [edi + 8], mm4
				add edi, eax
				loop L3
				emms
			}
		}
	}

	void m2vaprd_Func_h0v0_w08_a1_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (rows == 8)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				emms
			}
		}
	}

	void mpvmc_sse_AvgV8(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
				movq mm0, qword ptr [esi]
				add esi, eax
L1:
				movq mm1, qword ptr [ebx]
				add ebx, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm1
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				movq mm0, mm1
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				add esi, eax
				movq mm1, qword ptr [ebx]
				add ebx, eax
				movq mm2, qword ptr [edi]
				pavgb mm0, mm1
				pavgb mm0, mm2
				movq qword ptr [edi], mm0
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w08_a1_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
L1:
			movq mm0, qword ptr [esi]
			add esi, eax
			movq mm1, qword ptr [ebx]
			add ebx, eax
			movq mm2, qword ptr [edi]
			pavgb mm0, mm1
			pavgb mm0, mm2
			movq qword ptr [edi], mm0
			add edi, eax
			loop L1
			emms
		}
	}

	void mpvmc_sse_AvgHV8(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, eax
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
L1:
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm1, mm6
				por mm6, mm0
				movq mm5, mm4
				movq mm3, mm4
				pxor mm4, mm2
				pavgb mm5, mm2
				pand mm6, mm4
				movq mm4, qword ptr [edi]
				pand mm6, mm7
				psubb mm5, mm6
				pavgb mm5, mm4
				movq qword ptr [edi], mm5
				add edi, eax
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm0, mm6
				por mm6, mm1
				movq mm5, mm4
				movq mm2, mm4
				pxor mm4, mm3
				pavgb mm5, mm3
				pand mm6, mm4
				movq mm4, qword ptr [edi]
				pand mm6, mm7
				psubb mm5, mm6
				pavgb mm5, mm4
				movq qword ptr [edi], mm5
				add edi, eax
				sub ecx, 2
				jne L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
				movq mm3, qword ptr [ebx]
				movq mm4, qword ptr [ebx + 1]
				add ebx, eax
				movq mm5, mm3
				pavgb mm3, mm4
				pxor mm5, mm4
				por mm5, mm0
				movq mm4, mm3
				pxor mm3, mm2
				pavgb mm4, mm2
				pand mm5, mm3
				movq mm3, qword ptr [edi]
				pand mm5, mm7
				psubb mm4, mm5
				pavgb mm4, mm3
				movq qword ptr [edi], mm4
				add edi, eax
				loop L2
				emms
			}
		}
	}

	void m2vaprd_Func_h0v0_w16_a1_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (rows == 16)
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				emms
			}
		}
	}

	void mpvmc_sse_AvgV16(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
L1:
				movq mm2, qword ptr [ebx]
				movq mm3, qword ptr [ebx + edx]
				add ebx, eax
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq mm4, qword ptr [edi]
				movq mm5, qword ptr [edi + edx]
				pavgb mm0, mm4
				pavgb mm1, mm5
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				movq mm0, mm2
				movq mm1, mm3
				loop L1
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				mov ecx, rows
L2:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + edx]
				add esi, eax
				movq mm2, qword ptr [ebx]
				movq mm3, qword ptr [ebx + edx]
				add ebx, eax
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq mm2, qword ptr [edi]
				movq mm3, qword ptr [edi + edx]
				pavgb mm0, mm2
				pavgb mm1, mm3
				movq qword ptr [edi], mm0
				movq qword ptr [edi + edx], mm1
				add edi, eax
				sub ecx, 1
				jne L2
				emms
			}
		}
	}

	void m2vaprd_Func_h1v0_w16_a1_sse(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		__asm
		{
			mov eax, stride
			mov edx, 8
			mov esi, source
			mov edi, target
			lea ebx, [esi + 1]
			mov ecx, rows
L1:
			movq mm0, qword ptr [esi]
			movq mm1, qword ptr [esi + edx]
			add esi, eax
			movq mm2, qword ptr [ebx]
			movq mm3, qword ptr [ebx + edx]
			add ebx, eax
			pavgb mm0, mm2
			pavgb mm1, mm3
			movq mm2, qword ptr [edi]
			movq mm3, qword ptr [edi + edx]
			pavgb mm0, mm2
			pavgb mm1, mm3
			movq qword ptr [edi], mm0
			movq qword ptr [edi + edx], mm1
			add edi, eax
			loop L1
			emms
		}
	}

	void mpvmc_sse_AvgHV16(const unsigned char* source, unsigned char* target, int lineOffset, int stride, int rows)
	{
		if (lineOffset == stride)
		{
			__asm
			{
				mov eax, stride
				mov esi, source
				mov edi, target
				mov ebx, eax
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
L1:
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm1, mm6
				por mm6, mm0
				movq mm5, mm4
				movq mm3, mm4
				pxor mm4, mm2
				pavgb mm5, mm2
				pand mm6, mm4
				movq mm4, qword ptr [edi]
				pand mm6, mm7
				psubb mm5, mm6
				pavgb mm5, mm4
				movq qword ptr [edi], mm5
				add edi, eax
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm0, mm6
				por mm6, mm1
				movq mm5, mm4
				movq mm2, mm4
				pxor mm4, mm3
				pavgb mm5, mm3
				pand mm6, mm4
				movq mm4, qword ptr [edi]
				pand mm6, mm7
				psubb mm5, mm6
				pavgb mm5, mm4
				movq qword ptr [edi], mm5
				add edi, eax
				sub ecx, 2
				jne L1
				mov esi, source
				mov edi, target
				mov ebx, eax
				add ebx, esi
				add esi, 8
				add edi, 8
				add ebx, 8
				mov ecx, rows
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
L2:
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm1, mm6
				por mm6, mm0
				movq mm5, mm4
				movq mm3, mm4
				pxor mm4, mm2
				pavgb mm5, mm2
				pand mm6, mm4
				movq mm4, qword ptr [edi]
				pand mm6, mm7
				psubb mm5, mm6
				pavgb mm5, mm4
				movq qword ptr [edi], mm5
				add edi, eax
				movq mm4, qword ptr [ebx]
				movq mm5, qword ptr [ebx + 1]
				add ebx, eax
				movq mm6, mm4
				pavgb mm4, mm5
				pxor mm6, mm5
				movq mm0, mm6
				por mm6, mm1
				movq mm5, mm4
				movq mm2, mm4
				pxor mm4, mm3
				pavgb mm5, mm3
				pand mm6, mm4
				movq mm4, qword ptr [edi]
				pand mm6, mm7
				psubb mm5, mm6
				pavgb mm5, mm4
				movq qword ptr [edi], mm5
				add edi, eax
				sub ecx, 2
				jne L2
				emms
			}
		}
		else
		{
			__asm
			{
				mov eax, stride
				mov edx, 8
				mov esi, source
				mov edi, target
				mov ebx, lineOffset
				add ebx, esi
				movq mm7, qword ptr g_mpvmc_Bytes01
				mov ecx, rows
L3:
				movq mm0, qword ptr [esi]
				movq mm1, qword ptr [esi + 1]
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
				movq mm3, qword ptr [ebx]
				movq mm4, qword ptr [ebx + 1]
				movq mm5, mm3
				pavgb mm3, mm4
				pxor mm5, mm4
				por mm5, mm0
				movq mm4, mm3
				pxor mm3, mm2
				pavgb mm4, mm2
				pand mm5, mm3
				movq mm3, qword ptr [edi]
				pand mm5, mm7
				psubb mm4, mm5
				pavgb mm4, mm3
				movq qword ptr [edi], mm4
				movq mm0, qword ptr [esi + 8]
				movq mm1, qword ptr [esi + 9]
				add esi, eax
				movq mm2, mm0
				pavgb mm2, mm1
				pxor mm0, mm1
				movq mm3, qword ptr [ebx + 8]
				movq mm4, qword ptr [ebx + 9]
				add ebx, eax
				movq mm5, mm3
				pavgb mm3, mm4
				pxor mm5, mm4
				por mm5, mm0
				movq mm4, mm3
				pxor mm3, mm2
				pavgb mm4, mm2
				pand mm5, mm3
				movq mm3, qword ptr [edi + 8]
				pand mm5, mm7
				psubb mm4, mm5
				pavgb mm4, mm3
				movq qword ptr [edi + 8], mm4
				add edi, eax
				sub ecx, 1
				jne L3
				emms
			}
		}
	}
}  // extern "C"

extern "C"
{
	// the motion compensation block functions by half-pel x and y, width 8 / 16 and put / average
	// (index = average * 8 + wide * 4 + x * 2 + y); the MMX set copies whole pels with the SSE functions
	MpvMcBlockFn g_mpvmc_TableMmx[16] =
	{
		&m2vaprd_Func_h0v0_w08_a0_sse, &mpvmc_mmx_PutV8, &m2vaprd_Func_h1v0_w08_a0_mmx, &m2vaprd_Func_h1v1_w08_a0_mmx,
		&m2vaprd_Func_h0v0_w16_a0_sse, &mpvmc_mmx_PutV16, &m2vaprd_Func_h1v0_w16_a0_mmx, &m2vaprd_Func_h1v1_w16_a0_mmx,
		&m2vaprd_Func_h0v0_w08_a1_mmx, &mpvmc_mmx_AvgV8, &m2vaprd_Func_h1v0_w08_a1_mmx, &m2vaprd_Func_h1v1_w08_a1_mmx,
		&m2vaprd_Func_h0v0_w16_a1_mmx, &m2vaprd_Func_h0v1_w16_a1_mmx, &m2vaprd_Func_h1v0_w16_a1_mmx, &m2vaprd_Func_h1v1_w16_a1_mmx
	};    // 0x00A5D8B0

	MpvMcBlockFn g_mpvmc_TableSse[16] =
	{
		&m2vaprd_Func_h0v0_w08_a0_sse, &mpvmc_sse_PutV8, &m2vaprd_Func_h1v0_w08_a0_sse, &mpvmc_sse_PutHV8,
		&m2vaprd_Func_h0v0_w16_a0_sse, &mpvmc_sse_PutV16, &m2vaprd_Func_h1v0_w16_a0_sse, &mpvmc_sse_PutHV16,
		&m2vaprd_Func_h0v0_w08_a1_sse, &mpvmc_sse_AvgV8, &m2vaprd_Func_h1v0_w08_a1_sse, &mpvmc_sse_AvgHV8,
		&m2vaprd_Func_h0v0_w16_a1_sse, &mpvmc_sse_AvgV16, &m2vaprd_Func_h1v0_w16_a1_sse, &mpvmc_sse_AvgHV16
	};    // 0x00A5D8F0

	const unsigned __int64 g_mpvmc_RoundWords2 = 0x0002000200020002;   // 0x00A5D930
	const unsigned __int64 g_mpvmc_BytesFE = 0xFEFEFEFEFEFEFEFE;       // 0x00A5D938
	const unsigned __int64 g_mpvmc_Bytes01 = 0x0101010101010101;       // 0x00A5D940
}  // extern "C"
