// CRI M2V: the IDCT of a macroblock's blocks into the picture (MMX / SSE2, put or added to the prediction).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"

void m2vamc_Func_a0_mmx(const MpvIdctBlock* block);
void m2vamc_Func_a1_mmx(const MpvIdctBlock* block);
void m2vamc_Func_a0_sse2(const MpvIdctBlock* block);
void m2vamc_Func_a1_sse2(const MpvIdctBlock* block);

extern "C"
{
	MpvIdctFn g_mpvmc_IdctTableMmx[2] = { m2vamc_Func_a0_mmx, m2vamc_Func_a1_mmx };                               // 0x00A5D8A0
	MpvIdctFn g_mpvmc_IdctTableSse[2] = { m2vamc_Func_a0_sse2, m2vamc_Func_a1_sse2 };                               // 0x00A5D8A8
	MpvIdctFn* g_mpvmc_IdctTable;                                   // 0x00FDF90C
}

extern "C"
{
	// the inverse DCT for the processor
	void mpvmc_SelectIdct()
	{
		if (cft_IsSse2() != 0)
		{
			g_mpvmc_IdctTable = g_mpvmc_IdctTableSse;
			return;
		}
		if (cft_IsMmx() != 0)
		{
			g_mpvmc_IdctTable = g_mpvmc_IdctTableMmx;
			return;
		}
		for (;;)
		{
		}
	}
}  // extern "C"

// The blocks of residuals to write out: a list ended by a block without coefficients. Each block is eight rows of
// eight 16 bit values. a0 stores the values (a picture of its own), a1 adds them to the prediction already in the
// target; each byte is clamped to 0-255.
void m2vamc_Func_a0_mmx(const MpvIdctBlock* block)
{
	do
	{
		short* coefficients = block->m_pCoefficients;
		unsigned char* target = block->m_target;
		int stride = block->m_stride;
		__asm
		{
			mov esi, coefficients
			mov edi, target
			mov eax, 0x20
			mov ebx, stride
			mov edx, ebx
			shl edx, 1
			movq mm1, qword ptr [esi]
			pxor mm0, mm0
			movq mm2, qword ptr [esi + 8]
			packuswb mm1, mm0
			movq mm3, qword ptr [esi + 0x10]
			pxor mm5, mm5
			movq mm4, qword ptr [esi + 0x18]
			packuswb mm3, mm5
			packuswb mm0, mm2
			packuswb mm5, mm4
			por mm1, mm0
			por mm3, mm5
			movq qword ptr [edi], mm1
			add esi, eax
			movq qword ptr [edi + ebx], mm3
			add edi, edx
			movq mm1, qword ptr [esi]
			pxor mm0, mm0
			movq mm2, qword ptr [esi + 8]
			packuswb mm1, mm0
			movq mm3, qword ptr [esi + 0x10]
			pxor mm5, mm5
			movq mm4, qword ptr [esi + 0x18]
			packuswb mm3, mm5
			packuswb mm0, mm2
			packuswb mm5, mm4
			por mm1, mm0
			por mm3, mm5
			movq qword ptr [edi], mm1
			add esi, eax
			movq qword ptr [edi + ebx], mm3
			add edi, edx
			movq mm1, qword ptr [esi]
			pxor mm0, mm0
			movq mm2, qword ptr [esi + 8]
			packuswb mm1, mm0
			movq mm3, qword ptr [esi + 0x10]
			pxor mm5, mm5
			movq mm4, qword ptr [esi + 0x18]
			packuswb mm3, mm5
			packuswb mm0, mm2
			packuswb mm5, mm4
			por mm1, mm0
			por mm3, mm5
			movq qword ptr [edi], mm1
			add esi, eax
			movq qword ptr [edi + ebx], mm3
			add edi, edx
			movq mm1, qword ptr [esi]
			pxor mm0, mm0
			movq mm2, qword ptr [esi + 8]
			packuswb mm1, mm0
			movq mm3, qword ptr [esi + 0x10]
			pxor mm5, mm5
			movq mm4, qword ptr [esi + 0x18]
			packuswb mm3, mm5
			packuswb mm0, mm2
			packuswb mm5, mm4
			por mm1, mm0
			por mm3, mm5
			movq qword ptr [edi], mm1
			add esi, eax
			movq qword ptr [edi + ebx], mm3
			add edi, edx
			emms
		}
		++block;
	} while (block->m_pCoefficients != 0);
}

