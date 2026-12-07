// CRI MPV: the concealment of a picture's undecoded macroblock rows (and their marking), by the picture kind.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
//
// The decoder handle keeps the picture count (+0x16A8) and decode function (+0x169C, by the picture type
// +0x1440), and the range of macroblock rows decoded since it was last taken (+0x16A0 first, +0x16A4 last,
// the current row +0x15D8; the column +0x15DC/+0x15E0 against the width +0x1464).
#include "CriApi.h"
#include "CriMpvDecoder.h"

extern "C"
{
	extern MpvMacroblockFn g_mpvlib_DecodeFunctions[4];                               // 0x00A5E948
	void mpvlib_TintTakenRows(MpvDecoder* dec);
	void mpvlib_ConcealAndTintTakenRows(MpvDecoder* dec);
	void mpvlib_ConcealTakenRows(MpvDecoder* dec);
}

extern "C"
{
	void mpvlib_ResetPictureCount(MpvDecoder* handle)
	{
		handle->m_pictureCount = 0;
	}

	void MPVCONCEAL_Finish(MpvDecoder* dec)
	{
	}

	// a picture begun: counted, its decode function by type, no rows yet
	void mpvlib_BeginPicture(MpvDecoder* handle)
	{
		handle->m_pictureCount += 1;
		handle->m_decodePictureEnd = g_mpvlib_DecodeFunctions[handle->m_cond.m_pictureKind];
		handle->m_firstRow = -1;
		handle->m_lastRow = -1;
	}

	void mpvlib_ResetRowRange(MpvDecoder* handle)
	{
		handle->m_firstRow = -1;
		handle->m_lastRow = -1;
	}

	void mpvlib_GetRowRange(const MpvDecoder* handle, int* first, int* last)
	{
		*first = handle->m_firstRow;
		*last = handle->m_lastRow;
	}

	void mpvlib_EndRowRange(MpvDecoder* handle)
	{
		handle->m_lastRow = handle->m_address - 1;
	}

	int mpvlib_TakeRowRange(MpvDecoder* handle)
	{
		if (handle->m_firstRow == -1)
		{
			handle->m_firstRow = handle->m_address;
		}
		const int previous = handle->m_lastRow;
		int row = -1;
		if (previous != -1 && previous + 1 < handle->m_address)
		{
			row = previous;
		}
		if (previous < handle->m_address)
		{
			handle->m_lastRow = handle->m_address;
		}
		return row;
	}

	// the taken rows left as decoded (folded into the shared empty function, 0x0075B850)
	void mpvlib_KeepTakenRows(MpvDecoder*)
	{
	}
}  // extern "C"

namespace
{
	const int kMacroblockSize = 16;
	const int kChromaBlockSize = 8;
}

