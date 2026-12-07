// Parameter lists and every local name are descriptive
// guesses.
//
// The decoder's fields used: +0x1414 count the errors, +0x1444 the threads' affinity, +0x1450,
// +0x1460, +0x1464 the macroblocks per row, +0x1468, +0x14E8 the macroblocks decoded, +0x14EC the
// errors, +0x1530 the slices, +0x1560 the macroblock decoder, +0x158C the quantiser scale,
// +0x15D8 the macroblock address, +0x15DC the row, +0x15E4 the last macroblock, +0x162C the
// slice's chunk, +0x1634 the bits used of its first byte, +0x169C the picture's end, +0x16B4,
// +0x16B8 aborted, +0x16BC the multi-threaded decoder.
// A slice's result: the macroblocks decoded, the errors, the skipped, two positions and whether
// it reached the picture's last macroblock.

#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <string.h>
void MPVDEC_ResetMv(MpvVector* vector);                                    // 0x009B94B0 (mpv_dec.cpp)
void MpvDecoder_ResetDcPredictors(MpvDecoder* dec);                        // 0x009B94D0 (mpv_dec.cpp)
extern "C"
{
	void mpvsl_ConcealTaskGap(MpvDecoder* dec, int lastRow, int address);
	void mpvsl_DecTaskOne(MpvDecoder* dec, SJ sj, int* total);
	MpvDecoder* mpvsl_DuplicateObj(MpvDecoder* dec, int worker);
	void mpvsl_RequestStop(MpvDecoder* dec);
	MpvSliceInterface g_mpvsl_TaskInterface = { mpvsl_DecTaskOne, mpvsl_DuplicateObj, mpvsl_RequestStop, mpvsl_ConcealTaskGap };                                // 0x00BBEA0C

	void MPVSL_DecSliceOne(MpvDecoder* dec, SJ sj, int* result);
}

// the next big-endian word, a byte at a time (the first byte sign-extended), the pointer walked past it
#define MPV_READ32(dst, q)                \
    dst = static_cast<signed char>(*(q)++); \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;