void m2vamc_Func_a1_mmx(const MpvIdctBlock* block)
{
	do
	{
		short* coefficients = block->m_pCoefficients;
		unsigned char* target = block->m_target;
		int stride = block->m_stride;
		__asm
		{
			mov esi, coefficients
			mov edi, target
			mov eax, 0x20
			mov ebx, stride
			mov edx, ebx
			shl edx, 1
			movq mm3, qword ptr [edi]
			pxor mm0, mm0
			movq mm6, qword ptr [edi + ebx]
			movq mm7, mm3
			movq mm1, qword ptr [esi]
			punpcklbw mm3, mm0
			movq mm2, qword ptr [esi + 8]
			punpckhbw mm7, mm0
			movq mm4, qword ptr [esi + 0x10]
			paddsw mm1, mm3
			movq mm5, qword ptr [esi + 0x18]
			paddsw mm2, mm7
			pxor mm3, mm3
			packuswb mm1, mm0
			movq mm7, mm6
			packuswb mm0, mm2
			punpcklbw mm6, mm3
			por mm1, mm0
			punpckhbw mm7, mm3
			paddsw mm4, mm6
			paddsw mm5, mm7
			packuswb mm4, mm3
			movq qword ptr [edi], mm1
			packuswb mm3, mm5
			por mm4, mm3
			add esi, eax
			movq qword ptr [edi + ebx], mm4
			add edi, edx
			movq mm3, qword ptr [edi]
			pxor mm0, mm0
			movq mm6, qword ptr [edi + ebx]
			movq mm7, mm3
			movq mm1, qword ptr [esi]
			punpcklbw mm3, mm0
			movq mm2, qword ptr [esi + 8]
			punpckhbw mm7, mm0
			movq mm4, qword ptr [esi + 0x10]
			paddsw mm1, mm3
			movq mm5, qword ptr [esi + 0x18]
			paddsw mm2, mm7
			pxor mm3, mm3
			packuswb mm1, mm0
			movq mm7, mm6
			packuswb mm0, mm2
			punpcklbw mm6, mm3
			por mm1, mm0
			punpckhbw mm7, mm3
			paddsw mm4, mm6
			paddsw mm5, mm7
			packuswb mm4, mm3
			movq qword ptr [edi], mm1
			packuswb mm3, mm5
			por mm4, mm3
			add esi, eax
			movq qword ptr [edi + ebx], mm4
			add edi, edx
			movq mm3, qword ptr [edi]
			pxor mm0, mm0
			movq mm6, qword ptr [edi + ebx]
			movq mm7, mm3
			movq mm1, qword ptr [esi]
			punpcklbw mm3, mm0
			movq mm2, qword ptr [esi + 8]
			punpckhbw mm7, mm0
			movq mm4, qword ptr [esi + 0x10]
			paddsw mm1, mm3
			movq mm5, qword ptr [esi + 0x18]
			paddsw mm2, mm7
			pxor mm3, mm3
			packuswb mm1, mm0
			movq mm7, mm6
			packuswb mm0, mm2
			punpcklbw mm6, mm3
			por mm1, mm0
			punpckhbw mm7, mm3
			paddsw mm4, mm6
			paddsw mm5, mm7
			packuswb mm4, mm3
			movq qword ptr [edi], mm1
			packuswb mm3, mm5
			por mm4, mm3
			add esi, eax
			movq qword ptr [edi + ebx], mm4
			add edi, edx
			movq mm3, qword ptr [edi]
			pxor mm0, mm0
			movq mm6, qword ptr [edi + ebx]
			movq mm7, mm3
			movq mm1, qword ptr [esi]
			punpcklbw mm3, mm0
			movq mm2, qword ptr [esi + 8]
			punpckhbw mm7, mm0
			movq mm4, qword ptr [esi + 0x10]
			paddsw mm1, mm3
			movq mm5, qword ptr [esi + 0x18]
			paddsw mm2, mm7
			pxor mm3, mm3
			packuswb mm1, mm0
			movq mm7, mm6
			packuswb mm0, mm2
			punpcklbw mm6, mm3
			por mm1, mm0
			punpckhbw mm7, mm3
			paddsw mm4, mm6
			paddsw mm5, mm7
			packuswb mm4, mm3
			movq qword ptr [edi], mm1
			packuswb mm3, mm5
			por mm4, mm3
			add esi, eax
			movq qword ptr [edi + ebx], mm4
			add edi, edx
			emms
		}
		++block;
	} while (block->m_pCoefficients != 0);
}

