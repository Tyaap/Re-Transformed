// The decoder (an MPV handle, CriMpvDecoder.h) reads the MPEG headers from a stream joint (SJ: an
// interface whose slot 6 gets a chunk of a lane, slot 7 ungets and slot 8 puts it back; a chunk
// is a byte pointer and a length). The sequence header is read with the library's bit reader:
// big-endian words from a word-aligned pointer, the current word shifted by the bits used, the
// next word preloaded (the MPV_GETBITS macros below). The PC build passes the decoder and the
// stream to the static helpers in registers (EAX / ESI / EDI); they are written with ordinary
// parameters.

#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <stdlib.h>
#include <string.h>
extern "C"
{
	unsigned int MPV_GoNextDelimSj(SJ sj);                                   // 0x00905240
	int mpvhdec_AnalyUd(int len, MpvDecoder* dec, unsigned char* data);
	const unsigned char* g_mpvhdec_ZigzagTables[3];                   // 0x00EECD90 (the second, 0x00EECD94, is the default)
	const unsigned char* g_mpvhdec_IntraMatrices[3];                  // 0x00EECDA0

	void MPV_GetPicUsr(const MpvDecoder* dec, void** usr, int* size);
	unsigned int mpvhdec_GetCurDelim(SJ sj, SJCK* chunk);
	int mpvhdec_GetCodec(MpvDecoder* dec, SJCK* chunk);
	void mpvhdec_InitZigzag(MpvDecoder* dec);
	void mpvhdec_InitIqm(MpvDecoder* dec);
	void mpvhdec_InitNqm(MpvDecoder* dec);
	int MPV_MoveChunk(SJ sj, int lane, int bytes);
	int MPV_MoveChunk2(SJ sj, int lane, int bytes);
	int mpvhdec_DecShcSj(MpvDecoder* dec, SJ sj);
	int mpvhdec_DecEscSj(MpvDecoder* dec, SJ sj);
	int MPVHDEC_RecoverSj(MpvDecoder* dec, unsigned int mask, SJ sj);
	unsigned int mpvhdec_DecUdscSj(MpvDecoder* dec, SJ sj);
	unsigned int MPV_GoGetNextDelimSj(SJ sj, unsigned int* code);
	int mpvhdec_DecSeqUdsc(MpvDecoder* dec, const char* data, int len);
	int mpvhdec_DecGscSj(MpvDecoder* dec, SJ sj);
	int mpvhdec_DecPscSj(MpvDecoder* dec, SJ sj);
	int MPV_DecodePicAtrSj(MpvDecoder* dec, SJ sj);
	void MPV_RequestAbort(MpvDecoder* dec);
	// the slice decoders by the picture type (1 I, 2 P, 3 B, 4 D)
	extern const MpvSliceFn g_mpvhdec_PicTypeCodes[5] =
	{
		0, &mpvsl_DecodeIPictureMacroblocks, &mpvsl_DecodePredictedMacroblocks,
		&mpvsl_DecodeBPictureMacroblocks, &mpvsl_DecodeDPictureMacroblocks
	};    // 0x00A5D2EC
}

// the next big-endian word, a byte at a time (the first byte sign-extended), the pointer walked past it
#define MPV_READ32(dst, q)                \
    dst = static_cast<signed char>(*(q)++); \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;

// the bit reader: cur holds the next bits at its top, next the following word, bit the bits used
#define MPV_GETBITS(n, dst)                                              \
    if (bit < 32 - (n))                                                  \
    {                                                                    \
        bit += (n);                                                      \
        dst = cur >> (32 - (n));                                         \
        cur <<= (n);                                                     \
    }                                                                    \
    else                                                                 \
    {                                                                    \
        bit -= 32 - (n);                                                 \
        if (bit == 0)                                                    \
        {                                                                \
            dst = cur >> (32 - (n));                                     \
            cur = next;                                                  \
        }                                                                \
        else                                                             \
        {                                                                \
            dst = (next >> ((n) - bit) | cur) >> (32 - (n));             \
            cur = next << bit;                                           \
        }                                                                \
        MPV_READ32(next, p);                                              \
    }

#define MPV_SKIPBITS(n)                                                  \
    bit += (n);                                                          \
    if (bit < 32)                                                        \
    {                                                                    \
        cur <<= (n);                                                     \
    }                                                                    \
    else                                                                 \
    {                                                                    \
        bit -= 32;                                                       \
        cur = next << bit;                                               \
        MPV_READ32(next, p);                                              \
    }

