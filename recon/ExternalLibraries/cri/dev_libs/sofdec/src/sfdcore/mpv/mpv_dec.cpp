// CRI MPV: the decoder core's version check and the macroblock decoders of a slice (D, I, B and P
// pictures) with their motion vector components.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"

extern "C"
{
	// the decoder core's version and work size checked
	int MPVDEC_CheckVersion(const char* version, int size, int align)
	{
		const char* expected = "2.062";
		bool same = true;
		for (int i = 6; i != 0; --i)
		{
			same = *expected == *version;
			++expected;
			++version;
			if (!same)
			{
				break;
			}
		}
		if (same && size == 0x16C0)
		{
			return align != 0x80 ? -1 : 0;
		}
		return -1;
	}
}  // extern "C"

// the next big-endian word, a byte at a time (the first byte sign-extended), the pointer walked past it
#define MPV_READ32(dst, q)                \
    dst = static_cast<signed char>(*(q)++); \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;

// The slice decoder for intra pictures (in the decoder table 0x00A5D2EC): reads macroblocks from
// the stream's chunk until the next start code (23 zero bits), an invalid address increment, the
// picture's last macroblock or an abort.
//
// The bit reader: `current` holds the next bits from its top, `next` the following word, `used`
// how many bits of `next`'s predecessor are consumed (0 .. 31), `data` the word after `next`
// (words are big-endian). The macroblock decoders read and advance the same state at +0x1280.
// Each macroblock: its address increment (macroblock_address_increment through the long or the
// short table: stuffing repeats, an escape adds 33), its position (+0x15D8 address, +0x15DC row,
// +0x15E0 column, +0x15E8 the increment entry's type bits), the macroblock decoder (+0x1568) and
// its output (+0x1570), the progress callback every +0x1450 macroblocks (+0x1454 with +0x1458),
// then one bit: another macroblock follows. With 0x800 bytes or less of the chunk left, the
// decoded part goes back to the stream and a new chunk is taken.

namespace
{
	const int kChunkReserve = 0x800;
	const int kIncrementStuffing = 0x22;
	const int kIncrementEscape = 0x23;
	const int kIncrementNone = 0x24;

	// what a macroblock's type bits say it carries
	const unsigned int kMbIntra = 0x1;
	const unsigned int kMbPattern = 0x2;
	const unsigned int kMbMotionBackward = 0x4;
	const unsigned int kMbMotionForward = 0x8;
	const unsigned int kMbQuant = 0x10;
	const unsigned int kMbTypeKnown = 0x20;
}