void m2vamc_Func_a0_sse2(const MpvIdctBlock* block)
{
	do
	{
		short* coefficients = block->m_pCoefficients;
		unsigned char* target = block->m_target;
		int stride = block->m_stride;
		__asm
		{
			mov esi, coefficients
			mov edi, target
			mov ebx, stride
			mov edx, ebx
			shl edx, 1
			movdqa xmm0, xmmword ptr [esi]
			movdqa xmm1, xmmword ptr [esi + 0x10]
			movdqa xmm2, xmmword ptr [esi + 0x20]
			movdqa xmm3, xmmword ptr [esi + 0x30]
			movdqa xmm4, xmmword ptr [esi + 0x40]
			movdqa xmm5, xmmword ptr [esi + 0x50]
			movdqa xmm6, xmmword ptr [esi + 0x60]
			movdqa xmm7, xmmword ptr [esi + 0x70]
			packuswb xmm0, xmm1
			packuswb xmm2, xmm3
			packuswb xmm4, xmm5
			packuswb xmm6, xmm7
			pshufd xmm1, xmm0, 0x4e
			pshufd xmm3, xmm2, 0x4e
			pshufd xmm5, xmm4, 0x4e
			pshufd xmm7, xmm6, 0x4e
			movq qword ptr [edi], xmm0
			movq qword ptr [edi + ebx], xmm1
			add edi, edx
			movq qword ptr [edi], xmm2
			movq qword ptr [edi + ebx], xmm3
			add edi, edx
			movq qword ptr [edi], xmm4
			movq qword ptr [edi + ebx], xmm5
			add edi, edx
			movq qword ptr [edi], xmm6
			movq qword ptr [edi + ebx], xmm7
		}
		++block;
	} while (block->m_pCoefficients != 0);
}

void m2vamc_Func_a1_sse2(const MpvIdctBlock* block)
{
	do
	{
		short* coefficients = block->m_pCoefficients;
		unsigned char* target = block->m_target;
		int stride = block->m_stride;
		__asm
		{
			mov esi, coefficients
			mov edi, target
			mov eax, edi
			mov ebx, stride
			mov edx, ebx
			shl edx, 1
			pxor xmm7, xmm7
			movq xmm0, qword ptr [eax]
			movq xmm1, qword ptr [eax + ebx]
			add eax, edx
			movq xmm2, qword ptr [eax]
			movq xmm3, qword ptr [eax + ebx]
			add eax, edx
			punpcklbw xmm0, xmm7
			punpcklbw xmm1, xmm7
			punpcklbw xmm2, xmm7
			punpcklbw xmm3, xmm7
			movdqa xmm4, xmmword ptr [esi]
			movdqa xmm5, xmmword ptr [esi + 0x10]
			movdqa xmm6, xmmword ptr [esi + 0x20]
			movdqa xmm7, xmmword ptr [esi + 0x30]
			paddw xmm0, xmm4
			paddw xmm1, xmm5
			paddw xmm2, xmm6
			paddw xmm3, xmm7
			packuswb xmm0, xmm1
			packuswb xmm2, xmm3
			pshufd xmm1, xmm0, 0x4e
			pshufd xmm3, xmm2, 0x4e
			movq qword ptr [edi], xmm0
			movq qword ptr [edi + ebx], xmm1
			add edi, edx
			movq qword ptr [edi], xmm2
			movq qword ptr [edi + ebx], xmm3
			add edi, edx
			pxor xmm7, xmm7
			movq xmm0, qword ptr [eax]
			movq xmm1, qword ptr [eax + ebx]
			add eax, edx
			movq xmm2, qword ptr [eax]
			movq xmm3, qword ptr [eax + ebx]
			add eax, edx
			punpcklbw xmm0, xmm7
			punpcklbw xmm1, xmm7
			punpcklbw xmm2, xmm7
			punpcklbw xmm3, xmm7
			movdqa xmm4, xmmword ptr [esi + 0x40]
			movdqa xmm5, xmmword ptr [esi + 0x50]
			movdqa xmm6, xmmword ptr [esi + 0x60]
			movdqa xmm7, xmmword ptr [esi + 0x70]
			paddw xmm0, xmm4
			paddw xmm1, xmm5
			paddw xmm2, xmm6
			paddw xmm3, xmm7
			packuswb xmm0, xmm1
			packuswb xmm2, xmm3
			pshufd xmm1, xmm0, 0x4e
			pshufd xmm3, xmm2, 0x4e
			movq qword ptr [edi], xmm0
			movq qword ptr [edi + ebx], xmm1
			add edi, edx
			movq qword ptr [edi], xmm2
			movq qword ptr [edi + ebx], xmm3
			add edi, edx
		}
		++block;
	} while (block->m_pCoefficients != 0);
}
