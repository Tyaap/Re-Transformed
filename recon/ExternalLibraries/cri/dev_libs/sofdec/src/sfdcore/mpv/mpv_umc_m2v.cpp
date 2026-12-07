// CRI MPV: the MPV decoder's macroblock motion compensation into the output frame (umc).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"

// The macroblock walk of the decoder (the decoder's state is reached by offset): the address
// (+0x15D8) and column (+0x15E0) advance by 1 - delta, the column wrapping into the rows above
// (+0x15DC) by the picture width in macroblocks (+0x1464). A predicted macroblock copies its
// prediction from the forward (+0x14F0, motion +0x1590) or backward (+0x1500, motion +0x15B4)
// reference, then adds the coded blocks (the pattern +0x15EC).
//
// The names are descriptive; the PC passes the decoder in
// EAX or ECX (whole-program optimisation).

extern "C"
{
	extern MpvMcBlockFn* g_mpvmc_Table;                                    // 0x00FDF908
	extern MpvIdctFn* g_mpvmc_IdctTable;                                   // 0x00FDF90C
}

// nothing to finish in this version
void MPVUMC_Finish()
{
}

// nothing to do at a frame's end in this version
void MPVUMC_EndOfFrame(MpvDecoder* dec)
{
}

// (the functions keep their void * parameters: they have C++ link names)
void MpvDecoder_StepMacroblock(MpvDecoder* dec, int delta)
{
	dec->m_address += 1 - delta;
	dec->m_column += 1 - delta;
	while (dec->m_column < 0)
	{
		dec->m_column += dec->m_picAtr.m_macroblockColumns;
		dec->m_row += -1;
	}
}

// the next macroblock: along the row, onto the next row after the last column
void MpvDecoder_NextMacroblock(MpvDecoder* dec)
{
	dec->m_column += 1;
	if (dec->m_column >= dec->m_picAtr.m_macroblockColumns)
	{
		dec->m_row += 1;
		dec->m_column = 0;
	}
	dec->m_address += 1;
}

// one plane's block of a macroblock from a reference; the table is indexed by whether the
// result is averaged, the width and the half pels of the vector
void mpvmc_CompensateBlock(int vectorY, int vectorX, int stride, int row, const unsigned char* source,
	unsigned char* target, int targetStride, int width, int rows, int column, int average)
{
	const int index = ((width >> 2) & 4) + ((vectorX & 1) + average * 4) * 2 + (vectorY & 1);
	const unsigned char* const from = source + ((vectorY >> 1) + row) * stride + (vectorX >> 1) + column;
	unsigned char* const to = target + stride * row + column;
	g_mpvmc_Table[index](from, to, stride, targetStride, rows);
}

// The coded blocks of a 4:2:0 macroblock (the pattern's top six bits: the four luma blocks, then
// the two chroma ones) listed with their place in the target picture and handed to the IDCT,
// which puts them (add 0) or adds them to the prediction (add 1).
void addBlocksFrame420(MpvDecoder* dec, unsigned int pattern, int add)
{
	const int coded = static_cast<int>(pattern) >> 24;
	MpvIdctBlock blocks[7];
	MpvIdctBlock* next = blocks;
	if ((coded & 0x3F) != 0)
	{
		const int column = dec->m_column * 16;
		const int row = dec->m_row * 16;
		if ((coded & 0x3C) != 0)
		{
			const int stride = dec->m_target.m_lumaStride;
			unsigned char* const luma = stride * row + dec->m_target.m_planeY + column;
			if ((coded & 0x20) != 0)
			{
				next->m_pCoefficients = dec->m_blockPointers[0];
				next->m_target = luma;
				next->m_stride = stride;
				++next;
			}
			if ((coded & 0x10) != 0)
			{
				next->m_pCoefficients = dec->m_blockPointers[1];
				next->m_target = luma + 8;
				next->m_stride = stride;
				++next;
			}
			if ((coded & 8) != 0)
			{
				next->m_pCoefficients = dec->m_blockPointers[2];
				next->m_target = luma + stride * 8;
				next->m_stride = stride;
				++next;
			}
			if ((coded & 4) != 0)
			{
				next->m_pCoefficients = dec->m_blockPointers[3];
				next->m_target = luma + 8 + stride * 8;
				next->m_stride = stride;
				++next;
			}
		}
		if ((coded & 3) != 0)
		{
			const int stride = dec->m_target.m_chromaStride;
			const int offset = (row >> 1) * stride + (column >> 1);
			if ((coded & 2) != 0)
			{
				next->m_pCoefficients = dec->m_blockPointers[4];
				next->m_target = dec->m_target.m_planeU + offset;
				next->m_stride = stride;
				++next;
			}
			if ((coded & 1) != 0)
			{
				next->m_pCoefficients = dec->m_blockPointers[5];
				next->m_target = dec->m_target.m_planeV + offset;
				next->m_stride = stride;
				++next;
			}
		}
		next->m_pCoefficients = 0;
		g_mpvmc_IdctTable[add](blocks);
	}
}