// An I picture has no reference to conceal from: the macroblocks from "first" up to the current
// one repeat the row above; on the top row, the pixel to the left; the very first is black.
void mpvlib_FillRows(MpvDecoder* dec, unsigned int first)
{
	if (dec->m_cond.m_cond10 != 0)
	{
		return;
	}
	const unsigned int end = dec->m_address;
	const int lumaStride = dec->m_target.m_lumaStride;
	const int chromaStride = dec->m_target.m_chromaStride;
	const unsigned int lumaStep = static_cast<unsigned int>(lumaStride) >> 2;
	const unsigned int chromaStep = static_cast<unsigned int>(chromaStride) >> 2;
	for (unsigned int macroblock = first; macroblock < end; ++macroblock)
	{
		const unsigned int columns = dec->m_picAtr.m_macroblockColumns;
		const int lumaY = (macroblock / columns) * kMacroblockSize;
		const int lumaX = (macroblock % columns) * kMacroblockSize;
		const int chromaY = lumaY >> 1;
		const int chromaX = lumaX >> 1;
		unsigned char* const planeY = dec->m_target.m_planeY;
		unsigned char* const planeU = dec->m_target.m_planeU;
		unsigned char* const planeV = dec->m_target.m_planeV;
		unsigned int* luma = reinterpret_cast<unsigned int*>(planeY + lumaY * lumaStride + lumaX);
		unsigned int* chromaU = reinterpret_cast<unsigned int*>(planeU + chromaY * chromaStride + chromaX);
		unsigned int* chromaV = reinterpret_cast<unsigned int*>(planeV + chromaY * chromaStride + chromaX);
		if (chromaY != 0)
		{
			// every row repeats the row just above the block
			const unsigned int* above = reinterpret_cast<const unsigned int*>(planeY + (lumaY - 1) * lumaStride + lumaX);
			for (int y = 0; y < kMacroblockSize; ++y)
			{
				luma[0] = above[0];
				luma[1] = above[1];
				luma[2] = above[2];
				luma[3] = above[3];
				luma += lumaStep;
			}
			above = reinterpret_cast<const unsigned int*>(planeU + (chromaY - 1) * chromaStride + chromaX);
			for (int y = 0; y < kChromaBlockSize; ++y)
			{
				chromaU[0] = above[0];
				chromaU[1] = above[1];
				chromaU += chromaStep;
			}
			above = reinterpret_cast<const unsigned int*>(planeV + (chromaY - 1) * chromaStride + chromaX);
			for (int y = 0; y < kChromaBlockSize; ++y)
			{
				chromaV[0] = above[0];
				chromaV[1] = above[1];
				chromaV += chromaStep;
			}
		}
		else if (chromaX != 0)
		{
			// each row carries on the last pixel to its left
			for (int y = 0; y < kMacroblockSize; ++y)
			{
				const unsigned int pixel = reinterpret_cast<const unsigned char*>(luma)[-1];
				unsigned int value = pixel;
				value = (value << 8) | pixel;
				value = (value << 8) | pixel;
				value = (value << 8) | pixel;
				luma[0] = value;
				luma[1] = value;
				luma[2] = value;
				luma[3] = value;
				luma += lumaStep;
			}
			for (int y = 0; y < kChromaBlockSize; ++y)
			{
				const unsigned int pixel = reinterpret_cast<const unsigned char*>(chromaU)[-1];
				unsigned int value = pixel;
				value = (value << 8) | pixel;
				value = (value << 8) | pixel;
				value = (value << 8) | pixel;
				chromaU[0] = value;
				chromaU[1] = value;
				chromaU += chromaStep;
			}
			for (int y = 0; y < kChromaBlockSize; ++y)
			{
				const unsigned int pixel = reinterpret_cast<const unsigned char*>(chromaV)[-1];
				unsigned int value = pixel;
				value = (value << 8) | pixel;
				value = (value << 8) | pixel;
				value = (value << 8) | pixel;
				chromaV[0] = value;
				chromaV[1] = value;
				chromaV += chromaStep;
			}
		}
		else
		{
			for (int y = 0; y < kMacroblockSize; ++y)
			{
				luma[0] = 0x10101010u;
				luma[1] = 0x10101010u;
				luma[2] = 0x10101010u;
				luma[3] = 0x10101010u;
				luma += lumaStep;
			}
			for (int y = 0; y < kChromaBlockSize; ++y)
			{
				chromaU[0] = 0x80808080u;
				chromaU[1] = 0x80808080u;
				chromaU += chromaStep;
			}
			for (int y = 0; y < kChromaBlockSize; ++y)
			{
				chromaV[0] = 0x80808080u;
				chromaV[1] = 0x80808080u;
				chromaV += chromaStep;
			}
		}
	}
}

// The macroblocks from one up to the current address are tinted on the luma plane (in the quarter of
// each macroblock the half size coordinates give): eight rows of eight pixels.