#define MPV_GETBIT(dst)                                                  \
    dst = static_cast<int>(cur) < 0 ? 1u : 0u;                           \
    if (bit == 31)                                                       \
    {                                                                    \
        bit = 0;                                                         \
        cur = next;                                                      \
        MPV_READ32(next, p);                                              \
    }                                                                    \
    else                                                                 \
    {                                                                    \
        ++bit;                                                           \
        cur <<= 1;                                                       \
    }

// the table functions with C++ linkage (mpv_umct.cpp, mpv_umc_m2v.cpp)
void mpvlib_OutputIntraDcMb(MpvDecoder* dec);                                // 0x00912DF0
void MPVUMC_Intra(MpvDecoder* dec);                                          // 0x009BA720
void MpvDecoder_RedoSkippedMacroblocks(MpvDecoder* dec, int count);          // 0x009BA740
void MpvDecoder_ForwardMacroblock(MpvDecoder* dec);                          // 0x009BA8C0
void MpvDecoder_BackwardMacroblock(MpvDecoder* dec);                         // 0x009BA8F0
void MpvDecoder_BidirectionalMacroblock(MpvDecoder* dec);                    // 0x009BA920
void MpvDecoder_CopySkippedMacroblocks(MpvDecoder* dec, int count);          // 0x009BA970

