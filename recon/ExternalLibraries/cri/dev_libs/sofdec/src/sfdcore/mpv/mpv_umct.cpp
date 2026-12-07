// CRI MPV: motion compensation and output of the MPEG-1 decoder's macroblocks (umct).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"

extern "C"
{
	void mpvumct_PpicSkipMb(const int* position, const MpvPicture* target, const MpvPicture* reference);  // below
}

// the DC value of each block, through the saturation table, into its output pel; a chrominance
// mode (the count 4) moves the table for the luminance blocks
void mpvumct_OutputIntra6blk(const MpvOutputSet* outputs, const short (*blocks)[64], const unsigned char* clip)
{
	*outputs->m_blocks[0].m_pDestination = clip[blocks[0][0]];
	*outputs->m_blocks[1].m_pDestination = clip[blocks[1][0]];
	if (outputs->m_count == 4)
	{
		clip -= 0x10;
	}
	*outputs->m_blocks[2].m_pDestination = clip[blocks[2][0]];
	*outputs->m_blocks[3].m_pDestination = clip[blocks[3][0]];
	*outputs->m_blocks[4].m_pDestination = clip[blocks[4][0]];
	*outputs->m_blocks[5].m_pDestination = clip[blocks[5][0]];
}

extern "C"
{
	// the one-pel prediction from a whole-pel reference: the pel copied
	void mpvumct08_OneRef1p(MpvMcBlock* block)
	{
		*block->m_pDestination = *block->m_pReference;
	}

	// from a horizontal half-pel reference: the rounded mean of the pel and the next one
	void mpvumct08_OneRefH2(MpvMcBlock* block)
	{
		const unsigned char* const reference = block->m_pReference;
		*block->m_pDestination = static_cast<unsigned char>((reference[1] + reference[0] + 1) >> 1);
	}

	// from a vertical half-pel reference: the rounded mean of the pel and the one below
	void mpvumct08_OneRefV2(MpvMcBlock* block)
	{
		*block->m_pDestination = static_cast<unsigned char>((*block->m_pReferenceBelow + *block->m_pReference + 1) >> 1);
	}

	// from a half-pel reference both ways: the rounded mean of the pel, the one to its right and the
	// two below them
	void mpvumct08_OneRef4p(MpvMcBlock* block)
	{
		const unsigned char* const reference = block->m_pReference;
		const unsigned char* const below = block->m_pReferenceBelow;
		*block->m_pDestination = static_cast<unsigned char>((below[1] + reference[1] + below[0] + reference[0] + 2) >> 2);
	}
}  // extern "C"

// the first pel of each block from one reference; a coded block adds its coefficient
void mpvumct_OneRefMakeMb(const MpvMcSources* sources, const MpvOutputSet* outputs, unsigned int pattern)
{
	const unsigned char* const clip = sources->m_clipTable;
	const short* const coefficients = sources->m_coefficients;
	const unsigned char* const from = sources->m_prediction0;
	unsigned char value = from[0];
	if (static_cast<int>(pattern) < 0)
	{
		value = clip[value + coefficients[0]];
	}
	*outputs->m_blocks[0].m_pDestination = value;
	value = (pattern & 0x40000000) == 0 ? from[0x40] : clip[coefficients[0x40] + from[0x40]];
	*outputs->m_blocks[1].m_pDestination = value;
	value = (pattern & 0x20000000) == 0 ? from[0x80] : clip[coefficients[0x80] + from[0x80]];
	*outputs->m_blocks[2].m_pDestination = value;
	value = (pattern & 0x10000000) == 0 ? from[0xC0] : clip[coefficients[0xC0] + from[0xC0]];
	*outputs->m_blocks[3].m_pDestination = value;
	value = (pattern & 0x8000000) == 0 ? from[0x100] : clip[coefficients[0x100] + from[0x100]];
	*outputs->m_blocks[4].m_pDestination = value;
	value = (pattern & 0x4000000) == 0 ? from[0x140] : clip[coefficients[0x140] + from[0x140]];
	*outputs->m_blocks[5].m_pDestination = value;
}