// Each macroblock from the first up to the current address, its 8 by 8 block of the first plane tinted
// (a debug view of what was decoded); not in a thumbnail decode.
void mpvlib_TintRows(const MpvDecoder* dec, unsigned int first)
{
	if (dec->m_cond.m_cond10 != 0)
	{
		return;
	}
	const int stride = dec->m_target.m_chromaStride;
	const unsigned int rowWords = static_cast<unsigned int>(stride) / 4;
	const unsigned int address = dec->m_address;
	for (; first < address; ++first)
	{
		const unsigned int columns = dec->m_picAtr.m_macroblockColumns;
		unsigned int* row = reinterpret_cast<unsigned int*>(
			(static_cast<int>(first / columns << 4) >> 1) * stride + (static_cast<int>(first % columns << 4) >> 1) + dec->m_target.m_planeU);
		for (int line = 0; line < 8; ++line)
		{
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += rowWords;
		}
	}
}

// The macroblocks from "first" on the current one that were lost: the very first picture has only
// the fill; otherwise they are decoded as skipped ones with no motion, from the forward reference
// (a B picture with no direction from the backward one too). What it changes is put back.
void mpvlib_ConcealRows(MpvDecoder* dec, unsigned int first)
{
	const int kPicture_I = 1;
	const int kPicture_P = 2;
	const int kPicture_B = 3;
	const unsigned int kMbMotionForward = 8;
	const unsigned int kMbMotionBackward = 4;

	const int pictureType = dec->m_picAtr.m_pictureType;
	if (pictureType == kPicture_I && dec->m_pictureCount == kPicture_I)
	{
		mpvlib_FillRows(dec, first);
		return;
	}
	const int forwardY = dec->m_forward.m_vectorY;
	const int forwardX = dec->m_forward.m_vectorX;
	const int backwardY = dec->m_backward.m_vectorY;
	const int backwardX = dec->m_backward.m_vectorX;
	const unsigned int macroblockType = dec->m_macroblockType;
	if (pictureType == kPicture_I)
	{
		dec->m_picAtr.m_pictureType = kPicture_P;
		dec->m_macroblockType = kMbMotionForward;
	}
	if (dec->m_picAtr.m_pictureType == kPicture_P)
	{
		dec->m_macroblockType |= kMbMotionForward;
	}
	if (dec->m_picAtr.m_pictureType == kPicture_B && (dec->m_macroblockType & (kMbMotionForward | kMbMotionBackward)) == 0)
	{
		dec->m_macroblockType |= kMbMotionBackward;
	}
	dec->m_forward.m_vectorX = 0;
	dec->m_forward.m_vectorY = 0;
	dec->m_backward.m_vectorX = 0;
	dec->m_backward.m_vectorY = 0;
	dec->m_skipMacroblocks(dec, dec->m_address - first + 1);
	dec->m_forward.m_vectorX = forwardX;
	dec->m_backward.m_vectorX = backwardX;
	dec->m_forward.m_vectorY = forwardY;
	dec->m_backward.m_vectorY = backwardY;
	dec->m_picAtr.m_pictureType = pictureType;
	dec->m_macroblockType = macroblockType;
}

void mpvlib_TintTakenRows(MpvDecoder* dec)
{
	const int first = mpvlib_TakeRowRange(dec);
	if (first != -1)
	{
		mpvlib_TintRows(dec, first);
	}
}

void mpvlib_ConcealAndTintTakenRows(MpvDecoder* dec)
{
	const int first = mpvlib_TakeRowRange(dec);
	if (first != -1)
	{
		mpvlib_ConcealRows(dec, first);
		mpvlib_TintRows(dec, first);
	}
}

// the rows taken from the decoder's range
void mpvlib_ConcealTakenRows(MpvDecoder* dec)
{
	const int first = mpvlib_TakeRowRange(dec);
	if (first != -1)
	{
		mpvlib_ConcealRows(dec, first);
	}
}

extern "C"
{
	// the picture end by the picture kind: the taken rows kept, concealed, tinted or both
	MpvMacroblockFn g_mpvlib_DecodeFunctions[4] =
	{
		&mpvlib_KeepTakenRows, &mpvlib_ConcealTakenRows, &mpvlib_TintTakenRows, &mpvlib_ConcealAndTintTakenRows
	};    // 0x00A5E948
}  // extern "C"