extern "C"
{
	// the library's decoding functions: the default ones set in their tables
	void mpvlib_InitFuncs()
	{
		g_mpvlib_Funcs.m_skip[0] = 0;
		g_mpvlib_Funcs.m_skip[1] = 0;
		g_mpvlib_Funcs.m_skip[2] = 0;
		g_mpvlib_Funcs.m_skip[3] = 0;
		g_mpvlib_Funcs.m_skip[4] = 0;
		g_mpvlib_Funcs.m_skip[5] = 0;
		g_mpvlib_Funcs.m_skip[6] = 0;
		g_mpvlib_Funcs.m_skip[7] = 0;
		g_mpvlib_Funcs.m_skip[8] = 0;
		g_mpvlib_Funcs.m_skip[9] = 0;
		memset(g_mpvlib_Funcs.m_output, 0, sizeof(g_mpvlib_Funcs.m_output));
		g_mpvlib_Funcs.m_fn157C[0] = 0;
		g_mpvlib_Funcs.m_fn157C[1] = 0;
		g_mpvlib_Funcs.m_fn157C[2] = 0;
		g_mpvlib_Funcs.m_fn157C[3] = 0;
		g_mpvlib_Funcs.m_fn157C[4] = 0;
		g_mpvlib_Funcs.m_fn157C[5] = 0;
		g_mpvlib_Funcs.m_fn157C[6] = 0;
		g_mpvlib_Funcs.m_fn157C[7] = 0;
		g_mpvlib_Funcs.m_fn157C[8] = 0;
		g_mpvlib_Funcs.m_fn157C[9] = 0;
		g_mpvlib_Funcs.m_fn1578[0] = 0;
		g_mpvlib_Funcs.m_fn1578[1] = 0;
		g_mpvlib_Funcs.m_fn1578[2] = 0;
		g_mpvlib_Funcs.m_fn1578[3] = 0;
		g_mpvlib_Funcs.m_fn1578[4] = 0;
		g_mpvlib_Funcs.m_fn1578[5] = 0;
		g_mpvlib_Funcs.m_fn1578[6] = 0;
		g_mpvlib_Funcs.m_fn1578[7] = 0;
		g_mpvlib_Funcs.m_fn1578[8] = 0;
		g_mpvlib_Funcs.m_fn1578[9] = 0;
		g_mpvlib_Funcs.m_fn1580[0] = 0;
		g_mpvlib_Funcs.m_fn1580[1] = 0;
		g_mpvlib_Funcs.m_fn1580[2] = 0;
		g_mpvlib_Funcs.m_fn1580[3] = 0;
		g_mpvlib_Funcs.m_fn1580[4] = 0;
		g_mpvlib_Funcs.m_fn1580[5] = 0;
		g_mpvlib_Funcs.m_fn1580[6] = 0;
		g_mpvlib_Funcs.m_fn1580[7] = 0;
		g_mpvlib_Funcs.m_fn1580[8] = 0;
		g_mpvlib_Funcs.m_fn1580[9] = 0;
		g_mpvlib_Funcs.m_skipAlt[0] = 0;
		g_mpvlib_Funcs.m_skipAlt[1] = 0;
		g_mpvlib_Funcs.m_skipAlt[2] = 0;
		g_mpvlib_Funcs.m_skipAlt[3] = 0;
		g_mpvlib_Funcs.m_skipAlt[4] = 0;
		g_mpvlib_Funcs.m_skipAlt[5] = 0;
		g_mpvlib_Funcs.m_skipAlt[6] = 0;
		g_mpvlib_Funcs.m_skipAlt[7] = 0;
		g_mpvlib_Funcs.m_skipAlt[8] = 0;
		g_mpvlib_Funcs.m_skipAlt[9] = 0;
		memset(g_mpvlib_Funcs.m_outputAlt, 0, sizeof(g_mpvlib_Funcs.m_outputAlt));
		g_mpvlib_Funcs.m_fn157CAlt[0] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[1] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[4] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[5] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[6] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[7] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[8] = 0;
		g_mpvlib_Funcs.m_fn157CAlt[9] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[0] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[1] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[2] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[4] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[5] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[6] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[7] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[8] = 0;
		g_mpvlib_Funcs.m_fn1578Alt[9] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[0] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[1] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[2] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[4] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[5] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[6] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[7] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[8] = 0;
		g_mpvlib_Funcs.m_fn1580Alt[9] = 0;
		g_mpvlib_Funcs.m_skip[1] = MpvDecoder_CopySkippedMacroblocks;
		g_mpvlib_Funcs.m_skip[2] = MpvDecoder_CopySkippedMacroblocks;
		g_mpvlib_Funcs.m_output[1] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[2] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[3] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[4] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[11] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[12] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[13] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_output[14] = MPVUMC_Intra;
		g_mpvlib_Funcs.m_fn157C[2] = MpvDecoder_ForwardMacroblock;
		g_mpvlib_Funcs.m_fn157C[3] = MpvDecoder_ForwardMacroblock;
		g_mpvlib_Funcs.m_skipAlt[1] = mpvlib_SkipMacroblocks;
		g_mpvlib_Funcs.m_skipAlt[2] = mpvlib_SkipMacroblocks;
		g_mpvlib_Funcs.m_outputAlt[1] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[2] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[3] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[4] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[11] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[12] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[13] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_outputAlt[14] = mpvlib_OutputIntraDcMb;
		g_mpvlib_Funcs.m_skip[3] = MpvDecoder_RedoSkippedMacroblocks;
		g_mpvlib_Funcs.m_fn1578[3] = MpvDecoder_BackwardMacroblock;
		g_mpvlib_Funcs.m_fn1580[3] = MpvDecoder_BidirectionalMacroblock;
		g_mpvlib_Funcs.m_skipAlt[3] = mpvlib_RedoMacroblocks;
		g_mpvlib_Funcs.m_fn157CAlt[2] = mpvlib_OutputForwardDcMb;
		g_mpvlib_Funcs.m_fn157CAlt[3] = mpvlib_OutputForwardDcMb;
		g_mpvlib_Funcs.m_fn1578Alt[3] = mpvlib_OutputBackwardDcMb;
		g_mpvlib_Funcs.m_fn1580Alt[3] = mpvlib_OutputBiDcMb;
	}

	void MPV_SetUserBuffer(MpvDecoder* dec, int index, SJ stream, MpvUserDataFn callback, unsigned int context)
	{
		MpvUserData* const entry = &dec->m_userData[index];
		entry->m_stream = stream;
		entry->m_callback = callback;
		entry->m_context = context;
	}

	void MPV_SetPicUsrBuffer(MpvDecoder* dec, void* buffer, int size)
	{
		dec->m_picUserBuffer = buffer;
		dec->m_picUserBufferSize = size;
		dec->m_picUserSize = 0;
	}
}  // extern "C"

void MPV_GetPicUsr(const MpvDecoder* dec, void** usr, int* size)
{
	if (usr != 0)
	{
		*usr = dec->m_picUserBuffer;
	}
	if (size != 0)
	{
		*size = dec->m_picUserSize;
	}
}

// the delimiter at the read position of the lane-1 chunk (0 when fewer than four bytes are left)
unsigned int mpvhdec_GetCurDelim(SJ sj, SJCK* chunk)
{
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
	sj->vtbl->UngetChunk(sj, 1, chunk);
	if (chunk->len < 4)
	{
		return 0;
	}
	return MPV_CheckDelim(chunk->data);
}