// the same from the average of two references
void mpvumct_BiMakeMb(const MpvMcSources* sources, const MpvOutputSet* outputs, unsigned int pattern)
{
	const short* const coefficients = sources->m_coefficients;
	const unsigned char* const clip = sources->m_clipTable;
	const unsigned char* const first = sources->m_prediction0;
	const unsigned char* const second = sources->m_prediction1;
	int average = (second[0] + 1 + first[0]) >> 1;
	*outputs->m_blocks[0].m_pDestination = static_cast<int>(pattern) < 0 ? clip[coefficients[0] + average] : static_cast<unsigned char>(average);
	average = (second[0x40] + 1 + first[0x40]) >> 1;
	*outputs->m_blocks[1].m_pDestination = (pattern & 0x40000000) == 0 ? static_cast<unsigned char>(average) : clip[coefficients[0x40] + average];
	average = (second[0x80] + 1 + first[0x80]) >> 1;
	*outputs->m_blocks[2].m_pDestination = (pattern & 0x20000000) == 0 ? static_cast<unsigned char>(average) : clip[coefficients[0x80] + average];
	average = (second[0xC0] + 1 + first[0xC0]) >> 1;
	*outputs->m_blocks[3].m_pDestination = (pattern & 0x10000000) == 0 ? static_cast<unsigned char>(average) : clip[coefficients[0xC0] + average];
	average = (second[0x100] + 1 + first[0x100]) >> 1;
	*outputs->m_blocks[4].m_pDestination = (pattern & 0x8000000) == 0 ? static_cast<unsigned char>(average) : clip[coefficients[0x100] + average];
	average = (second[0x140] + 1 + first[0x140]) >> 1;
	if ((pattern & 0x4000000) != 0)
	{
		*outputs->m_blocks[5].m_pDestination = clip[coefficients[0x140] + average];
		return;
	}
	*outputs->m_blocks[5].m_pDestination = static_cast<unsigned char>(average);
}

// a skipped macroblock of the one-pel output: its pels copied from the reference
void mpvumct_PpicSkipMb(const int* position, const MpvPicture* target, const MpvPicture* reference)
{
	target->m_planeU[position[0]] = reference->m_planeU[position[0]];
	target->m_planeV[position[0]] = reference->m_planeV[position[0]];
	const unsigned char* const from = reference->m_planeY + position[1];
	const unsigned char pel = from[0];
	const unsigned char right = from[1];
	const unsigned char below = from[target->m_lumaStride];
	const unsigned char belowRight = from[target->m_lumaStride + 1];
	target->m_planeY[position[1]] = pel;
	target->m_planeY[position[1] + 1] = right;
	target->m_planeY[target->m_lumaStride + position[1]] = below;
	target->m_planeY[target->m_lumaStride + position[1] + 1] = belowRight;
}

extern "C"
{
	// a block's position in the picture from its macroblock (+0xC column, +0xE row)
	void mpvlib_GetBlockPosition(const MpvDecoder* handle, int* position, const MpvPicture* block)
	{
		const int row = handle->m_row;
		const int column = handle->m_column;
		position[0] = block->m_chromaStride * row + column;
		position[1] = static_cast<int>(block->m_lumaStride) * row * 2 + column * 2;
	}

	// back some macroblocks (the handle in EAX), wrapping to earlier rows
	void mpvlib_RewindMacroblocks(MpvDecoder* handle, int count)
	{
		handle->m_address += 1 - count;
		handle->m_column += 1 - count;
		while (handle->m_column < 0)
		{
			handle->m_column += handle->m_picAtr.m_macroblockColumns;
			handle->m_row -= 1;
		}
	}

	// the next macroblock (the handle in EAX), wrapping to the next row
	void mpvlib_NextMacroblock(MpvDecoder* handle)
	{
		handle->m_column += 1;
		if (handle->m_column >= handle->m_picAtr.m_macroblockColumns)
		{
			handle->m_row += 1;
			handle->m_column = 0;
		}
		handle->m_address += 1;
	}
}  // extern "C"