// an intra macroblock: all six blocks put
void MPVUMC_Intra(MpvDecoder* dec)
{
	addBlocksFrame420(dec, 0xFF000000, 0);
}

// skipped macroblocks: stepped back to the first, each one redone (the pattern is empty)
void MpvDecoder_RedoSkippedMacroblocks(MpvDecoder* dec, int delta)
{
	const MpvMacroblockFn redo = dec->m_predictMacroblock[kMpvPredictCurrent];
	const int last = dec->m_address;
	dec->m_codedBlockPattern = 0;
	MpvDecoder_StepMacroblock(dec, delta);
	while (dec->m_address < last)
	{
		redo(dec);
		MpvDecoder_NextMacroblock(dec);
	}
}

// the vector is held inside the picture; then the three planes' blocks are predicted
void MpvDecoder_PredictMacroblock(MpvDecoder* dec, const MpvPicture* reference, int average, const MpvVector* motion)
{
	int column = dec->m_column << 4;
	int row = dec->m_row << 4;
	const int columns = dec->m_picAtr.m_macroblockColumns << 4;
	const int rows = dec->m_picAtr.m_macroblockRows << 4;
	int x = motion->m_vectorX;
	int y = motion->m_vectorY;
	if (x < -column * 2)
	{
		x = -column * 2;
		++dec->m_vectorsClamped;
	}
	else if (x > (columns - column) * 2 - 0x20)
	{
		x = (columns - column) * 2 - 0x20;
		++dec->m_vectorsClamped;
	}
	if (y < -row * 2)
	{
		y = -row * 2;
		++dec->m_vectorsClamped;
	}
	else if (y > (rows - row) * 2 - 0x20)
	{
		y = (rows - row) * 2 - 0x20;
		++dec->m_vectorsClamped;
	}
	mpvmc_CompensateBlock(y, x, reference->m_lumaStride, row, reference->m_planeY,
		dec->m_target.m_planeY, reference->m_lumaStride, 0x10, 0x10, column, average);
	x /= 2;
	y /= 2;
	row >>= 1;
	column >>= 1;
	mpvmc_CompensateBlock(y, x, reference->m_chromaStride, row, reference->m_planeU,
		dec->m_target.m_planeU, reference->m_chromaStride, 8, 8, column, average);
	mpvmc_CompensateBlock(y, x, reference->m_chromaStride, row, reference->m_planeV,
		dec->m_target.m_planeV, reference->m_chromaStride, 8, 8, column, average);
}

void MpvDecoder_ForwardMacroblock(MpvDecoder* dec)
{
	MpvDecoder_PredictMacroblock(dec, &dec->m_frame.m_forward, 0, &dec->m_forward);
	addBlocksFrame420(dec, dec->m_codedBlockPattern, 1);
}

void MpvDecoder_BackwardMacroblock(MpvDecoder* dec)
{
	MpvDecoder_PredictMacroblock(dec, &dec->m_frame.m_backward, 0, &dec->m_backward);
	addBlocksFrame420(dec, dec->m_codedBlockPattern, 1);
}

void MpvDecoder_BidirectionalMacroblock(MpvDecoder* dec)
{
	MpvDecoder_PredictMacroblock(dec, &dec->m_frame.m_forward, 0, &dec->m_forward);
	MpvDecoder_PredictMacroblock(dec, &dec->m_frame.m_backward, 1, &dec->m_backward);
	addBlocksFrame420(dec, dec->m_codedBlockPattern, 1);
}

// skipped macroblocks of a P picture: copied from the forward reference
void MpvDecoder_CopySkippedMacroblocks(MpvDecoder* dec, int delta)
{
	const int last = dec->m_address;
	MpvVector motion;
	motion.m_vectorX = 0;
	motion.m_vectorY = 0;
	MpvDecoder_StepMacroblock(dec, delta);
	while (dec->m_address < last)
	{
		MpvDecoder_PredictMacroblock(dec, &dec->m_frame.m_forward, 0, &motion);
		MpvDecoder_NextMacroblock(dec);
	}
}