// the stream's codec, found once (+0x15FC): 2 when the header after the first sequence end is an
// MPEG-2 one (delimiter flag 0x10), 1 for any other header
int mpvhdec_GetCodec(MpvDecoder* dec, SJCK* chunk)
{
	int codec = dec->m_codec;
	if (codec == 0)
	{
		const unsigned char* found = MPV_SearchDelim(chunk->data, chunk->len, 0x40);
		if (found != 0)
		{
			found = MPV_SearchDelim(found + 4, (chunk->data - (found + 4)) + chunk->len, -1);
			if (found != 0)
			{
				const unsigned int delim = MPV_CheckDelim(found);
				if ((delim & 0x10) != 0)
				{
					dec->m_codec = 2;
					return dec->m_codec;
				}
				if (delim != 0)
				{
					dec->m_codec = 1;
				}
			}
		}
		codec = dec->m_codec;
	}
	return codec;
}

// the scan order of the decoder's mode (+0x143C; mode 0 takes the second table)
void mpvhdec_InitZigzag(MpvDecoder* dec)
{
	int mode = dec->m_cond.m_mode;
	if (mode == 0)
	{
		mode = 1;
	}
	dec->m_zigzag = g_mpvhdec_ZigzagTables[mode];
}

// the default intra quantiser matrix of the mode (+0xC00) and the flat non-intra one (+0xC40)
void mpvhdec_InitIqm(MpvDecoder* dec)
{
	int mode = dec->m_cond.m_mode;
	if (mode == 0)
	{
		mode = 1;
	}
	UTY_MemcpyDword(dec->m_intraMatrix, g_mpvhdec_IntraMatrices[mode], 0x10);
}

void mpvhdec_InitNqm(MpvDecoder* dec)
{
	UTY_MemsetDword(dec->m_nonIntraMatrix, 0x10101010, 0x10);
}

// the group of pictures header: the time code (drop flag, hours, minutes, a marker, seconds,
// pictures: 25 bits), closed GOP and broken link
int mpvhdec_DecGscSj(MpvDecoder* dec, SJ sj)
{
	dec->m_level = 2;
	++dec->m_picAtr.m_gopCount;
	SJCK* const chunk = &dec->m_chunk;
	dec->m_referenceCount = 0;
	dec->m_withinReference = 0;
	dec->m_picAtr.m_pictureNumber = 0;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
	const unsigned char* const aligned = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & 0xFFFFFFFC);
	int bit = static_cast<int>(chunk->data - aligned) * 8;
	const unsigned char* p = aligned + 4;
	unsigned int cur;
	MPV_READ32(cur, p);
	if (bit != 0)
	{
		cur <<= bit;
	}
	unsigned int next;
	MPV_READ32(next, p);
	unsigned int code;
	MPV_GETBITS(25, code);
	dec->m_picAtr.m_pictures = code & 0x3F;
	code >>= 6;
	dec->m_picAtr.m_seconds = code & 0x3F;
	code >>= 7;    // and the marker
	dec->m_picAtr.m_minutes = code & 0x3F;
	code >>= 6;
	dec->m_picAtr.m_dropFrame = code >> 5;
	dec->m_picAtr.m_hours = code & 0x1F;
	unsigned int flag;
	MPV_GETBIT(flag);
	dec->m_closedGop = flag;
	MPV_GETBIT(flag);
	dec->m_brokenLink = flag;
	SJCK rest;
	SJ_SplitChunk(chunk, static_cast<int>(p + (((bit + 7) >> 3) - reinterpret_cast<int>(chunk->data)) - 8 - reinterpret_cast<const unsigned char*>(0)), chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	return 0;
}