extern "C"
{
	void mpvsl_DecodeDPictureMacroblocks(MpvDecoder* dec, SJ sj)
	{
		SJCK* const chunk = &dec->m_chunk;
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
		MpvBits bits;
		{
			const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
			const int skipped = static_cast<int>(chunk->data - word) * 8;
			bits.data = word;
			unsigned int first;
			MPV_READ32(first, bits.data);
			first <<= skipped;
			MPV_READ32(bits.next, bits.data);
			bits.used = skipped + dec->m_chunkBitOffset;
			if (bits.used < 32)
			{
				bits.current = first << dec->m_chunkBitOffset;
			}
			else
			{
				bits.used -= 32;
				bits.current = bits.next << bits.used;
				MPV_READ32(bits.next, bits.data);
			}
		}
		for (;;)
		{
			// a start code (23 zero bits) ends the slice
			if ((bits.used > 9 ? bits.current >> 9 | bits.next >> (41 - bits.used) : bits.current >> 9) == 0)
			{
				break;
			}
			const int previous = dec->m_address;
			unsigned int entry;
			int increment;
			for (;;)
			{
				unsigned int code = bits.current >> 20;
				if (bits.used > 20)
				{
					code |= bits.next >> (52 - bits.used);
				}
				const unsigned short* table = g_mpvvlc_Pointers.mbAddrInc;
				unsigned int index = code;
				if ((code & 0xFFFFFF00) != 0)
				{
					index = code >> 6;
					table = g_mpvvlc_Pointers.mbAddrIncShort;
				}
				entry = static_cast<unsigned int>(static_cast<short>(table[index]));
				bits.used += (entry & 0xF);
				if (bits.used < 32)
				{
					bits.current <<= (entry & 0xF);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
				increment = static_cast<unsigned char>(entry >> 2) >> 2;
				if (increment == kIncrementStuffing)
				{
					continue;
				}
				if (increment != kIncrementEscape)
				{
					break;
				}
				dec->m_address += 33;
			}
			if (increment == kIncrementNone)
			{
				break;
			}
			dec->m_address += increment;
			dec->m_macroblockType = entry >> 10;
			if (dec->m_address > dec->m_lastMacroblock)
			{
				break;
			}
			const int delta = dec->m_address - previous;
			dec->m_column += delta;
			while (dec->m_column >= dec->m_picAtr.m_macroblockColumns)
			{
				dec->m_column -= dec->m_picAtr.m_macroblockColumns;
				++dec->m_row;
			}
			if (delta == -2)
			{
				break;
			}

			// the macroblock itself, through the shared reader
			MpvBits& shared = dec->m_bits;
			shared = bits;
			dec->m_decodeMacroblock(dec);
			dec->m_outputMacroblock(dec);
			if (dec->m_aborted != 0)
			{
				break;
			}
			if (--dec->m_progressCountdown < 1)
			{
				dec->m_progressCountdown = dec->m_progressInterval;
				dec->m_progressCallback(dec->m_progressArgument);
			}

			// one bit: another macroblock follows
			bits = shared;
			const unsigned int more = static_cast<int>(bits.current) < 0 ? 1u : 0u;
			if (bits.used == 31)
			{
				bits.used = 0;
				bits.current = bits.next;
				MPV_READ32(bits.next, bits.data);
			}
			else
			{
				++bits.used;
				bits.current <<= 1;
			}
			if (more == 0)
			{
				break;
			}

			// the chunk running out: the decoded part goes back, a new chunk continues
			const int bitOffset = bits.used & 7;
			if (dec->m_chunk.len - (static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8) <= kChunkReserve)
			{
				{
					SJCK rest;
					SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8, chunk, &rest);
					sj->vtbl->PutChunk(sj, 0, chunk);
					sj->vtbl->UngetChunk(sj, 1, &rest);
				}
				sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
				{
					const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
					const int skipped = static_cast<int>(chunk->data - word) * 8;
					bits.data = word;
					unsigned int first;
					MPV_READ32(first, bits.data);
					first <<= skipped;
					MPV_READ32(bits.next, bits.data);
					bits.used = skipped + bitOffset;
					if (bits.used < 32)
					{
						bits.current = first << bitOffset;
					}
					else
					{
						bits.used -= 32;
						bits.current = bits.next << bits.used;
						MPV_READ32(bits.next, bits.data);
					}
				}
			}
		}
		{
			SJCK rest;
			SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used + 7) >> 3) - chunk->data) - 8, chunk, &rest);
			sj->vtbl->PutChunk(sj, 0, chunk);
			sj->vtbl->UngetChunk(sj, 1, &rest);
		}
		MPV_GoNextDelimSj(sj);
	}

	// The macroblocks of a slice of an I picture: each may change the quantiser, then decodes and
	// outputs by itself.
	void mpvsl_DecodeIPictureMacroblocks(MpvDecoder* dec, SJ sj)
	{
		SJCK* const chunk = &dec->m_chunk;
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
		MpvBits bits;
		{
			const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
			const int skipped = static_cast<int>(chunk->data - word) * 8;
			bits.data = word;
			unsigned int first;
			MPV_READ32(first, bits.data);
			first <<= skipped;
			MPV_READ32(bits.next, bits.data);
			bits.used = skipped + dec->m_chunkBitOffset;
			if (bits.used < 32)
			{
				bits.current = first << dec->m_chunkBitOffset;
			}
			else
			{
				bits.used -= 32;
				bits.current = bits.next << bits.used;
				MPV_READ32(bits.next, bits.data);
			}
		}
		for (;;)
		{
			// a start code (23 zero bits) ends the slice
			if ((bits.used > 9 ? bits.current >> 9 | bits.next >> (41 - bits.used) : bits.current >> 9) == 0)
			{
				break;
			}
			const int previous = dec->m_address;
			unsigned int entry;
			int increment;
			for (;;)
			{
				unsigned int code = bits.current >> 20;
				if (bits.used > 20)
				{
					code |= bits.next >> (52 - bits.used);
				}
				const unsigned short* table = g_mpvvlc_Pointers.mbAddrInc;
				unsigned int index = code;
				if ((code & 0xFFFFFF00) != 0)
				{
					index = code >> 6;
					table = g_mpvvlc_Pointers.mbAddrIncShort;
				}
				entry = static_cast<unsigned int>(static_cast<short>(table[index]));
				bits.used += (entry & 0xF);
				if (bits.used < 32)
				{
					bits.current <<= (entry & 0xF);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
				increment = static_cast<unsigned char>(entry >> 2) >> 2;
				if (increment == kIncrementStuffing)
				{
					continue;
				}
				if (increment != kIncrementEscape)
				{
					break;
				}
				dec->m_address += 33;
			}
			if (increment == kIncrementNone)
			{
				break;
			}
			dec->m_address += increment;
			dec->m_macroblockType = entry >> 10;
			if (dec->m_address > dec->m_lastMacroblock)
			{
				break;
			}
			const int delta = dec->m_address - previous;
			dec->m_column += delta;
			while (dec->m_column >= dec->m_picAtr.m_macroblockColumns)
			{
				dec->m_column -= dec->m_picAtr.m_macroblockColumns;
				++dec->m_row;
			}
			if (delta == -2)
			{
				break;
			}
			if ((dec->m_macroblockType & kMbQuant) != 0)
			{
				if (bits.used < 27)
				{
					bits.used += 5;
					dec->m_quantiserScale = bits.current >> 27;
					bits.current <<= 5;
				}
				else
				{
					bits.used -= 27;
					if (bits.used == 0)
					{
						dec->m_quantiserScale = bits.current >> 27;
						bits.current = bits.next;
					}
					else
					{
						dec->m_quantiserScale = (bits.next >> (5 - bits.used) | bits.current) >> 27;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}

			// the macroblock itself, through the shared reader
			MpvBits& shared = dec->m_bits;
			shared = bits;
			dec->m_decodePictureEnd(dec);
			dec->m_decodeMacroblock(dec);
			dec->m_outputMacroblock(dec);
			if (dec->m_aborted != 0 || dec->m_errorPending != 0)
			{
				break;
			}
			if (--dec->m_progressCountdown < 1)
			{
				dec->m_progressCountdown = dec->m_progressInterval;
				dec->m_progressCallback(dec->m_progressArgument);
			}
			bits = shared;

			// the chunk running out: the decoded part goes back, a new chunk continues
			const int bitOffset = bits.used & 7;
			if (dec->m_chunk.len - (static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8) <= kChunkReserve)
			{
				{
					SJCK rest;
					SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8, chunk, &rest);
					sj->vtbl->PutChunk(sj, 0, chunk);
					sj->vtbl->UngetChunk(sj, 1, &rest);
				}
				sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
				{
					const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
					const int skipped = static_cast<int>(chunk->data - word) * 8;
					bits.data = word;
					unsigned int first;
					MPV_READ32(first, bits.data);
					first <<= skipped;
					MPV_READ32(bits.next, bits.data);
					bits.used = skipped + bitOffset;
					if (bits.used < 32)
					{
						bits.current = first << bitOffset;
					}
					else
					{
						bits.used -= 32;
						bits.current = bits.next << bits.used;
						MPV_READ32(bits.next, bits.data);
					}
				}
			}
		}
		{
			SJCK rest;
			SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used + 7) >> 3) - chunk->data) - 8, chunk, &rest);
			sj->vtbl->PutChunk(sj, 0, chunk);
			sj->vtbl->UngetChunk(sj, 1, &rest);
		}
		MPV_GoNextDelimSj(sj);
	}
}  // extern "C"