// an intra macroblock of the one-pel output: the pels' places, then their DC values
void mpvlib_OutputIntraDcMb(MpvDecoder* dec)
{
	int position[2];
	const MpvPicture* const target = &dec->m_target;
	MpvOutputSet* const outputs = &dec->m_outputs;
	mpvlib_GetBlockPosition(dec, position, target);
	outputs->m_blocks[0].m_pDestination = target->m_planeU + position[0];
	outputs->m_blocks[1].m_pDestination = target->m_planeV + position[0];
	outputs->m_blocks[2].m_pDestination = target->m_planeY + position[1];
	outputs->m_blocks[3].m_pDestination = outputs->m_blocks[2].m_pDestination + 1;
	outputs->m_blocks[4].m_pDestination = outputs->m_blocks[2].m_pDestination + target->m_lumaStride;
	outputs->m_blocks[5].m_pDestination = outputs->m_blocks[4].m_pDestination + 1;
	mpvumct_OutputIntra6blk(outputs, dec->m_blocks, dec->m_clipTable);
}

// A predicted macroblock of the one-pel output. The vector is held inside the picture (and counted when
// it was not) and rounded to half pels; its half bits choose the predictors, the chroma with half the
// vector. The six blocks' predictions go to consecutive 0x40 bytes.
namespace
{
	typedef void (*MpvMcPredictor)(MpvMcBlock* block);

	const MpvMcPredictor kPredictors[4] =   // 0x00A5EB64
	{
		mpvumct08_OneRef1p,
		mpvumct08_OneRefH2,
		mpvumct08_OneRefV2,
		mpvumct08_OneRef4p,
	};

	const int kBlockBytes = 0x40;

	// kept: the original addresses the output set through a pointer of its own (lea edi, [dec + 0x13A0], the
	// second destination read back through it) at all three DcMb sites, the form of an inlined reference parameter
	// (00913130 / 009131D0); 2.68 has no symbol for it, the PC build inlines it.
	// the six blocks' destinations in the target picture at the macroblock position
	void SetOutputDestinations(MpvOutputSet& outputs, const MpvPicture& target, const int* position)
	{
		outputs.m_blocks[0].m_pDestination = target.m_planeU + position[0];
		outputs.m_blocks[1].m_pDestination = target.m_planeV + position[0];
		outputs.m_blocks[2].m_pDestination = target.m_planeY + position[1];
		outputs.m_blocks[3].m_pDestination = outputs.m_blocks[2].m_pDestination + 1;
		outputs.m_blocks[4].m_pDestination = outputs.m_blocks[2].m_pDestination + target.m_lumaStride;
		outputs.m_blocks[5].m_pDestination = outputs.m_blocks[4].m_pDestination + 1;
	}
}

static void mpvlib_PredictMb(MpvDecoder* dec, const MpvVector* vector, unsigned char* destination, int* position, const MpvPicture* reference)
{
	const int chromaStride = reference->m_chromaStride;
	const int lumaStride = reference->m_lumaStride;
	mpvlib_GetBlockPosition(dec, position, reference);
	int vectorX = vector->m_vectorX;
	const int lowX = dec->m_column * -0x20;
	const int highX = (dec->m_picAtr.m_macroblockColumns * 0x10 - dec->m_column * 0x10) * 2 - 0x20;
	if (vectorX < lowX)
	{
		++dec->m_vectorsClamped;
		vectorX = lowX;
	}
	else if (vectorX > highX)
	{
		++dec->m_vectorsClamped;
		vectorX = highX;
	}
	int vectorY = vector->m_vectorY;
	const int lowY = dec->m_row * -0x20;
	const int highY = (dec->m_picAtr.m_macroblockRows * 0x10 - dec->m_row * 0x10) * 2 - 0x20;
	if (vectorY < lowY)
	{
		++dec->m_vectorsClamped;
		vectorY = lowY;
	}
	else if (vectorY > highY)
	{
		++dec->m_vectorsClamped;
		vectorY = highY;
	}
	const int pelX = vectorX < 0 ? -((4 - vectorX) / 8) : (vectorX + 4) / 8;
	const int pelY = vectorY < 0 ? -((4 - vectorY) / 8) : (vectorY + 4) / 8;
	const MpvMcPredictor lumaPredictor = kPredictors[(pelX & 1) + (pelY & 1) * 2];
	const int chromaOffset = position[0] + (pelY / 2 >> 1) * chromaStride + (pelX / 2 >> 1);
	const int chromaHalfX = pelX / 2 & 1;
	const MpvMcPredictor chromaPredictor = kPredictors[chromaHalfX + (pelY / 2 & 1) * 2];
	MpvMcBlock* const mc = &dec->m_mc;

	mc->m_stride = chromaStride;
	mc->m_pDestination = destination;
	mc->m_pReference = reference->m_planeU + chromaOffset;
	mc->m_pReferenceBelow = mc->m_pReference + chromaHalfX + chromaStride;
	chromaPredictor(mc);
	mc->m_pDestination = destination + kBlockBytes;
	mc->m_pReference = reference->m_planeV + chromaOffset;
	mc->m_pReferenceBelow = mc->m_pReference + chromaHalfX + chromaStride;
	chromaPredictor(mc);

	mc->m_stride = lumaStride;
	mc->m_pDestination = destination + kBlockBytes * 2;
	mc->m_pReference = reference->m_planeY + position[1] + (pelY >> 1) * lumaStride + (pelX >> 1);
	mc->m_pReferenceBelow = mc->m_pReference + (pelX & 1) + lumaStride;
	lumaPredictor(mc);
	++mc->m_pReference;
	++mc->m_pReferenceBelow;
	mc->m_pDestination = destination + kBlockBytes * 3;
	lumaPredictor(mc);
	mc->m_pReference += lumaStride - 1;
	mc->m_pReferenceBelow += lumaStride - 1;
	mc->m_pDestination = destination + kBlockBytes * 4;
	lumaPredictor(mc);
	++mc->m_pReference;
	++mc->m_pReferenceBelow;
	mc->m_pDestination = destination + kBlockBytes * 5;
	lumaPredictor(mc);
}