// the picture header: the temporal reference (10 bits), the picture type (3), the VBV delay
// (16); the picture counters (+0x16AC per I or P picture, +0x16B0 within, +0x14C4 both); for P
// and B pictures the forward vector (full pel, the f code: its size and range), for B also the
// backward one; the type's tables (by MPEG-1 or not, +0x1428, and the decoder's set, +0x1438);
// and the extra information skipped (-3 when it runs past the chunk)
int mpvhdec_DecPscSj(MpvDecoder* dec, SJ sj)
{
	SJCK* const chunk = &dec->m_chunk;
	dec->m_level = 3;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
	const unsigned char* const aligned = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & 0xFFFFFFFC);
	int bit = static_cast<int>(chunk->data - aligned) * 8;
	const unsigned char* p = aligned + 4;
	unsigned int cur;
	MPV_READ32(cur, p);
	if (bit != 0)
	{
		cur <<= bit;
	}
	unsigned int next;
	MPV_READ32(next, p);
	unsigned int value;
	MPV_GETBITS(10, value);
	dec->m_picAtr.m_temporalReference = value;
	MPV_GETBITS(3, value);
	dec->m_picAtr.m_pictureType = value;
	MPV_GETBITS(16, value);
	dec->m_vbvDelay = value;
	const int type = dec->m_picAtr.m_pictureType;
	if (type == 1 || type == 2)
	{
		++dec->m_referenceCount;
		dec->m_withinReference = 0;
		dec->m_picAtr.m_pictureNumber = dec->m_referenceCount << 0x10;
	}
	else
	{
		++dec->m_withinReference;
		dec->m_picAtr.m_pictureNumber = static_cast<unsigned int>((dec->m_referenceCount << 0x10) - 0x10000) | dec->m_withinReference;
	}
	if (type == 2 || type == 3)
	{
		MPV_GETBIT(value);
		dec->m_forward.m_fullPel = value;
		MPV_GETBITS(3, value);
		const int size = static_cast<int>(value) - 1;
		dec->m_forward.m_shift = 0x1B - size;
		dec->m_forward.m_size = size;
		dec->m_forward.m_range = 1 << size;
		if (type == 3)
		{
			MPV_GETBIT(value);
			dec->m_backward.m_fullPel = value;
			MPV_GETBITS(3, value);
			const int back = static_cast<int>(value) - 1;
			dec->m_backward.m_shift = 0x1B - back;
			dec->m_backward.m_size = back;
			dec->m_backward.m_range = 1 << back;
		}
	}
	dec->m_decodeSlice = g_mpvhdec_PicTypeCodes[type];
	const unsigned int mpeg = dec->m_cond.m_cond6 != 3 ? 1u : 0u;
	const int index = type + mpeg * 5;
	const int row = type + (mpeg + dec->m_cond.m_cond4 * 2) * 5;
	if (dec->m_cond.m_cond10 == 0)
	{
		dec->m_skipMacroblocks = g_mpvlib_Funcs.m_skip[index];
		dec->m_outputMacroblock = g_mpvlib_Funcs.m_output[row];
		dec->m_predictMacroblock[kMpvPredictBackward] = g_mpvlib_Funcs.m_fn1578[index];
		dec->m_predictMacroblock[kMpvPredictForward] = g_mpvlib_Funcs.m_fn157C[index];
		dec->m_predictMacroblock[kMpvPredictBoth] = g_mpvlib_Funcs.m_fn1580[index];
	}
	else
	{
		dec->m_skipMacroblocks = g_mpvlib_Funcs.m_skipAlt[index];
		dec->m_outputMacroblock = g_mpvlib_Funcs.m_outputAlt[row];
		dec->m_predictMacroblock[kMpvPredictBackward] = g_mpvlib_Funcs.m_fn1578Alt[index];
		dec->m_predictMacroblock[kMpvPredictForward] = g_mpvlib_Funcs.m_fn157CAlt[index];
		dec->m_predictMacroblock[kMpvPredictBoth] = g_mpvlib_Funcs.m_fn1580Alt[index];
	}
	dec->m_predictMacroblock[kMpvPredictCurrent] = dec->m_predictMacroblock[kMpvPredictForward];
	while (static_cast<int>(cur) < 0)
	{
		MPV_SKIPBITS(9);
		if (dec->m_chunk.len <= static_cast<int>(p + ((bit >> 3) - reinterpret_cast<int>(chunk->data)) - 8 - reinterpret_cast<const unsigned char*>(0)))
		{
			return -3;
		}
	}
	MPV_SKIPBITS(1);
	SJCK rest;
	SJ_SplitChunk(chunk, static_cast<int>(p + (((bit + 7) >> 3) - reinterpret_cast<int>(chunk->data)) - 8 - reinterpret_cast<const unsigned char*>(0)), chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	return 0;
}

// the sequence's user data: "IDCPREC" sets the DC precision (+0x1638, 3 when set), "STCCODE"
// the three timing values (+0x1600 .. +0x1608); codes 8 and 9 give -1
int mpvhdec_DecSeqUdsc(MpvDecoder* dec, const char* data, int len)
{
	const char* const text = data + 4;
	int result = 0;
	int i = 0;
	if (0 < len - 4)
	{
		do
		{
			const char* const at = text + i;
			if (strncmp(at, "IDCPREC", 7) == 0)
			{
				dec->m_dcPrecision = atoi(at + 0x10) != 0 ? 3u : 0u;
			}
			if (strncmp(at, "STCCODE", 7) == 0)
			{
				dec->m_timing0 = atoi(at + 0x10);
				dec->m_timing1 = atoi(at + 0x18);
				dec->m_timing2 = atoi(at + 0x20);
			}
			if (MPV_CheckDelim(reinterpret_cast<const unsigned char*>(at)) != 0)
			{
				break;
			}
			++i;
		} while (i < len - 4);
	}
	if (dec->m_timing0 == 8)
	{
		result = -1;
	}
	return dec->m_timing0 != 9 ? result : -1;
}