// the motion vector predictions and vectors cleared (a slice start, an intra macroblock)
void MPVDEC_ResetMv(MpvVector* vector)
{
	vector->m_predictX = 0;
	vector->m_predictY = 0;
	vector->m_vectorX = 0;
	vector->m_vectorY = 0;
}

// the intra DC predictors back to their reset value (128 << 3)
void MpvDecoder_ResetDcPredictors(MpvDecoder* dec)
{
	dec->m_dcPredictors[1] = 0x400;
	dec->m_dcPredictors[2] = 0x400;
	dec->m_dcPredictors[0] = 0x400;
}

// One component of a motion vector from the shared bit reader: motion_code, then the residual of
// the vector's f code bits. The sum with the prediction wraps at the vector's range and becomes the
// new prediction; a full pel vector doubles what is given out. A bad code gives -1 (and nothing out).
namespace
{
	const unsigned int kMotionCodeShortMask = 0xFFFFFF80;
	const int kMotionCodeBad = 0x7F;
}

int mpvmc_DecodeMotionComponent(MpvDecoder* dec, const MpvVector* vector, int* out, int* prediction)
{
	const unsigned char* data = dec->m_bits.data;
	unsigned int next = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int result = 0;

	unsigned int index = current >> 21;
	if (used > 21)
	{
		index |= next >> (53 - used);
	}
	const unsigned short* table = g_mpvvlc_Pointers.motionCode;
	if ((index & kMotionCodeShortMask) != 0)
	{
		index >>= 6;
		table = g_mpvvlc_Pointers.motionCodeShort;
	}
	const short entry = static_cast<short>(table[index]);
	int motion = static_cast<signed char>(entry);
	if (motion == kMotionCodeBad)
	{
		result = -1;
	}
	else
	{
		const int length = static_cast<unsigned short>(entry) >> 8;
		used += length;
		if (used < 32)
		{
			current <<= length;
		}
		else
		{
			used -= 32;
			current = next << used;
			next = static_cast<signed char>(*data++);
			next = next << 8 | *data++;
			next = next << 8 | *data++;
			next = next << 8 | *data++;
		}
		if (motion == 0)
		{
			*out = *prediction;
		}
		else
		{
			const int size = vector->m_size;
			if (size != 0)
			{
				unsigned int residual;
				if (used < 32 - size)
				{
					used += size;
					residual = current >> (32 - size);
					current <<= vector->m_size;
				}
				else
				{
					used += size - 32;
					if (used == 0)
					{
						residual = current >> (32 - size);
						current = next;
					}
					else
					{
						residual = (next >> (size - used) | current) >> (32 - size);
						current = next << used;
					}
					next = static_cast<signed char>(*data++);
					next = next << 8 | *data++;
					next = next << 8 | *data++;
					next = next << 8 | *data++;
				}
				int delta = vector->m_range - residual - 1;
				motion <<= vector->m_size;
				if (motion > 0)
				{
					delta = -delta;
				}
				motion += delta;
			}
			const int value = ((*prediction + motion) << vector->m_shift) >> vector->m_shift;
			*out = value;
			*prediction = value;
		}
		if (vector->m_fullPel != 0)
		{
			*out <<= 1;
		}
	}
	dec->m_bits.current = current;
	dec->m_bits.used = used;
	dec->m_bits.next = next;
	dec->m_bits.data = data;
	return result;
}

