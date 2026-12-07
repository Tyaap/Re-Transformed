// CRI MPV: the coefficient blocks of a macroblock decoded and handed to the IDCT (the slice
// decoders' block layer); the VLC table pointers.
#include "CriMpvDecoder.h"
#include <math.h>
#include <string.h>
#include "CriApi.h"

MpvVlcPointers g_mpvvlc_Pointers;                                     // 0x00EECDAC

// the six blocks of an intra macroblock: their coefficients read, then given to their planes
int MpvDecoder_DecodeIntraBlocks(MpvDecoder* dec)
{
	memset(dec->m_coefficients, 0, sizeof(dec->m_coefficients));
	MpvBlockState* const state = &dec->m_blockState;
	state->m_quantiser = dec->m_quantiserScale;
	state->m_matrix = dec->m_intraMatrix;
	state->m_nonIntra = 0;
	state->m_dcTable = dec->m_dcTableLuma;
	state->m_dcPredictor = &dec->m_dcPredictors[0];
	state->m_block = dec->m_coefficients[0];
	const int count0 = dec->m_decodeIntraBlock(dec, state);
	state->m_block = dec->m_coefficients[1];
	const int count1 = dec->m_decodeIntraBlock(dec, state);
	state->m_block = dec->m_coefficients[2];
	const int count2 = dec->m_decodeIntraBlock(dec, state);
	state->m_block = dec->m_coefficients[3];
	const int count3 = dec->m_decodeIntraBlock(dec, state);
	state->m_dcPredictor = &dec->m_dcPredictors[1];
	state->m_dcTable = dec->m_dcTableChroma;
	state->m_block = dec->m_coefficients[4];
	const int count4 = dec->m_decodeIntraBlock(dec, state);
	state->m_dcPredictor = &dec->m_dcPredictors[2];
	state->m_block = dec->m_coefficients[5];
	const int count5 = dec->m_decodeIntraBlock(dec, state);
	dec->m_outputBlock(dec->m_coefficients[0], dec->m_blockPointers[0], count0);
	dec->m_outputBlock(dec->m_coefficients[1], dec->m_blockPointers[1], count1);
	dec->m_outputBlock(dec->m_coefficients[2], dec->m_blockPointers[2], count2);
	dec->m_outputBlock(dec->m_coefficients[3], dec->m_blockPointers[3], count3);
	dec->m_outputBlock(dec->m_coefficients[4], dec->m_blockPointers[4], count4);
	dec->m_outputBlock(dec->m_coefficients[5], dec->m_blockPointers[5], count5);
	return 0;
}

// the coded blocks of a non-intra macroblock (bits 5..0 of the pattern), the same way
int MpvDecoder_DecodeInterBlocks(MpvDecoder* dec)
{
	MpvBlockState* const state = &dec->m_blockState;
	state->m_quantiser = dec->m_quantiserScale;
	state->m_matrix = dec->m_nonIntraMatrix;
	state->m_nonIntra = 1;
	int counts[6];
	int bits = static_cast<int>(dec->m_codedBlockPattern) << 2;
	for (int i = 0; i < 6; ++i)
	{
		if (bits < 0)
		{
			state->m_block = dec->m_coefficients[i];
			counts[i] = dec->m_decodeInterBlock(dec, state);
		}
		bits <<= 1;
	}
	int coded = static_cast<int>(dec->m_codedBlockPattern) << 2;
	if (coded < 0)
	{
		dec->m_outputBlock(dec->m_coefficients[0], dec->m_blockPointers[0], counts[0]);
	}
	coded <<= 1;
	if (coded < 0)
	{
		dec->m_outputBlock(dec->m_coefficients[1], dec->m_blockPointers[1], counts[1]);
	}
	coded <<= 1;
	if (coded < 0)
	{
		dec->m_outputBlock(dec->m_coefficients[2], dec->m_blockPointers[2], counts[2]);
	}
	coded <<= 1;
	if (coded < 0)
	{
		dec->m_outputBlock(dec->m_coefficients[3], dec->m_blockPointers[3], counts[3]);
	}
	coded <<= 1;
	if (coded < 0)
	{
		dec->m_outputBlock(dec->m_coefficients[4], dec->m_blockPointers[4], counts[4]);
	}
	coded <<= 1;
	if (coded < 0)
	{
		dec->m_outputBlock(dec->m_coefficients[5], dec->m_blockPointers[5], counts[5]);
	}
	return 0;
}

// the six blocks of an intra macroblock into the work blocks: the slice layer's output takes them
// all at once
int MpvDecoder_DecodeIntraBlocksToSlice(MpvDecoder* dec)
{
	memset(dec->m_workBlocks, 0, sizeof(dec->m_workBlocks));
	MpvBlockState* const state = &dec->m_blockState;
	state->m_quantiser = dec->m_quantiserScale;
	state->m_matrix = dec->m_intraMatrix;
	state->m_nonIntra = 0;
	state->m_dcTable = dec->m_dcTableLuma;
	state->m_dcPredictor = &dec->m_dcPredictors[0];
	state->m_block = dec->m_workBlocks[0];
	dec->m_slice.m_blockCounts[0] = static_cast<unsigned char>(dec->m_decodeIntraBlock(dec, state));
	state->m_block = dec->m_workBlocks[1];
	dec->m_slice.m_blockCounts[1] = static_cast<unsigned char>(dec->m_decodeIntraBlock(dec, state));
	state->m_block = dec->m_workBlocks[2];
	dec->m_slice.m_blockCounts[2] = static_cast<unsigned char>(dec->m_decodeIntraBlock(dec, state));
	state->m_block = dec->m_workBlocks[3];
	dec->m_slice.m_blockCounts[3] = static_cast<unsigned char>(dec->m_decodeIntraBlock(dec, state));
	state->m_dcTable = dec->m_dcTableChroma;
	state->m_dcPredictor = &dec->m_dcPredictors[1];
	state->m_block = dec->m_workBlocks[4];
	dec->m_slice.m_blockCounts[4] = static_cast<unsigned char>(dec->m_decodeIntraBlock(dec, state));
	state->m_dcPredictor = &dec->m_dcPredictors[2];
	state->m_block = dec->m_workBlocks[5];
	dec->m_slice.m_blockCounts[5] = static_cast<unsigned char>(dec->m_decodeIntraBlock(dec, state));
	dec->m_outputAllBlocks(&dec->m_slice);
	return 0;
}

// the same, into the work blocks: the slice layer's output takes them all at once
int MpvDecoder_DecodeInterBlocksToSlice(MpvDecoder* dec)
{
	MpvBlockState* const state = &dec->m_blockState;
	state->m_quantiser = dec->m_quantiserScale;
	state->m_matrix = dec->m_nonIntraMatrix;
	state->m_nonIntra = 1;
	int bits = static_cast<int>(dec->m_codedBlockPattern) << 2;
	for (int i = 0; i < 6; ++i)
	{
		if (bits < 0)
		{
			state->m_block = dec->m_workBlocks[i];
			dec->m_slice.m_blockCounts[i] = static_cast<unsigned char>(dec->m_decodeInterBlock(dec, state));
		}
		bits <<= 1;
	}
	dec->m_slice.m_pattern = dec->m_codedBlockPattern << 2;
	dec->m_outputSlice(&dec->m_slice);
	return 0;
}