// the next delimiter (a start code) of lane 1: the bytes before it move to lane 0 (keeping the
// last three while none is found); 0 when the stream runs out
unsigned int MPV_GoNextDelimSj(SJ sj)
{
	SJCK chunk;
	SJCK rest;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, &chunk);
	const unsigned char* found;
	for (;;)
	{
		if (chunk.len < 4)
		{
			sj->vtbl->UngetChunk(sj, 1, &chunk);
			return 0;
		}
		found = MPV_SearchDelim(chunk.data, chunk.len, -1);
		if (found != 0)
		{
			break;
		}
		SJ_SplitChunk(&chunk, chunk.len - 3, &chunk, &rest);
		sj->vtbl->PutChunk(sj, 0, &chunk);
		sj->vtbl->UngetChunk(sj, 1, &rest);
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, &chunk);
	}
	const unsigned int delim = MPV_CheckDelim(found);
	SJ_SplitChunk(&chunk, static_cast<int>(found - chunk.data), &chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, &chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	return delim;
}

// the same, also giving the start code's value (its fourth byte | 0x100; 0 at the end)
unsigned int MPV_GoGetNextDelimSj(SJ sj, unsigned int* code)
{
	SJCK chunk;
	SJCK rest;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, &chunk);
	const unsigned char* found;
	for (;;)
	{
		if (chunk.len < 4)
		{
			sj->vtbl->UngetChunk(sj, 1, &chunk);
			*code = 0;
			return 0;
		}
		found = MPV_SearchDelim(chunk.data, chunk.len, -1);
		if (found != 0)
		{
			break;
		}
		SJ_SplitChunk(&chunk, chunk.len - 3, &chunk, &rest);
		sj->vtbl->PutChunk(sj, 0, &chunk);
		sj->vtbl->UngetChunk(sj, 1, &rest);
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, &chunk);
	}
	*code = found[3] | 0x100;
	const unsigned int delim = MPV_CheckDelim(found);
	SJ_SplitChunk(&chunk, static_cast<int>(found - chunk.data), &chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, &chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	return delim;
}

// moves up to the given bytes of a lane to the other lane, giving how many moved
int MPV_MoveChunk(SJ sj, int lane, int bytes)
{
	SJCK chunk;
	sj->vtbl->GetChunk(sj, lane, bytes, &chunk);
	sj->vtbl->PutChunk(sj, lane == 0, &chunk);
	return chunk.len;
}

int MPV_MoveChunk2(SJ sj, int lane, int bytes)
{
	int moved = MPV_MoveChunk(sj, lane, bytes);
	if (moved < bytes)
	{
		moved = MPV_MoveChunk(sj, lane, bytes - moved) + moved;
	}
	return moved;
}