extern "C"
{
	// The macroblocks of a slice of a B picture. A gap in the addresses inside the slice is a run of
	// skipped macroblocks (redone with the last prediction). Each macroblock may carry a forward and a
	// backward motion vector and a coded block pattern; an intra one decodes and outputs by itself
	// (the predictions restart), the others pick the prediction by their vectors.
	void mpvsl_DecodeBPictureMacroblocks(MpvDecoder* dec, SJ sj)
	{
		SJCK* const chunk = &dec->m_chunk;
		bool first = true;
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
		MpvBits bits;
		{
			const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
			const int skipped = static_cast<int>(chunk->data - word) * 8;
			bits.data = word;
			unsigned int first;
			MPV_READ32(first, bits.data);
			first <<= skipped;
			MPV_READ32(bits.next, bits.data);
			bits.used = skipped + dec->m_chunkBitOffset;
			if (bits.used < 32)
			{
				bits.current = first << dec->m_chunkBitOffset;
			}
			else
			{
				bits.used -= 32;
				bits.current = bits.next << bits.used;
				MPV_READ32(bits.next, bits.data);
			}
		}
		for (;;)
		{
			// a start code (23 zero bits) ends the slice
			if ((bits.used > 9 ? bits.current >> 9 | bits.next >> (41 - bits.used) : bits.current >> 9) == 0)
			{
				break;
			}
			const int previous = dec->m_address;
			unsigned int entry;
			int increment;
			for (;;)
			{
				unsigned int code = bits.current >> 21;
				if (bits.used > 21)
				{
					code |= bits.next >> (53 - bits.used);
				}
				const unsigned short* table = g_mpvvlc_Pointers.mbAddrIncC;
				unsigned int index = code;
				if ((code & 0xFFFFFF80) != 0)
				{
					index = code >> 6;
					table = g_mpvvlc_Pointers.mbAddrIncCShort;
				}
				entry = static_cast<unsigned int>(static_cast<short>(table[index]));
				bits.used += (entry & 0xF);
				if (bits.used < 32)
				{
					bits.current <<= (entry & 0xF);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
				increment = static_cast<unsigned char>(entry >> 2) >> 2;
				if (increment == kIncrementStuffing)
				{
					continue;
				}
				if (increment != kIncrementEscape)
				{
					break;
				}
				dec->m_address += 33;
			}
			if (increment == kIncrementNone)
			{
				break;
			}
			dec->m_address += increment;
			dec->m_macroblockType = entry >> 10;
			if (dec->m_address > dec->m_lastMacroblock)
			{
				break;
			}
			const int delta = dec->m_address - previous;
			dec->m_column += delta;
			while (dec->m_column >= dec->m_picAtr.m_macroblockColumns)
			{
				dec->m_column -= dec->m_picAtr.m_macroblockColumns;
				++dec->m_row;
			}
			if (delta == -2)
			{
				break;
			}
			if (!first && static_cast<unsigned int>(delta) > 1)
			{
				dec->m_skipMacroblocks(dec, delta);
				MpvDecoder_ResetDcPredictors(dec);
				mpvlib_EndRowRange(dec);
			}
			dec->m_decodePictureEnd(dec);

			if ((dec->m_macroblockType & kMbTypeKnown) == 0)
			{
				const unsigned int typeEntry = static_cast<unsigned int>(static_cast<short>(g_mpvvlc_Pointers.mbTypeB[(bits.used > 26 ? bits.current >> 26 | bits.next >> (58 - bits.used) : bits.current >> 26)]));
				dec->m_macroblockType = typeEntry >> 8;
				bits.used += static_cast<unsigned char>(typeEntry);
				if (bits.used < 32)
				{
					bits.current <<= static_cast<unsigned char>(typeEntry);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
			}
			if ((dec->m_macroblockType & kMbQuant) != 0)
			{
				if (bits.used < 27)
				{
					bits.used += 5;
					dec->m_quantiserScale = bits.current >> 27;
					bits.current <<= 5;
				}
				else
				{
					bits.used -= 27;
					if (bits.used == 0)
					{
						dec->m_quantiserScale = bits.current >> 27;
						bits.current = bits.next;
					}
					else
					{
						dec->m_quantiserScale = (bits.next >> (5 - bits.used) | bits.current) >> 27;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}

			MpvBits& shared = dec->m_bits;
			if ((dec->m_macroblockType & kMbMotionForward) != 0)
			{
				shared = bits;
				const int errorX = mpvmc_DecodeMotionComponent(dec, &dec->m_forward, &dec->m_forward.m_vectorX, &dec->m_forward.m_predictX);
				const int errorY = mpvmc_DecodeMotionComponent(dec, &dec->m_forward, &dec->m_forward.m_vectorY, &dec->m_forward.m_predictY);
				bits = shared;
				if ((errorX | errorY) != 0)
				{
					break;
				}
			}
			if ((dec->m_macroblockType & kMbMotionBackward) != 0)
			{
				shared = bits;
				const int errorX = mpvmc_DecodeMotionComponent(dec, &dec->m_backward, &dec->m_backward.m_vectorX, &dec->m_backward.m_predictX);
				const int errorY = mpvmc_DecodeMotionComponent(dec, &dec->m_backward, &dec->m_backward.m_vectorY, &dec->m_backward.m_predictY);
				bits = shared;
				if ((errorX | errorY) != 0)
				{
					break;
				}
			}

			const unsigned int type = dec->m_macroblockType;
			if ((type & kMbPattern) != 0)
			{
				const unsigned int patternEntry = static_cast<unsigned int>(static_cast<short>(g_mpvvlc_Pointers.codedBlockPattern[(bits.used > 23 ? bits.current >> 23 | bits.next >> (55 - bits.used) : bits.current >> 23)]));
				dec->m_codedBlockPattern = (patternEntry & 0xFFFFFFF0) << 16;
				bits.used += static_cast<unsigned char>(patternEntry);
				if (bits.used < 32)
				{
					bits.current <<= static_cast<unsigned char>(patternEntry);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
			}
			else
			{
				dec->m_codedBlockPattern = 0;
			}

			// the macroblock itself, through the shared reader
			shared = bits;
			if ((type & kMbIntra) != 0)
			{
				dec->m_decodeMacroblock(dec);
				dec->m_outputMacroblock(dec);
				MPVDEC_ResetMv(&dec->m_forward);
				MPVDEC_ResetMv(&dec->m_backward);
			}
			else
			{
				const MpvMacroblockFn predict = dec->m_predictMacroblock[(type >> 2) & 3];
				dec->m_predictMacroblock[kMpvPredictCurrent] = predict;
				if (dec->m_codedBlockPattern != 0)
				{
					dec->m_decodeMacroblock2(dec);
				}
				predict(dec);
				MpvDecoder_ResetDcPredictors(dec);
			}
			if (dec->m_aborted != 0 || dec->m_errorPending != 0)
			{
				break;
			}
			if (--dec->m_progressCountdown < 1)
			{
				dec->m_progressCountdown = dec->m_progressInterval;
				dec->m_progressCallback(dec->m_progressArgument);
			}
			bits = shared;

			// the chunk running out: the decoded part goes back, a new chunk continues
			const int bitOffset = bits.used & 7;
			if (dec->m_chunk.len - (static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8) <= kChunkReserve)
			{
				{
					SJCK rest;
					SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8, chunk, &rest);
					sj->vtbl->PutChunk(sj, 0, chunk);
					sj->vtbl->UngetChunk(sj, 1, &rest);
				}
				sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
				{
					const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
					const int skipped = static_cast<int>(chunk->data - word) * 8;
					bits.data = word;
					unsigned int first;
					MPV_READ32(first, bits.data);
					first <<= skipped;
					MPV_READ32(bits.next, bits.data);
					bits.used = skipped + bitOffset;
					if (bits.used < 32)
					{
						bits.current = first << bitOffset;
					}
					else
					{
						bits.used -= 32;
						bits.current = bits.next << bits.used;
						MPV_READ32(bits.next, bits.data);
					}
				}
			}
			first = false;
		}
		{
			SJCK rest;
			SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used + 7) >> 3) - chunk->data) - 8, chunk, &rest);
			sj->vtbl->PutChunk(sj, 0, chunk);
			sj->vtbl->UngetChunk(sj, 1, &rest);
		}
		MPV_GoNextDelimSj(sj);
	}

	// The macroblocks of a slice of a P picture. A gap in the addresses inside the slice is a run of
	// skipped macroblocks: predictions restart there. Each macroblock may change the quantiser, may
	// carry a forward motion vector (without one the prediction restarts) and a coded block pattern;
	// an intra one decodes and outputs by itself, the others add the coded blocks to the prediction.
	void mpvsl_DecodePredictedMacroblocks(MpvDecoder* dec, SJ sj)
	{
		SJCK* const chunk = &dec->m_chunk;
		bool first = true;
		sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
		MpvBits bits;
		{
			const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
			const int skipped = static_cast<int>(chunk->data - word) * 8;
			bits.data = word;
			unsigned int first;
			MPV_READ32(first, bits.data);
			first <<= skipped;
			MPV_READ32(bits.next, bits.data);
			bits.used = skipped + dec->m_chunkBitOffset;
			if (bits.used < 32)
			{
				bits.current = first << dec->m_chunkBitOffset;
			}
			else
			{
				bits.used -= 32;
				bits.current = bits.next << bits.used;
				MPV_READ32(bits.next, bits.data);
			}
		}
		for (;;)
		{
			// a start code (23 zero bits) ends the slice
			if ((bits.used > 9 ? bits.current >> 9 | bits.next >> (41 - bits.used) : bits.current >> 9) == 0)
			{
				break;
			}
			const int previous = dec->m_address;
			unsigned int entry;
			int increment;
			for (;;)
			{
				unsigned int code = bits.current >> 21;
				if (bits.used > 21)
				{
					code |= bits.next >> (53 - bits.used);
				}
				const unsigned short* table = g_mpvvlc_Pointers.mbAddrIncB;
				unsigned int index = code;
				if ((code & 0xFFFFFF80) != 0)
				{
					index = code >> 6;
					table = g_mpvvlc_Pointers.mbAddrIncBShort;
				}
				entry = static_cast<unsigned int>(static_cast<short>(table[index]));
				bits.used += (entry & 0xF);
				if (bits.used < 32)
				{
					bits.current <<= (entry & 0xF);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
				increment = static_cast<unsigned char>(entry >> 2) >> 2;
				if (increment == kIncrementStuffing)
				{
					continue;
				}
				if (increment != kIncrementEscape)
				{
					break;
				}
				dec->m_address += 33;
			}
			if (increment == kIncrementNone)
			{
				break;
			}
			dec->m_address += increment;
			dec->m_macroblockType = entry >> 10;
			if (dec->m_address > dec->m_lastMacroblock)
			{
				break;
			}
			const int delta = dec->m_address - previous;
			dec->m_column += delta;
			while (dec->m_column >= dec->m_picAtr.m_macroblockColumns)
			{
				dec->m_column -= dec->m_picAtr.m_macroblockColumns;
				++dec->m_row;
			}
			if (delta == -2)
			{
				break;
			}
			if (!first && static_cast<unsigned int>(delta) > 1)
			{
				dec->m_skipMacroblocks(dec, delta);
				MPVDEC_ResetMv(&dec->m_forward);
				MpvDecoder_ResetDcPredictors(dec);
				mpvlib_EndRowRange(dec);
			}
			dec->m_decodePictureEnd(dec);

			if ((dec->m_macroblockType & kMbTypeKnown) == 0)
			{
				const unsigned int typeEntry = static_cast<unsigned int>(static_cast<short>(g_mpvvlc_Pointers.mbTypeP[(bits.used > 27 ? bits.current >> 27 | bits.next >> (59 - bits.used) : bits.current >> 27)]));
				dec->m_macroblockType = typeEntry >> 8;
				bits.used += static_cast<unsigned char>(typeEntry);
				if (bits.used < 32)
				{
					bits.current <<= static_cast<unsigned char>(typeEntry);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
			}
			if ((dec->m_macroblockType & kMbQuant) != 0)
			{
				if (bits.used < 27)
				{
					bits.used += 5;
					dec->m_quantiserScale = bits.current >> 27;
					bits.current <<= 5;
				}
				else
				{
					bits.used -= 27;
					if (bits.used == 0)
					{
						dec->m_quantiserScale = bits.current >> 27;
						bits.current = bits.next;
					}
					else
					{
						dec->m_quantiserScale = (bits.next >> (5 - bits.used) | bits.current) >> 27;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}

			MpvBits& shared = dec->m_bits;
			if ((dec->m_macroblockType & kMbMotionForward) != 0)
			{
				shared = bits;
				const int errorX = mpvmc_DecodeMotionComponent(dec, &dec->m_forward, &dec->m_forward.m_vectorX, &dec->m_forward.m_predictX);
				const int errorY = mpvmc_DecodeMotionComponent(dec, &dec->m_forward, &dec->m_forward.m_vectorY, &dec->m_forward.m_predictY);
				bits = shared;
				if ((errorX | errorY) != 0)
				{
					break;
				}
			}
			else
			{
				MPVDEC_ResetMv(&dec->m_forward);
			}

			if ((dec->m_macroblockType & kMbPattern) != 0)
			{
				const unsigned int patternEntry = static_cast<unsigned int>(static_cast<short>(g_mpvvlc_Pointers.codedBlockPattern[(bits.used > 23 ? bits.current >> 23 | bits.next >> (55 - bits.used) : bits.current >> 23)]));
				dec->m_codedBlockPattern = (patternEntry & 0xFFFFFFF0) << 16;
				bits.used += static_cast<unsigned char>(patternEntry);
				if (bits.used < 32)
				{
					bits.current <<= static_cast<unsigned char>(patternEntry);
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
			}
			else
			{
				dec->m_codedBlockPattern = 0;
			}

			// the macroblock itself, through the shared reader
			shared = bits;
			if ((dec->m_macroblockType & kMbIntra) != 0)
			{
				dec->m_decodeMacroblock(dec);
				dec->m_outputMacroblock(dec);
			}
			else
			{
				if (dec->m_codedBlockPattern != 0)
				{
					dec->m_decodeMacroblock2(dec);
				}
				dec->m_predictMacroblock[kMpvPredictForward](dec);
				MpvDecoder_ResetDcPredictors(dec);
			}
			if (dec->m_aborted != 0 || dec->m_errorPending != 0)
			{
				break;
			}
			if (--dec->m_progressCountdown < 1)
			{
				dec->m_progressCountdown = dec->m_progressInterval;
				dec->m_progressCallback(dec->m_progressArgument);
			}
			bits = shared;

			// the chunk running out: the decoded part goes back, a new chunk continues
			const int bitOffset = bits.used & 7;
			if (dec->m_chunk.len - (static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8) <= kChunkReserve)
			{
				{
					SJCK rest;
					SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8, chunk, &rest);
					sj->vtbl->PutChunk(sj, 0, chunk);
					sj->vtbl->UngetChunk(sj, 1, &rest);
				}
				sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
				{
					const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
					const int skipped = static_cast<int>(chunk->data - word) * 8;
					bits.data = word;
					unsigned int first;
					MPV_READ32(first, bits.data);
					first <<= skipped;
					MPV_READ32(bits.next, bits.data);
					bits.used = skipped + bitOffset;
					if (bits.used < 32)
					{
						bits.current = first << bitOffset;
					}
					else
					{
						bits.used -= 32;
						bits.current = bits.next << bits.used;
						MPV_READ32(bits.next, bits.data);
					}
				}
			}
			first = false;
		}
		{
			SJCK rest;
			SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used + 7) >> 3) - chunk->data) - 8, chunk, &rest);
			sj->vtbl->PutChunk(sj, 0, chunk);
			sj->vtbl->UngetChunk(sj, 1, &rest);
		}
		MPV_GoNextDelimSj(sj);
	}
}  // extern "C"