extern "C"
{
	// the skipped macroblocks from some back up to the one decoding had reached: their pels copied
	// from the forward reference to the frame being decoded
	void mpvlib_SkipMacroblocks(MpvDecoder* handle, int count)
	{
		const int reached = handle->m_address;
		MpvFrame* const frame = &handle->m_frame;
		mpvlib_RewindMacroblocks(handle, count);
		while (handle->m_address < reached)
		{
			int position[2];
			mpvlib_GetBlockPosition(handle, position, &frame->m_forward);
			mpvumct_PpicSkipMb(position, &frame->m_backward, &frame->m_forward);
			mpvlib_NextMacroblock(handle);
		}
	}

	// the macroblock function (+0x1574) run again from some macroblocks back up to the one the
	// decoding had reached (+0x15D8); +0x15EC cleared (decoder function 3)
	void mpvlib_RedoMacroblocks(MpvDecoder* handle, int count)
	{
		const MpvMacroblockFn function = handle->m_predictMacroblock[kMpvPredictCurrent];
		const int reached = handle->m_address;
		handle->m_codedBlockPattern = 0;
		mpvlib_RewindMacroblocks(handle, count);
		while (handle->m_address < reached)
		{
			function(handle);
			mpvlib_NextMacroblock(handle);
		}
	}

	// a macroblock predicted from the forward reference
	void mpvlib_OutputForwardDcMb(MpvDecoder* dec)
	{
		int position[2];
		mpvlib_PredictMb(dec, &dec->m_forward, dec->m_sources.m_prediction0, position, &dec->m_frame.m_forward);
		SetOutputDestinations(dec->m_outputs, dec->m_target, position);
		mpvumct_OneRefMakeMb(&dec->m_sources, &dec->m_outputs, dec->m_codedBlockPattern);
	}

	// a macroblock predicted from the backward reference
	void mpvlib_OutputBackwardDcMb(MpvDecoder* dec)
	{
		int position[2];
		mpvlib_PredictMb(dec, &dec->m_backward, dec->m_sources.m_prediction0, position, &dec->m_frame.m_backward);
		SetOutputDestinations(dec->m_outputs, dec->m_target, position);
		mpvumct_OneRefMakeMb(&dec->m_sources, &dec->m_outputs, dec->m_codedBlockPattern);
	}

	// a macroblock predicted from the average of both references
	void mpvlib_OutputBiDcMb(MpvDecoder* dec)
	{
		int position[2];
		mpvlib_PredictMb(dec, &dec->m_forward, dec->m_sources.m_prediction0, position, &dec->m_frame.m_forward);
		mpvlib_PredictMb(dec, &dec->m_backward, dec->m_sources.m_prediction1, position, &dec->m_frame.m_backward);
		SetOutputDestinations(dec->m_outputs, dec->m_target, position);
		mpvumct_BiMakeMb(&dec->m_sources, &dec->m_outputs, dec->m_codedBlockPattern);
	}
}  // extern "C"