// the sequence header: picture size (12 + 12 bits), aspect and frame rate codes (4 + 4), bit
// rate (18), a marker, the VBV size (10), the constrained flag and the optional intra and
// non-intra quantiser matrices (64 bytes each in scan order; else the defaults); then the size in
// macroblocks and the copies of the stream's parameters, and the header is split off the chunk
int mpvhdec_DecShcSj(MpvDecoder* dec, SJ sj)
{
	dec->m_level = 1;
	dec->m_timing0 = 0;
	dec->m_dcPrecision = 0;
	mpvhdec_InitZigzag(dec);
	++dec->m_picAtr.m_sequenceCount;
	SJCK* const chunk = &dec->m_chunk;
	dec->m_referenceCount = 0;
	dec->m_withinReference = 0;
	dec->m_picAtr.m_pictureNumber = 0;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
	const unsigned char* const aligned = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & 0xFFFFFFFC);
	int bit = static_cast<int>(chunk->data - aligned) * 8;
	const unsigned char* p = aligned + 4;
	unsigned int cur;
	MPV_READ32(cur, p);
	if (bit != 0)
	{
		cur <<= bit;
	}
	unsigned int next;
	MPV_READ32(next, p);
	unsigned int value;
	MPV_GETBITS(12, value);
	dec->m_picAtr.m_width = value;
	MPV_GETBITS(12, value);
	dec->m_picAtr.m_height = value;
	MPV_GETBITS(4, value);
	dec->m_aspectRatio = value;
	MPV_GETBITS(4, value);
	dec->m_picAtr.m_bitRate = value;
	MPV_GETBITS(18, value);
	dec->m_frameRateCode = value;
	MPV_SKIPBITS(1);    // marker
	MPV_GETBITS(10, value);
	dec->m_bitRate = value;
	MPV_GETBIT(value);
	dec->m_vbvSize = value;
	unsigned int load;
	MPV_GETBIT(load);
	if (load != 0)
	{
		for (int i = 0; i < 0x40; ++i)
		{
			MPV_GETBITS(8, value);
			dec->m_intraMatrix[dec->m_zigzag[i]] = static_cast<unsigned char>(value);
		}
	}
	else
	{
		mpvhdec_InitIqm(dec);
	}
	MPV_GETBIT(load);
	if (load != 0)
	{
		for (int i = 0; i < 0x40; ++i)
		{
			MPV_GETBITS(8, value);
			dec->m_nonIntraMatrix[dec->m_zigzag[i]] = static_cast<unsigned char>(value);
		}
	}
	else
	{
		mpvhdec_InitNqm(dec);
	}
	const int rows = (dec->m_picAtr.m_height + 0xF) >> 4;
	dec->m_picAtr.m_macroblockRows = rows;
	const int columns = (dec->m_picAtr.m_width + 0xF) >> 4;
	dec->m_picAtr.m_macroblockColumns = columns;
	dec->m_lastMacroblock = rows * columns - 1;
	dec->m_picAtr.m_frameRateCode = dec->m_frameRateCode;
	dec->m_picAtr.m_bitRate2 = dec->m_bitRate;
	dec->m_picAtr.m_aspectRatio = dec->m_aspectRatio;
	dec->m_picAtr.m_vbvSize = dec->m_vbvSize;
	SJCK rest;
	SJ_SplitChunk(chunk, static_cast<int>(p + (((bit + 7) >> 3) - reinterpret_cast<int>(chunk->data)) - 8 - reinterpret_cast<const unsigned char*>(0)), chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	return 0;
}

