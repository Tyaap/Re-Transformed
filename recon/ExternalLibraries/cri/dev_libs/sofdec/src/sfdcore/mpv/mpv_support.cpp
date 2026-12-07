#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>
#include <windows.h>
#include <xmmintrin.h>

// The decoder handle keeps its multi-decoder (+0x16BC, created with the thread count +0x1444).
//
// Some helpers take their handle in EAX or ESI; they are
// written with ordinary arguments.

class half;

extern "C"
{
	extern const MpvBlockDecodeFn* g_mpvbdec_Tables[];                                 // 0x00EECD80
	extern const MpvBlockDecodeFn g_mpvbdec_TableA[3];                                  // 0x00A5F060
	extern const MpvBlockDecodeFn g_mpvbdec_TableB[3];                                  // 0x00A5F06C
}

extern "C"
{
	void mpvlib_CreateMultiDecoder(MpvDecoder* handle)
	{
		MpvMulti* const multi = MPVMULTI_Create();
		handle->m_multi = multi;
		if (multi != 0)
		{
			MPVMULTI_SetAffinity(multi, handle->m_cond.m_threadAffinity);
		}
	}

	void mpvlib_ResetTables()
	{
		mpvmc_SelectIdct();
		mpvmc_SelectMc();
	}

	char* criStr_Copy(char* destination, unsigned int size, const char* source)
	{
		strcpy_s(destination, size, source);
		return destination;
	}

	char* criStr_CopyN(char* destination, unsigned int size, const char* source, unsigned int count)
	{
		strncpy_s(destination, size, source, count);
		return destination;
	}

	char* criStr_Append(char* destination, unsigned int size, const char* source)
	{
		strcat_s(destination, size, source);
		return destination;
	}

	void mpvbdec_InitTables()
	{
		g_mpvbdec_Tables[2] = g_mpvbdec_TableA;
		g_mpvbdec_Tables[1] = g_mpvbdec_TableB;
	}
}

// The picture a frame is written to: the caller's when it is usable (three different planes aligned to
// 128 bytes, and strides aligned to 128 and no more than 16K), otherwise one laid out in the work
// buffer: the luma plane first, then the chroma planes, with the size rounded up.
void mpvlib_SetTargetPicture(MpvDecoder* dec)
{
	unsigned char* const workBuffer = dec->m_frame.m_workBuffer;
	int width = dec->m_picAtr.m_width;
	int height = dec->m_picAtr.m_height;
	if (dec->m_cond.m_cond10 != 0)
	{
		width = (width + 7) / 8;
		height = (height + 7) / 8;
	}
	const MpvPicture& output = dec->m_frame.m_output;
	if (output.m_planeY != 0 && output.m_planeU != 0 && output.m_planeV != 0 &&
		(reinterpret_cast<unsigned int>(output.m_planeY) & 0x7F) == 0 && (reinterpret_cast<unsigned int>(output.m_planeU) & 0x7F) == 0 &&
		(reinterpret_cast<unsigned int>(output.m_planeV) & 0x7F) == 0 &&
		output.m_planeY != output.m_planeU && output.m_planeY != output.m_planeV && output.m_planeU != output.m_planeV &&
		output.m_lumaStride > 0 && output.m_chromaStride > 0 && output.m_lumaStride <= 0x4000 && output.m_chromaStride <= 0x4000 &&
		(output.m_lumaStride & 0x7F) == 0 && (output.m_chromaStride & 0x7F) == 0)
	{
		dec->m_target = output;
		return;
	}
	const int blocks = (width + 15) / 16;
	const int aligned = blocks << 4;
	const int lumaUnits = (aligned + 0x7F) / 128;
	dec->m_target.m_lumaStride = static_cast<short>(lumaUnits << 7);
	const int chromaUnits = (aligned / 2 + 0x7F) / 128;
	dec->m_target.m_chromaStride = static_cast<short>(chromaUnits << 7);
	const int rows = (height + 0x1F) / 32;
	unsigned char* const planeU = rows * lumaUnits * 0x1000 + workBuffer;
	dec->m_target.m_planeU = planeU;
	dec->m_target.m_planeY = workBuffer;
	dec->m_target.m_planeV = (rows * 0x20) / 2 * chromaUnits * 0x80 + planeU;
}

// (a jump to the block decoder's identical table set-up)
extern "C" void mpvbdec_InitTables2()
{
	mpvbdec_InitTables();
}
