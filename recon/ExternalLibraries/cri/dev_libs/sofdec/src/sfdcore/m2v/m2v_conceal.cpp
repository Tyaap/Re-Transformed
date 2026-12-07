// CRI M2V: error concealment (damaged macroblocks from the reference picture, or marked).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <string.h>

namespace
{
	const int kMacroblockSize = 16;
	const int kChromaBlockSize = 8;
}

extern "C"
{
	void M2VCONCEAL_StartTask(MpvM2v* decoder)
	{
		decoder->m_firstRow = -1;
		decoder->m_lastRow = -1;
	}

	void M2VCONCEAL_GetMbaInfo(const MpvM2v* decoder, int* first, int* last)
	{
		*first = decoder->m_firstRow;
		*last = decoder->m_lastRow;
	}

	void mpvdec_EndRowRange(MpvM2v* decoder)
	{
		decoder->m_lastRow = decoder->m_address - 1;
	}

	int calcStartMba(MpvM2v* decoder)
	{
		if (decoder->m_firstRow == -1)
		{
			decoder->m_firstRow = decoder->m_address;
		}
		const int previous = decoder->m_lastRow;
		int row = -1;
		if (previous != -1 && previous + 1 < decoder->m_address)
		{
			row = previous;
		}
		if (previous < decoder->m_address)
		{
			decoder->m_lastRow = decoder->m_address;
		}
		return row;
	}

	// Concealment: the macroblocks up to the damaged one are predicted as if skipped, with no vectors.
	// An intra picture without a reference frame gets grey blocks instead.
	// The macroblocks from "first" up to the current one repeat the row above (of the same field); on
	// the top row, the pixel to the left; the very first is black.
	void concealWithoutReference(MpvM2v* decoder, unsigned int first)
	{
		if (decoder->m_markingOff != 0)
		{
			return;
		}
		const int kFramePicture = 3;
		const unsigned int end = decoder->m_address;
		unsigned int lumaStride = decoder->m_lumaStride;
		unsigned int chromaStride = decoder->m_markStride;
		if (decoder->m_pictureStructure != kFramePicture)
		{
			lumaStride *= 2;
			chromaStride *= 2;
		}
		const unsigned int lumaStep = lumaStride >> 2;
		const unsigned int chromaStep = chromaStride >> 2;
		for (unsigned int macroblock = first; macroblock < end; ++macroblock)
		{
			const unsigned int columns = decoder->m_mbWidth;
			const int lumaY = (macroblock / columns) * kMacroblockSize;
			const int lumaX = (macroblock % columns) * kMacroblockSize;
			const int chromaY = lumaY >> 1;
			const int chromaX = lumaX >> 1;
			unsigned char* const planeY = decoder->m_currentFrame[0];
			unsigned char* const planeU = decoder->m_currentFrame[1];
			unsigned char* const planeV = decoder->m_currentFrame[2];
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

	void concealMarkingExec(MpvM2v* decoder, unsigned int macroblock)
	{
		if (decoder->m_markingOff != 0)
		{
			return;
		}
		const unsigned int end = decoder->m_address;
		unsigned int stride = decoder->m_markStride;
		if (decoder->m_pictureStructure != 3)
		{
			stride *= 2;
		}
		const unsigned int step = stride / 4;
		for (; macroblock < end; ++macroblock)
		{
			const unsigned int width = decoder->m_mbWidth;
			const int y = static_cast<int>((macroblock / width) << 4) >> 1;
			const int x = static_cast<int>((macroblock % width) << 4) >> 1;
			unsigned int* row = reinterpret_cast<unsigned int*>(decoder->m_currentFrame[1] + y * stride + x);
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
			row += step;
			row[0] = ((row[0] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[0] & 0xDCDCDCDC);
			row[1] = ((row[1] >> 1 ^ 0xEEEEEEEE) & 0x7F7F7F7F) + (row[1] & 0xDCDCDCDC);
		}
	}

	void concealOnExec(MpvM2v* decoder, unsigned int first)
	{
		const int pictureType = decoder->m_pictureType;
		if (pictureType == 1 && decoder->m_hasConcealReference == 0)
		{
			concealWithoutReference(decoder, first);
			return;
		}
		int* const pmv = decoder->m_pmv;
		int vectors[8];
		memcpy(vectors, pmv, sizeof(vectors));
		const unsigned int macroblockType = decoder->m_macroblockType;
		if (pictureType == 1)
		{
			decoder->m_pictureType = 2;
			decoder->m_macroblockType = 0x20;
		}
		if (decoder->m_pictureType == 2)
		{
			decoder->m_macroblockType |= 0x20;
		}
		if (decoder->m_pictureType == 3 && (decoder->m_macroblockType & 0x30) == 0)
		{
			decoder->m_macroblockType |= 0x10;
		}
		pmv[0] = 0;
		pmv[1] = 0;
		pmv[2] = 0;
		pmv[3] = 0;
		pmv[4] = 0;
		pmv[5] = 0;
		pmv[6] = 0;
		pmv[7] = 0;
		M2VMC_Skipped(decoder, first - 1);
		memcpy(pmv, vectors, sizeof(vectors));
		decoder->m_pictureType = pictureType;
		decoder->m_macroblockType = macroblockType;
	}

	void concealMarking(MpvM2v* decoder)
	{
		const int first = calcStartMba(decoder);
		if (first != -1)
		{
			concealMarkingExec(decoder, first);
		}
	}

	void concealOnMarking(MpvM2v* decoder)
	{
		const int first = calcStartMba(decoder);
		if (first != -1)
		{
			concealOnExec(decoder, first);
			concealMarkingExec(decoder, first);
		}
	}

	void concealOn(MpvM2v* decoder)
	{
		const int first = calcStartMba(decoder);
		if (first != -1)
		{
			concealOnExec(decoder, first);
		}
	}
}  // extern "C"