// a sequence end: the four bytes are split off and passed on, then the next delimiter is found
int mpvhdec_DecEscSj(MpvDecoder* dec, SJ sj)
{
	SJCK* const chunk = &dec->m_chunk;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
	const unsigned int aligned = reinterpret_cast<unsigned int>(chunk->data) & 0xFFFFFFFC;
	SJCK rest;
	SJ_SplitChunk(chunk, ((static_cast<int>((reinterpret_cast<unsigned int>(chunk->data) - aligned) * 8 + 7) >> 3) - reinterpret_cast<int>(chunk->data)) + aligned + 4, chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	MPV_GoNextDelimSj(sj);
	return 0;
}

// user data of the current header level (+0x1658): its length up to the next delimiter (-1 when
// it runs to the end), the sequence's parsed, the bytes copied to the level's user stream
// (+0x165C by level, 12 bytes each) with its callback (+0x1660 / +0x1664), and a picture's kept
// (+0x168C, at most +0x1690 bytes, the size +0x1694)
int mpvhdec_AnalyUd(int len, MpvDecoder* dec, unsigned char* data)
{
	const int level = dec->m_level;
	int size = 4;
	const int end = len - 3;
	bool open = end == 4;
	int result = 0;
	int last = 0;
	if (4 < end)
	{
		do
		{
			if (MPV_CheckDelim(data + size) != 0)
			{
				break;
			}
			++size;
		} while (size < end);
		open = size == end;
	}
	if (open)
	{
		last = -1;
	}
	if (level == 1)
	{
		result = mpvhdec_DecSeqUdsc(dec, reinterpret_cast<const char*>(data), size);
	}
	SJ const user = dec->m_userData[level].m_stream;
	if (user != 0)
	{
		SJCK chunk;
		user->vtbl->GetChunk(user, 0, size, &chunk);
		memcpy(chunk.data, data, chunk.len);
		user->vtbl->PutChunk(user, 1, &chunk);
		if (chunk.len < size)
		{
			SJCK more;
			user->vtbl->GetChunk(user, 0, size - chunk.len, &more);
			memcpy(more.data, data + chunk.len, more.len);
			user->vtbl->PutChunk(user, 1, &more);
		}
		const MpvUserDataFn callback = dec->m_userData[level].m_callback;
		if (callback != 0)
		{
			callback(dec->m_userData[level].m_context, level);
		}
	}
	if (level == 3 && dec->m_picUserBuffer != 0)
	{
		if (dec->m_picUserBufferSize <= size)
		{
			size = dec->m_picUserBufferSize;
		}
		dec->m_picUserSize = size;
		memcpy(dec->m_picUserBuffer, data, size);
	}
	if (result == 0)
	{
		result = last;
	}
	return result;
}

// after an error: a pending error (+0x1624) counts (+0x1628, +0x14E8; +0x14EC unless the decoder
// gives up, +0x1414 clear) and the stream skips four bytes at a time to the next delimiter of the
// kinds asked for (0, or -2 / -3 when none is found)
int MPVHDEC_RecoverSj(MpvDecoder* dec, unsigned int mask, SJ sj)
{
	if (dec->m_errorPending != 0)
	{
		++dec->m_errorCount;
		dec->m_errorPending = 0;
		++dec->m_error.m_decoded;
		if (dec->m_cond.m_cond1 == 0)
		{
			return -2;
		}
		++dec->m_error.m_errors;
	}
	const int failed = -2 - (dec->m_cond.m_cond1 != 0 ? 1 : 0);
	unsigned int delim = MPV_GoNextDelimSj(sj);
	if (delim == 0)
	{
		return failed;
	}
	while ((mask & delim) == 0)
	{
		if (MPV_MoveChunk(sj, 1, 4) != 4)
		{
			return failed;
		}
		delim = MPV_GoNextDelimSj(sj);
		if (delim == 0)
		{
			return failed;
		}
	}
	return 0;
}

// user data: analysed, split off past its start code and the next delimiter found
unsigned int mpvhdec_DecUdscSj(MpvDecoder* dec, SJ sj)
{
	SJCK* const chunk = &dec->m_chunk;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
	const unsigned int at = reinterpret_cast<unsigned int>(chunk->data);
	const unsigned int result = static_cast<unsigned int>(mpvhdec_AnalyUd(chunk->len, dec, chunk->data));
	SJCK rest;
	SJ_SplitChunk(chunk, (at & 0xFFFFFFFC) + 4 + ((static_cast<int>((at - (at & 0xFFFFFFFC)) * 8 + 7) >> 3) - reinterpret_cast<int>(chunk->data)), chunk, &rest);
	sj->vtbl->PutChunk(sj, 0, chunk);
	sj->vtbl->UngetChunk(sj, 1, &rest);
	MPV_GoNextDelimSj(sj);
	return result;
}

// the headers up to the next picture's data: MPEG-2 streams go to their own decoder; else each
// delimiter is decoded (picture 4, GOP 8, sequence end 0x10, user data 0x20, sequence 0x40) until
// a slice (flags 3) or the end
int MPV_DecodePicAtrSj(MpvDecoder* dec, SJ sj)
{
	if (MPVLIB_CheckHn(dec) != 0)
	{
		return MPVERR_SetCode(0, static_cast<int>(0xFF03020C));
	}
	dec->m_picUserSize = 0;
	SJCK chunk;
	sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, &chunk);
	sj->vtbl->UngetChunk(sj, 1, &chunk);
	SJCK copy = chunk;
	if (mpvhdec_GetCodec(dec, &copy) == 2)
	{
		return MPVM2V_DecodePicAtr(dec, sj);
	}
	int error = MPVHDEC_RecoverSj(dec, 0xFFFFFFFF, sj);
	for (;;)
	{
		if (error != 0)
		{
			return MPVERR_SetCode(dec, error);
		}
		const unsigned int delim = mpvhdec_GetCurDelim(sj, &chunk);
		if (delim == 0 || (delim & 3) != 0)
		{
			break;
		}
		if (static_cast<signed char>(delim) < 0)
		{
			return -2;
		}
		switch (delim)
		{
		case 4:
			mpvhdec_DecPscSj(dec, sj);
			break;
		case 8:
			mpvhdec_DecGscSj(dec, sj);
			break;
		case 0x10:
			mpvhdec_DecEscSj(dec, sj);
			break;
		case 0x20:
			mpvhdec_DecUdscSj(dec, sj);
			break;
		case 0x40:
			mpvhdec_DecShcSj(dec, sj);
			break;
		}
		error = MPVHDEC_RecoverSj(dec, 0xFFFFFFFF, sj);
	}
	return 0;
}

// the next start code's picture attributes from the data given; the bytes read
int MPV_DecodePicAtr(MpvDecoder* dec, const SJCK* data, int* used)
{
	SJ const sj = SJMEM_Create(data->data, data->len);
	if (sj == 0)
	{
		return -1;
	}
	const int result = MPV_DecodePicAtrSj(dec, sj);
	*used = data->len - sj->vtbl->GetNumData(sj, 1);
	sj->vtbl->Destroy(sj);
	return result;
}