extern "C"
{
	void MPVSL_Destroy(MpvDecoder* dec)
	{
		if (dec->m_multi != 0)
		{
			MPVMULTI_Destroy(dec->m_multi);
			dec->m_multi = 0;
		}
	}

	// one slice: its header (the row from the start code, the quantiser scale, the extra information
	// skipped), then its macroblocks by the decoder's macroblock decoder
	void MPVSL_DecSliceOne(MpvDecoder* dec, SJ sj, int* result)
	{
		result[3] = -1;
		result[4] = -1;
		result[0] = 0;
		result[1] = 0;
		result[2] = 0;
		int* const first = result + 3;
		result[5] = 0;
		const int errors = dec->m_error.m_errors;
		int* const second = result + 4;
		const int decoded = dec->m_error.m_decoded;
		dec->m_progressCountdown = dec->m_progressInterval;
		dec->m_vectorsClamped = 0;
		SJCK* const chunk = &dec->m_chunk;
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
		const unsigned char* p = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & 0xFFFFFFFC);
		const int offset = static_cast<int>(reinterpret_cast<unsigned int>(chunk->data) - reinterpret_cast<unsigned int>(p));
		int bit = offset * 8;
		unsigned int cur;
		MPV_READ32(cur, p);
		cur <<= bit;
		unsigned int next;
		MPV_READ32(next, p);
		if (bit != 0)
		{
			cur |= next >> (0x20 - offset * 8);
			next <<= bit;
		}
		unsigned int after;
		MPV_READ32(after, p);
		const int row = static_cast<unsigned char>(cur) - 1;    // the start code's last byte
		dec->m_address = dec->m_picAtr.m_macroblockColumns * row - 1;
		dec->m_row = row;
		dec->m_column = -1;
		unsigned int word;
		if (bit < 0x1B)
		{
			bit += 5;
			word = next << 5;
			dec->m_quantiserScale = next >> 0x1B;
		}
		else
		{
			bit -= 0x1B;
			if (bit == 0)
			{
				dec->m_quantiserScale = next >> 0x1B;
			}
			else
			{
				dec->m_quantiserScale = (after >> (5 - bit) | next) >> 0x1B;
				after <<= bit;
			}
			word = after;
			MPV_READ32(after, p);
		}
		MPVDEC_ResetMv(&dec->m_forward);
		MPVDEC_ResetMv(&dec->m_backward);
		MpvDecoder_ResetDcPredictors(dec);
		SJCK rest;
		if (static_cast<int>(word) < 0)
		{
			rest.data = chunk->data;
			int bytes = bit + 7;
			do
			{
				bit += 9;
				bytes += 9;
				if (bit < 0x20)
				{
					word <<= 9;
				}
				else
				{
					bit -= 0x20;
					word = after << bit;
					MPV_READ32(after, p);
					bytes -= 0x20;
				}
				if (dec->m_chunk.len <= reinterpret_cast<int>(p + ((bytes >> 3) - reinterpret_cast<int>(rest.data)) - 8))
				{
					return;
				}
			} while (static_cast<int>(word) < 0);
		}
		++bit;    // the extra-information flag
		if (bit >= 0x20)
		{
			bit -= 0x20;
			p += 4;
		}
		dec->m_chunkBitOffset = bit & 7;
		SJ_SplitChunk(chunk, static_cast<int>(p + ((bit - (bit & 7) + 7) >> 3) - chunk->data) - 8, chunk, &rest);
		sj->vtbl->PutChunk(sj, 0, chunk);
		sj->vtbl->UngetChunk(sj, 1, &rest);
		dec->m_decodeSlice(dec, sj);
		if (dec->m_lastMacroblock <= dec->m_address)
		{
			result[5] = 1;
		}
		result[0] = dec->m_error.m_decoded - decoded;
		result[1] = dec->m_error.m_errors - errors;
		result[2] = dec->m_vectorsClamped;
		mpvlib_GetRowRange(dec, first, second);
	}

	// a worker's context (the task interface's slot 1): the decoder copied (up to its unused tail)
	// into the worker's decoder after it, its pointers into itself set up again
	MpvDecoder* mpvsl_DuplicateObj(MpvDecoder* dec, int worker)
	{
		MpvDecoder* const copy = dec + worker;
		memcpy(copy, dec, offsetof(MpvDecoder, m_unused16C0));
		MPVLIB_InitObjSelfReferential(copy);
		MPVLIB_InitDctPaSelfReferential(copy);
		return copy;
	}

	// the slice decoding asked to stop (the multi-threaded decoder's table, 0x00BBEA14)
	void mpvsl_RequestStop(MpvDecoder* dec)
	{
		if (dec != 0)
		{
			dec->m_aborted = 1;
		}
	}

	// a gap between two workers' slices (the task interface's slot 3): the rows up to the given one
	// taken as decoded, the decoder moved to the given macroblock and the picture's end step run
	void mpvsl_ConcealTaskGap(MpvDecoder* dec, int lastRow, int address)
	{
		if (dec != 0)
		{
			dec->m_lastRow = lastRow;
			dec->m_address = address;
			dec->m_row = address / dec->m_picAtr.m_macroblockColumns;
			dec->m_column = address % dec->m_picAtr.m_macroblockColumns;
			dec->m_decodePictureEnd(dec);
		}
	}

	// a picture's slices: on the multi-threaded decoder when there is one, else one by one until a
	// slice of a lower row (or not a slice) follows; the rest of the picture counted as decoded
	int MPVSL_DecPicture(MpvDecoder* dec, SJ sj)
	{
		mpvlib_BeginPicture(dec);
		if (dec->m_multi != 0)
		{
			MPVMULTI_SetAffinity(dec->m_multi, dec->m_cond.m_threadAffinity);
			MpvMultiInfo info;
			info.m_lastMacroblock = dec->m_lastMacroblock;
			info.m_height = dec->m_picAtr.m_height;
			info.m_decoder = dec;
			info.m_interface = &g_mpvsl_TaskInterface;
			info.m_unknown8 = 1;
			const int result = MPVMULTI_DecPicture(dec->m_multi, sj, &dec->m_frame, &info);
			if (info.m_used != 0)
			{
				dec->m_error.m_decoded += info.m_decoded;
				dec->m_error.m_errors += info.m_errors;
				dec->m_frame.m_slices = info.m_slices;
				return result;
			}
		}
		int skipped = 0;
		unsigned int last = 0x101;
		dec->m_frame.m_slices = 0;
		if (dec->m_aborted == 0)
		{
			for (;;)
			{
				const int error = MPVHDEC_RecoverSj(dec, 0xFFFFFFFF, sj);
				if (error != 0)
				{
					return MPVERR_SetCode(dec, error);
				}
				SJCK chunk;
				sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, &chunk);
				sj->vtbl->UngetChunk(sj, 1, &chunk);
				if (chunk.len < 4 || (MPV_CheckDelim(chunk.data) & 1) == 0)
				{
					break;
				}
				const unsigned int code = chunk.data[3] | 0x100;
				if (code < last)
				{
					++dec->m_error.m_decoded;
					break;
				}
				++dec->m_frame.m_slices;
				int result[6];
				MPVSL_DecSliceOne(dec, sj, result);
				skipped += result[2];
				if (result[5] != 0)
				{
					break;
				}
				last = code;
				if (dec->m_aborted != 0)
				{
					return 0;
				}
			}
			if (dec->m_address != dec->m_lastMacroblock)
			{
				++dec->m_error.m_decoded;
				dec->m_address = dec->m_lastMacroblock + 1;
				dec->m_row = dec->m_picAtr.m_macroblockRows;
				dec->m_column = 0;
				dec->m_decodePictureEnd(dec);
			}
			if (skipped != 0)
			{
				dec->m_error.m_decoded += skipped;
			}
		}
		return 0;
	}

	// a worker's task: the slices of one start code, decoded one after another until one fails or
	// reaches the end
	void mpvsl_DecTaskOne(MpvDecoder* dec, SJ sj, int* total)
	{
		total[3] = -1;
		total[4] = -1;
		total[0] = 0;
		total[1] = 0;
		total[2] = 0;
		total[5] = 0;
		unsigned int code;
		if ((MPV_GoGetNextDelimSj(sj, &code) & 1) == 0)
		{
			return;
		}
		mpvlib_ResetRowRange(dec);
		int result[6];
		for (;;)
		{
			MPVSL_DecSliceOne(dec, sj, result);
			total[0] += result[0];
			total[1] += result[1];
			total[2] += result[2];
			const int count = result[0] + result[2];
			if (count != 0)
			{
				dec->m_error.m_decoded += count;
				if (dec->m_cond.m_cond1 == 0)
				{
					break;
				}
				dec->m_error.m_errors += count;
			}
			if (result[5] != 0 || dec->m_aborted != 0 || MPVHDEC_RecoverSj(dec, 0xFFFFFFFF, sj) != 0)
			{
				break;
			}
			unsigned int next;
			MPV_GoGetNextDelimSj(sj, &next);
			if (code != next)
			{
				break;
			}
		}
		total[3] = result[3];
		total[4] = result[4];
		total[5] = result[5];
	}
}  // extern "C"
