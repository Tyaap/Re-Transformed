// Local names are descriptive guesses; the 2.68 library's
// table _mpvabdec_funcs_general names the functions. The six functions are generated from one
// template: the _General ones store short coefficients, the _Fsri
// ones float coefficients already multiplied by the decoder's scale for the position (the inverse
// transform's prescale).
//
// An intra block: the DC difference (its size code from the block state's DC table, then that many
// bits, scaled by 8) is added to the predictor and becomes coefficient 0 (the Dc11 forms read an
// 11-bit precision difference, unscaled, and have no D picture check). Unless the picture is a
// D picture (type 4) the AC codes follow, decoded a byte at a time: a byte holding whole short
// codes stores their coefficients directly (the case labels are generated from MPEG-1 table B.14),
// longer codes go through the decoder's code tables, and the escape code carries a 6-bit run and
// an 8 or 16-bit level. A coefficient is (matrix * level * 2 * quantiser) >> 4, made odd towards
// zero. A position past the 64th or a zero level marks the decoder's error. The last scan
// position is returned (negated when it is not the first).
//
// A non-intra block is cleared first; its first code may be the short "1s" (run 0, level 1), and
// its coefficients are (matrix * (level * 2 + 1) * quantiser) >> 4.

#include "CriMpvDecoder.h"

#include <string.h>

class half;

namespace
{
	// the next 32 bits, filled from the stream most significant byte first
	union MpvabdecWord
	{
		unsigned int word;
		unsigned char bytes[4];
	};
}

// consumes count bits of the reader (current, next, used, data)
#define MPVABDEC_SKIP(count)              \
    do                                    \
    {                                     \
        used += (count);                  \
        if (used < 32)                    \
        {                                 \
            current <<= (count);          \
        }                                 \
        else                              \
        {                                 \
            used -= 32;                   \
            current = next.word << used;  \
            next.bytes[0] = data[3];      \
            next.bytes[1] = data[2];      \
            next.bytes[2] = data[1];      \
            next.bytes[3] = data[0];      \
            data += 4;                    \
        }                                 \
    } while (0)

// stores the coefficient of level (negated when negative) at the current scan position
// (MPVABDEC_FACTOR and MPVABDEC_PUT are defined around each function)
#define MPVABDEC_STORE(level, negative)                                                                                 \
    do                                                                                                                  \
    {                                                                                                                   \
        const int index = static_cast<signed char>(*pos);                                                               \
        state->m_lastIndex = index;                                                                                     \
        int coefficient = static_cast<int>(state->m_matrix[index] * MPVABDEC_FACTOR(level) * state->m_quantiser) >> 4;          \
        if (coefficient != 0)                                                                                           \
        {                                                                                                               \
            coefficient = (coefficient - 1) | 1;                                                                        \
        }                                                                                                               \
        if (negative)                                                                                                   \
        {                                                                                                               \
            coefficient = -coefficient;                                                                                 \
        }                                                                                                               \
        MPVABDEC_PUT(index, coefficient);                                                                              \
    } while (0)

// a short code's coefficient: run zeros skipped, then level
#define MPVABDEC_COEF(run, level, negative)       \
    do                                            \
    {                                             \
        pos += (run) + 1;                         \
        if (pos >= dec->m_zigzag + 0x40)          \
        {                                         \
            goto error;                           \
        }                                         \
        MPVABDEC_STORE(level, negative);          \
    } while (0)

#define MPVABDEC_FACTOR(level) ((level) * 2)
#define MPVABDEC_PUT(index, coefficient) state->m_block[index] = static_cast<short>(coefficient)
#define MPVABDEC_PUT_DC() state->m_block[0] = static_cast<short>(*state->m_dcPredictor)

extern "C" int mpvabdec_IntraBlock_General(MpvDecoder* dec, MpvBlockState* state)
{
	const unsigned char* data = dec->m_bits.data;
	MpvabdecWord next;
	next.word = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int run;
	int level;
	int negative;

	// the DC difference
	unsigned int peek = current >> 16;
	if (used > 16)
	{
		peek |= next.word >> (48 - used);
	}
	const unsigned int dcEntry = state->m_dcTable[peek >> 9];
	const unsigned int dcSize = dcEntry >> 4;
	unsigned int dcLength = dcEntry & 0xF;
	int difference = 0;
	if (dcSize != 0)
	{
		const unsigned int codeLength = dcLength;
		dcLength += dcSize;
		difference = (peek & dec->m_dcCodeMasks[codeLength]) >> (16 - dcLength);
		const int half = 1 << (dcSize - 1);
		if ((difference & half) == 0)
		{
			difference += 1 - half * 2;
		}
		difference *= 8;
	}
	MPVABDEC_SKIP(dcLength);
	*state->m_dcPredictor += difference;
	MPVABDEC_PUT_DC();
	state->m_startIndex = 0;
	state->m_lastIndex = 0;
	const unsigned char* pos = dec->m_zigzag;
	if (dec->m_picAtr.m_pictureType == 4)
	{
		goto done;
	}

	// the AC codes
	for (;;)
	{
		unsigned int bits = current;
		if (used != 0)
		{
			bits |= next.word >> (32 - used);
		}
		const unsigned int shifted = bits << 1;
		switch (bits >> 24)
		{
		case 0x00:
		{
			// 0000 0000 0001 ... (14 bits) or the 15 to 17-bit codes
			short entry;
			unsigned int field;
			unsigned int rest = shifted;
			if ((rest & 0xFF000000) != 0)
			{
				field = rest >> 19;
				state->m_length = 14;
				entry = dec->m_codes14[field >> 1];
			}
			else
			{
				rest <<= 8;
				if (static_cast<int>(rest) < 0)
				{
					field = (rest >> 26) & 0x1F;
					state->m_length = 15;
					entry = dec->m_codes15[field >> 1];
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						field = (rest >> 26) & 0x1F;
						state->m_length = 16;
						entry = dec->m_codes16[field >> 1];
					}
					else
					{
						field = (rest >> 25) & 0x1F;
						state->m_length = 17;
						entry = dec->m_codes17[field >> 1];
					}
				}
			}
			run = entry & 0xFF;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_run = run;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(state->m_length);
		}
		break;
		case 0x01:
		{
			// 0000 0001 ... (13 bits)
			state->m_length = 13;
			const unsigned int field = (bits >> 19) & 0xFFF;
			const short entry = dec->m_codes13[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(13);
		}
		break;
		case 0x02:
		case 0x03:
		{
			// 0000 001 ... (11 bits)
			state->m_length = 11;
			const unsigned int field = (bits >> 21) & 0x3FF;
			const short entry = dec->m_codes11[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(11);
		}
		break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		{
			// 0000 01: the escape, a 6-bit run and an 8-bit level (16 bits when its low 7 are zero)
			const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
			state->m_run = static_cast<signed char>(fields >> 8);
			level = static_cast<signed char>(fields);
			state->m_length = 20;
			if ((level & 0x7F) == 0)
			{
				level = static_cast<unsigned char>(shifted >> 5) | level * 2;
				state->m_length = 28;
			}
			if (level < 0)
			{
				level = -level;
				state->m_negative = 1;
			}
			else
			{
				state->m_negative = 0;
			}
			pos += state->m_run + 1;
			state->m_level = level;
			if (pos >= dec->m_zigzag + 0x40 || level == 0)
			{
				goto error;
			}
			MPVABDEC_STORE(level, state->m_negative);
			MPVABDEC_SKIP(state->m_length);
		}
		continue;
		case 0x08:
			MPVABDEC_COEF(2, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x09:
			MPVABDEC_COEF(2, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0A:
			MPVABDEC_COEF(9, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0B:
			MPVABDEC_COEF(9, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0C:
			MPVABDEC_COEF(0, 4, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0D:
			MPVABDEC_COEF(0, 4, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0E:
			MPVABDEC_COEF(8, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0F:
			MPVABDEC_COEF(8, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x10:
		case 0x11:
			MPVABDEC_COEF(7, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x12:
		case 0x13:
			MPVABDEC_COEF(7, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x14:
		case 0x15:
			MPVABDEC_COEF(6, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x16:
		case 0x17:
			MPVABDEC_COEF(6, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x18:
		case 0x19:
			MPVABDEC_COEF(1, 2, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1A:
		case 0x1B:
			MPVABDEC_COEF(1, 2, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1C:
		case 0x1D:
			MPVABDEC_COEF(5, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1E:
		case 0x1F:
			MPVABDEC_COEF(5, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x20:
		case 0x21:
		case 0x22:
		case 0x23:
		case 0x24:
		case 0x25:
		case 0x26:
		case 0x27:
		{
			// 0010 0...: the decoder's table by the byte (run, level, length; an escape entry has run 64)
			const unsigned int entry = dec->m_codesByByte[shifted >> 25];
			state->m_run = entry & 0xFF;
			if (state->m_run != 0x40)
			{
				state->m_level = static_cast<signed char>(entry >> 8);
				state->m_length = entry >> 16;
				state->m_negative = (shifted >> (33 - state->m_length)) & 1;
			}
			else
			{
				const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
				state->m_run = static_cast<signed char>(fields >> 8);
				level = static_cast<signed char>(fields);
				state->m_length = 20;
				if ((level & 0x7F) == 0)
				{
					level = static_cast<unsigned char>(shifted >> 5) | level * 2;
					state->m_length = 28;
				}
				if (level < 0)
				{
					level = -level;
					state->m_negative = 1;
				}
				else
				{
					state->m_negative = 0;
				}
				state->m_level = level;
			}
			MPVABDEC_SKIP(state->m_length);
			run = state->m_run;
			level = state->m_level;
			negative = state->m_negative;
		}
		break;
		case 0x28:
		case 0x29:
		case 0x2B:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2A:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x2C:
		case 0x2D:
		case 0x2F:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2E:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x30:
		case 0x31:
		case 0x33:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x32:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x34:
		case 0x35:
		case 0x37:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x36:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x38:
		case 0x39:
		case 0x3B:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3A:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x3C:
		case 0x3D:
		case 0x3F:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3E:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x44:
		case 0x45:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x46:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x47:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x48:
		case 0x49:
		case 0x4A:
		case 0x4B:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x4C:
		case 0x4D:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x4E:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x4F:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x50:
		case 0x51:
		case 0x52:
		case 0x53:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x54:
		case 0x55:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x56:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x57:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x58:
		case 0x59:
		case 0x5A:
		case 0x5B:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x5C:
		case 0x5D:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x5E:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x5F:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x60:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(4);
			continue;
		case 0x66:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x67:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x68:
		case 0x69:
		case 0x6A:
		case 0x6B:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x6C:
		case 0x6D:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x6E:
		case 0x6F:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
		case 0x74:
		case 0x75:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(4);
			continue;
		case 0x76:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x77:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x78:
		case 0x79:
		case 0x7A:
		case 0x7B:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x7C:
		case 0x7D:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x7E:
		case 0x7F:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x80:
		case 0x81:
		case 0x82:
		case 0x83:
		case 0x84:
		case 0x85:
		case 0x86:
		case 0x87:
		case 0x88:
		case 0x89:
		case 0x8A:
		case 0x8B:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x91:
		case 0x92:
		case 0x93:
		case 0x94:
		case 0x95:
		case 0x96:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9A:
		case 0x9B:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
		case 0xA0:
		case 0xA1:
		case 0xA2:
		case 0xA3:
		case 0xA4:
		case 0xA5:
		case 0xA6:
		case 0xA7:
		case 0xA8:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xAF:
		case 0xB0:
		case 0xB1:
		case 0xB2:
		case 0xB3:
		case 0xB4:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xB8:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBD:
		case 0xBE:
		case 0xBF:
			MPVABDEC_SKIP(2);
			goto done;
		case 0xC0:
		case 0xC1:
		case 0xC2:
		case 0xC3:
		case 0xC4:
		case 0xC5:
		case 0xC6:
		case 0xC7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(3);
			continue;
		case 0xC8:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xC9:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCC:
		case 0xCD:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xCE:
		case 0xCF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xD0:
		case 0xD1:
		case 0xD2:
		case 0xD3:
		case 0xD4:
		case 0xD5:
		case 0xD6:
		case 0xD7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xD8:
		case 0xD9:
		case 0xDB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xDC:
		case 0xDD:
		case 0xDF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDE:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xE0:
		case 0xE1:
		case 0xE2:
		case 0xE3:
		case 0xE4:
		case 0xE5:
		case 0xE6:
		case 0xE7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(3);
			continue;
		case 0xE8:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xE9:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEC:
		case 0xED:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xEE:
		case 0xEF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xF0:
		case 0xF1:
		case 0xF2:
		case 0xF3:
		case 0xF4:
		case 0xF5:
		case 0xF6:
		case 0xF7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xF8:
		case 0xF9:
		case 0xFB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xFC:
		case 0xFD:
		case 0xFF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFE:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		}

		// a code from the tables
		pos += run + 1;
		if (pos >= dec->m_zigzag + 0x40 || level == 0)
		{
			goto error;
		}
		MPVABDEC_STORE(level, negative);
	}

error:
	dec->m_errorPending = 1;
done:
	state->m_lastIndex = state->m_lastIndex != state->m_startIndex ? -state->m_lastIndex : state->m_lastIndex;
	dec->m_bits.next = next.word;
	dec->m_bits.used = used;
	dec->m_bits.current = current;
	dec->m_bits.data = data;
	return state->m_lastIndex;
}

#undef MPVABDEC_FACTOR
#undef MPVABDEC_PUT
#undef MPVABDEC_PUT_DC

#define MPVABDEC_FACTOR(level) ((level) * 2)
#define MPVABDEC_PUT(index, coefficient) state->m_block[index] = static_cast<short>(coefficient)
#define MPVABDEC_PUT_DC() state->m_block[0] = static_cast<short>(*state->m_dcPredictor)

extern "C" int mpvabdec_IntraBlockDc11_General(MpvDecoder* dec, MpvBlockState* state)
{
	const unsigned char* data = dec->m_bits.data;
	MpvabdecWord next;
	next.word = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int run;
	int level;
	int negative;

	// the DC difference: its size code, then that many bits (the top bit set for a positive value)
	unsigned int peek = current;
	if (used != 0)
	{
		peek |= next.word >> (32 - used);
	}
	const unsigned int dcEntry = state->m_dcTable[peek >> 22];
	const unsigned int dcSize = dcEntry >> 4;
	unsigned int dcLength = dcEntry & 0xF;
	int difference = 0;
	if (dcSize != 0)
	{
		dcLength += dcSize;
		const int value = static_cast<int>((static_cast<int>(peek << (dcEntry & 0xF)) >> 1) ^ 0x80000000u);
		difference = (value >> (31 - dcSize)) + (static_cast<unsigned int>(value) >> 31);
	}
	MPVABDEC_SKIP(dcLength);
	*state->m_dcPredictor += difference;
	MPVABDEC_PUT_DC();
	state->m_startIndex = 0;
	state->m_lastIndex = 0;
	const unsigned char* pos = dec->m_zigzag;

	// the AC codes
	for (;;)
	{
		unsigned int bits = current;
		if (used != 0)
		{
			bits |= next.word >> (32 - used);
		}
		const unsigned int shifted = bits << 1;
		switch (bits >> 24)
		{
		case 0x00:
		{
			// 0000 0000 0001 ... (14 bits) or the 15 to 17-bit codes
			short entry;
			unsigned int field;
			unsigned int rest = shifted;
			if ((rest & 0xFF000000) != 0)
			{
				field = rest >> 19;
				state->m_length = 14;
				entry = dec->m_codes14[field >> 1];
			}
			else
			{
				rest <<= 8;
				if (static_cast<int>(rest) < 0)
				{
					field = (rest >> 26) & 0x1F;
					state->m_length = 15;
					entry = dec->m_codes15[field >> 1];
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						field = (rest >> 26) & 0x1F;
						state->m_length = 16;
						entry = dec->m_codes16[field >> 1];
					}
					else
					{
						field = (rest >> 25) & 0x1F;
						state->m_length = 17;
						entry = dec->m_codes17[field >> 1];
					}
				}
			}
			run = entry & 0xFF;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_run = run;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(state->m_length);
		}
		break;
		case 0x01:
		{
			// 0000 0001 ... (13 bits)
			state->m_length = 13;
			const unsigned int field = (bits >> 19) & 0xFFF;
			const short entry = dec->m_codes13[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(13);
		}
		break;
		case 0x02:
		case 0x03:
		{
			// 0000 001 ... (11 bits)
			state->m_length = 11;
			const unsigned int field = (bits >> 21) & 0x3FF;
			const short entry = dec->m_codes11[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(11);
		}
		break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		{
			// 0000 01: the escape, a 6-bit run and an 8-bit level (16 bits when its low 7 are zero)
			const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
			state->m_run = static_cast<signed char>(fields >> 8);
			level = static_cast<signed char>(fields);
			state->m_length = 20;
			if ((level & 0x7F) == 0)
			{
				level = static_cast<unsigned char>(shifted >> 5) | level * 2;
				state->m_length = 28;
			}
			if (level < 0)
			{
				level = -level;
				state->m_negative = 1;
			}
			else
			{
				state->m_negative = 0;
			}
			pos += state->m_run + 1;
			state->m_level = level;
			if (pos >= dec->m_zigzag + 0x40 || level == 0)
			{
				goto error;
			}
			MPVABDEC_STORE(level, state->m_negative);
			MPVABDEC_SKIP(state->m_length);
		}
		continue;
		case 0x08:
			MPVABDEC_COEF(2, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x09:
			MPVABDEC_COEF(2, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0A:
			MPVABDEC_COEF(9, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0B:
			MPVABDEC_COEF(9, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0C:
			MPVABDEC_COEF(0, 4, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0D:
			MPVABDEC_COEF(0, 4, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0E:
			MPVABDEC_COEF(8, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0F:
			MPVABDEC_COEF(8, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x10:
		case 0x11:
			MPVABDEC_COEF(7, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x12:
		case 0x13:
			MPVABDEC_COEF(7, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x14:
		case 0x15:
			MPVABDEC_COEF(6, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x16:
		case 0x17:
			MPVABDEC_COEF(6, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x18:
		case 0x19:
			MPVABDEC_COEF(1, 2, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1A:
		case 0x1B:
			MPVABDEC_COEF(1, 2, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1C:
		case 0x1D:
			MPVABDEC_COEF(5, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1E:
		case 0x1F:
			MPVABDEC_COEF(5, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x20:
		case 0x21:
		case 0x22:
		case 0x23:
		case 0x24:
		case 0x25:
		case 0x26:
		case 0x27:
		{
			// 0010 0...: the decoder's table by the byte (run, level, length; an escape entry has run 64)
			const unsigned int entry = dec->m_codesByByte[shifted >> 25];
			state->m_run = entry & 0xFF;
			if (state->m_run != 0x40)
			{
				state->m_level = static_cast<signed char>(entry >> 8);
				state->m_length = entry >> 16;
				state->m_negative = (shifted >> (33 - state->m_length)) & 1;
			}
			else
			{
				const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
				state->m_run = static_cast<signed char>(fields >> 8);
				level = static_cast<signed char>(fields);
				state->m_length = 20;
				if ((level & 0x7F) == 0)
				{
					level = static_cast<unsigned char>(shifted >> 5) | level * 2;
					state->m_length = 28;
				}
				if (level < 0)
				{
					level = -level;
					state->m_negative = 1;
				}
				else
				{
					state->m_negative = 0;
				}
				state->m_level = level;
			}
			MPVABDEC_SKIP(state->m_length);
			run = state->m_run;
			level = state->m_level;
			negative = state->m_negative;
		}
		break;
		case 0x28:
		case 0x29:
		case 0x2B:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2A:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x2C:
		case 0x2D:
		case 0x2F:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2E:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x30:
		case 0x31:
		case 0x33:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x32:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x34:
		case 0x35:
		case 0x37:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x36:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x38:
		case 0x39:
		case 0x3B:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3A:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x3C:
		case 0x3D:
		case 0x3F:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3E:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x44:
		case 0x45:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x46:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x47:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x48:
		case 0x49:
		case 0x4A:
		case 0x4B:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x4C:
		case 0x4D:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x4E:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x4F:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x50:
		case 0x51:
		case 0x52:
		case 0x53:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x54:
		case 0x55:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x56:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x57:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x58:
		case 0x59:
		case 0x5A:
		case 0x5B:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x5C:
		case 0x5D:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x5E:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x5F:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x60:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(4);
			continue;
		case 0x66:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x67:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x68:
		case 0x69:
		case 0x6A:
		case 0x6B:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x6C:
		case 0x6D:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x6E:
		case 0x6F:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
		case 0x74:
		case 0x75:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(4);
			continue;
		case 0x76:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x77:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x78:
		case 0x79:
		case 0x7A:
		case 0x7B:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x7C:
		case 0x7D:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x7E:
		case 0x7F:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x80:
		case 0x81:
		case 0x82:
		case 0x83:
		case 0x84:
		case 0x85:
		case 0x86:
		case 0x87:
		case 0x88:
		case 0x89:
		case 0x8A:
		case 0x8B:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x91:
		case 0x92:
		case 0x93:
		case 0x94:
		case 0x95:
		case 0x96:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9A:
		case 0x9B:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
		case 0xA0:
		case 0xA1:
		case 0xA2:
		case 0xA3:
		case 0xA4:
		case 0xA5:
		case 0xA6:
		case 0xA7:
		case 0xA8:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xAF:
		case 0xB0:
		case 0xB1:
		case 0xB2:
		case 0xB3:
		case 0xB4:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xB8:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBD:
		case 0xBE:
		case 0xBF:
			MPVABDEC_SKIP(2);
			goto done;
		case 0xC0:
		case 0xC1:
		case 0xC2:
		case 0xC3:
		case 0xC4:
		case 0xC5:
		case 0xC6:
		case 0xC7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(3);
			continue;
		case 0xC8:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xC9:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCC:
		case 0xCD:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xCE:
		case 0xCF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xD0:
		case 0xD1:
		case 0xD2:
		case 0xD3:
		case 0xD4:
		case 0xD5:
		case 0xD6:
		case 0xD7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xD8:
		case 0xD9:
		case 0xDB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xDC:
		case 0xDD:
		case 0xDF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDE:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xE0:
		case 0xE1:
		case 0xE2:
		case 0xE3:
		case 0xE4:
		case 0xE5:
		case 0xE6:
		case 0xE7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(3);
			continue;
		case 0xE8:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xE9:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEC:
		case 0xED:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xEE:
		case 0xEF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xF0:
		case 0xF1:
		case 0xF2:
		case 0xF3:
		case 0xF4:
		case 0xF5:
		case 0xF6:
		case 0xF7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xF8:
		case 0xF9:
		case 0xFB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xFC:
		case 0xFD:
		case 0xFF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFE:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		}

		// a code from the tables
		pos += run + 1;
		if (pos >= dec->m_zigzag + 0x40 || level == 0)
		{
			goto error;
		}
		MPVABDEC_STORE(level, negative);
	}

error:
	dec->m_errorPending = 1;
done:
	state->m_lastIndex = state->m_lastIndex != state->m_startIndex ? -state->m_lastIndex : state->m_lastIndex;
	dec->m_bits.next = next.word;
	dec->m_bits.used = used;
	dec->m_bits.current = current;
	dec->m_bits.data = data;
	return state->m_lastIndex;
}

#undef MPVABDEC_FACTOR
#undef MPVABDEC_PUT
#undef MPVABDEC_PUT_DC

#define MPVABDEC_FACTOR(level) ((level) * 2 + 1)
#define MPVABDEC_PUT(index, coefficient) state->m_block[index] = static_cast<short>(coefficient)

extern "C" int mpvabdec_NintraBlock_General(MpvDecoder* dec, MpvBlockState* state)
{
	memset(state->m_block, 0, 0x80);
	const unsigned char* data = dec->m_bits.data;
	MpvabdecWord next;
	next.word = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int run;
	int level;
	int negative;

	// the first code: "1s" is run 0, level 1
	{
		unsigned int first = current;
		if (used != 0)
		{
			first |= next.word >> (32 - used);
		}
		if (static_cast<int>(first) < 0)
		{
			state->m_negative = static_cast<int>(first << 1) < 0;
			state->m_level = 1;
			state->m_run = 0;
			state->m_length = 2;
		}
		else
		{
			const unsigned int shifted = first << 1;
			const short* codes;
			unsigned int field;
			switch (shifted >> 24)
			{
			case 0:
			{
				// 0000 0000 000 ...: the 15 to 17-bit codes
				unsigned int rest = shifted << 8;
				if (static_cast<int>(rest) < 0)
				{
					state->m_length = 15;
					codes = dec->m_codes15;
					field = rest >> 26;
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						state->m_length = 16;
						codes = dec->m_codes16;
						field = rest >> 26;
					}
					else
					{
						state->m_length = 17;
						codes = dec->m_codes17;
						field = rest >> 25;
					}
				}
				field &= 0x1F;
			}
			break;
			case 1:
				state->m_length = 14;
				codes = dec->m_codes14;
				field = shifted >> 19;
				break;
			case 2:
			case 3:
				state->m_length = 13;
				codes = dec->m_codes13;
				field = shifted >> 20;
				break;
			case 4:
			case 5:
			case 6:
			case 7:
				state->m_length = 11;
				codes = dec->m_codes11;
				field = shifted >> 22;
				break;
			default:
			{
				// the decoder's table by the byte (run, level, length; an escape entry has run 64)
				const unsigned int entry = dec->m_codesByByte[shifted >> 25];
				state->m_run = entry & 0xFF;
				if (state->m_run != 0x40)
				{
					state->m_level = static_cast<signed char>(entry >> 8);
					state->m_length = entry >> 16;
					state->m_negative = (shifted >> (33 - state->m_length)) & 1;
				}
				else
				{
					const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
					state->m_run = static_cast<signed char>(fields >> 8);
					level = static_cast<signed char>(fields);
					state->m_length = 20;
					if ((level & 0x7F) == 0)
					{
						level = static_cast<unsigned char>(shifted >> 5) | level * 2;
						state->m_length = 28;
					}
					if (level < 0)
					{
						level = -level;
						state->m_negative = 1;
					}
					else
					{
						state->m_negative = 0;
					}
					state->m_level = level;
				}
			}
			goto firstRead;
			}
			const short entry = codes[field >> 1];
			state->m_run = entry & 0xFF;
			state->m_negative = field & 1;
			state->m_level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
		}
	}
firstRead:
	MPVABDEC_SKIP(state->m_length);
	const unsigned char* pos = dec->m_zigzag + state->m_run;
	{
		const int index = static_cast<signed char>(*pos);
		state->m_startIndex = index;
		state->m_lastIndex = index;
		int coefficient = static_cast<int>(state->m_matrix[index] * MPVABDEC_FACTOR(state->m_level) * state->m_quantiser) >> 4;
		if (coefficient != 0)
		{
			coefficient = (coefficient - 1) | 1;
		}
		if (state->m_negative)
		{
			coefficient = -coefficient;
		}
		MPVABDEC_PUT(index, coefficient);
	}

	// the AC codes
	for (;;)
	{
		unsigned int bits = current;
		if (used != 0)
		{
			bits |= next.word >> (32 - used);
		}
		const unsigned int shifted = bits << 1;
		switch (bits >> 24)
		{
		case 0x00:
		{
			// 0000 0000 0001 ... (14 bits) or the 15 to 17-bit codes
			short entry;
			unsigned int field;
			unsigned int rest = shifted;
			if ((rest & 0xFF000000) != 0)
			{
				field = rest >> 19;
				state->m_length = 14;
				entry = dec->m_codes14[field >> 1];
			}
			else
			{
				rest <<= 8;
				if (static_cast<int>(rest) < 0)
				{
					field = (rest >> 26) & 0x1F;
					state->m_length = 15;
					entry = dec->m_codes15[field >> 1];
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						field = (rest >> 26) & 0x1F;
						state->m_length = 16;
						entry = dec->m_codes16[field >> 1];
					}
					else
					{
						field = (rest >> 25) & 0x1F;
						state->m_length = 17;
						entry = dec->m_codes17[field >> 1];
					}
				}
			}
			run = entry & 0xFF;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_run = run;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(state->m_length);
		}
		break;
		case 0x01:
		{
			// 0000 0001 ... (13 bits)
			state->m_length = 13;
			const unsigned int field = (bits >> 19) & 0xFFF;
			const short entry = dec->m_codes13[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(13);
		}
		break;
		case 0x02:
		case 0x03:
		{
			// 0000 001 ... (11 bits)
			state->m_length = 11;
			const unsigned int field = (bits >> 21) & 0x3FF;
			const short entry = dec->m_codes11[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(11);
		}
		break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		{
			// 0000 01: the escape, a 6-bit run and an 8-bit level (16 bits when its low 7 are zero)
			const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
			state->m_run = static_cast<signed char>(fields >> 8);
			level = static_cast<signed char>(fields);
			state->m_length = 20;
			if ((level & 0x7F) == 0)
			{
				level = static_cast<unsigned char>(shifted >> 5) | level * 2;
				state->m_length = 28;
			}
			if (level < 0)
			{
				level = -level;
				state->m_negative = 1;
			}
			else
			{
				state->m_negative = 0;
			}
			pos += state->m_run + 1;
			state->m_level = level;
			if (pos >= dec->m_zigzag + 0x40 || level == 0)
			{
				goto error;
			}
			MPVABDEC_STORE(level, state->m_negative);
			MPVABDEC_SKIP(state->m_length);
		}
		continue;
		case 0x08:
			MPVABDEC_COEF(2, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x09:
			MPVABDEC_COEF(2, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0A:
			MPVABDEC_COEF(9, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0B:
			MPVABDEC_COEF(9, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0C:
			MPVABDEC_COEF(0, 4, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0D:
			MPVABDEC_COEF(0, 4, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0E:
			MPVABDEC_COEF(8, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0F:
			MPVABDEC_COEF(8, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x10:
		case 0x11:
			MPVABDEC_COEF(7, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x12:
		case 0x13:
			MPVABDEC_COEF(7, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x14:
		case 0x15:
			MPVABDEC_COEF(6, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x16:
		case 0x17:
			MPVABDEC_COEF(6, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x18:
		case 0x19:
			MPVABDEC_COEF(1, 2, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1A:
		case 0x1B:
			MPVABDEC_COEF(1, 2, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1C:
		case 0x1D:
			MPVABDEC_COEF(5, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1E:
		case 0x1F:
			MPVABDEC_COEF(5, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x20:
		case 0x21:
		case 0x22:
		case 0x23:
		case 0x24:
		case 0x25:
		case 0x26:
		case 0x27:
		{
			// 0010 0...: the decoder's table by the byte (run, level, length; an escape entry has run 64)
			const unsigned int entry = dec->m_codesByByte[shifted >> 25];
			state->m_run = entry & 0xFF;
			if (state->m_run != 0x40)
			{
				state->m_level = static_cast<signed char>(entry >> 8);
				state->m_length = entry >> 16;
				state->m_negative = (shifted >> (33 - state->m_length)) & 1;
			}
			else
			{
				const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
				state->m_run = static_cast<signed char>(fields >> 8);
				level = static_cast<signed char>(fields);
				state->m_length = 20;
				if ((level & 0x7F) == 0)
				{
					level = static_cast<unsigned char>(shifted >> 5) | level * 2;
					state->m_length = 28;
				}
				if (level < 0)
				{
					level = -level;
					state->m_negative = 1;
				}
				else
				{
					state->m_negative = 0;
				}
				state->m_level = level;
			}
			MPVABDEC_SKIP(state->m_length);
			run = state->m_run;
			level = state->m_level;
			negative = state->m_negative;
		}
		break;
		case 0x28:
		case 0x29:
		case 0x2B:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2A:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x2C:
		case 0x2D:
		case 0x2F:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2E:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x30:
		case 0x31:
		case 0x33:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x32:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x34:
		case 0x35:
		case 0x37:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x36:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x38:
		case 0x39:
		case 0x3B:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3A:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x3C:
		case 0x3D:
		case 0x3F:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3E:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x44:
		case 0x45:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x46:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x47:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x48:
		case 0x49:
		case 0x4A:
		case 0x4B:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x4C:
		case 0x4D:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x4E:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x4F:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x50:
		case 0x51:
		case 0x52:
		case 0x53:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x54:
		case 0x55:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x56:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x57:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x58:
		case 0x59:
		case 0x5A:
		case 0x5B:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x5C:
		case 0x5D:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x5E:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x5F:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x60:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(4);
			continue;
		case 0x66:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x67:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x68:
		case 0x69:
		case 0x6A:
		case 0x6B:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x6C:
		case 0x6D:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x6E:
		case 0x6F:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
		case 0x74:
		case 0x75:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(4);
			continue;
		case 0x76:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x77:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x78:
		case 0x79:
		case 0x7A:
		case 0x7B:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x7C:
		case 0x7D:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x7E:
		case 0x7F:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x80:
		case 0x81:
		case 0x82:
		case 0x83:
		case 0x84:
		case 0x85:
		case 0x86:
		case 0x87:
		case 0x88:
		case 0x89:
		case 0x8A:
		case 0x8B:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x91:
		case 0x92:
		case 0x93:
		case 0x94:
		case 0x95:
		case 0x96:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9A:
		case 0x9B:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
		case 0xA0:
		case 0xA1:
		case 0xA2:
		case 0xA3:
		case 0xA4:
		case 0xA5:
		case 0xA6:
		case 0xA7:
		case 0xA8:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xAF:
		case 0xB0:
		case 0xB1:
		case 0xB2:
		case 0xB3:
		case 0xB4:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xB8:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBD:
		case 0xBE:
		case 0xBF:
			MPVABDEC_SKIP(2);
			goto done;
		case 0xC0:
		case 0xC1:
		case 0xC2:
		case 0xC3:
		case 0xC4:
		case 0xC5:
		case 0xC6:
		case 0xC7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(3);
			continue;
		case 0xC8:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xC9:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCC:
		case 0xCD:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xCE:
		case 0xCF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xD0:
		case 0xD1:
		case 0xD2:
		case 0xD3:
		case 0xD4:
		case 0xD5:
		case 0xD6:
		case 0xD7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xD8:
		case 0xD9:
		case 0xDB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xDC:
		case 0xDD:
		case 0xDF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDE:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xE0:
		case 0xE1:
		case 0xE2:
		case 0xE3:
		case 0xE4:
		case 0xE5:
		case 0xE6:
		case 0xE7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(3);
			continue;
		case 0xE8:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xE9:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEC:
		case 0xED:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xEE:
		case 0xEF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xF0:
		case 0xF1:
		case 0xF2:
		case 0xF3:
		case 0xF4:
		case 0xF5:
		case 0xF6:
		case 0xF7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xF8:
		case 0xF9:
		case 0xFB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xFC:
		case 0xFD:
		case 0xFF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFE:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		}

		// a code from the tables
		pos += run + 1;
		if (pos >= dec->m_zigzag + 0x40 || level == 0)
		{
			goto error;
		}
		MPVABDEC_STORE(level, negative);
	}

error:
	dec->m_errorPending = 1;
done:
	state->m_lastIndex = state->m_lastIndex != state->m_startIndex ? -state->m_lastIndex : state->m_lastIndex;
	dec->m_bits.next = next.word;
	dec->m_bits.used = used;
	dec->m_bits.current = current;
	dec->m_bits.data = data;
	return state->m_lastIndex;
}

#undef MPVABDEC_FACTOR
#undef MPVABDEC_PUT

#define MPVABDEC_FACTOR(level) ((level) * 2)
#define MPVABDEC_PUT(index, coefficient) state->m_floatBlock[index] = dec->m_scales[index] * (coefficient)
#define MPVABDEC_PUT_DC() state->m_floatBlock[0] = static_cast<float>(*state->m_dcPredictor * 0.125)

extern "C" int mpvabdec_IntraBlock_Fsri(MpvDecoder* dec, MpvBlockState* state)
{
	const unsigned char* data = dec->m_bits.data;
	MpvabdecWord next;
	next.word = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int run;
	int level;
	int negative;

	// the DC difference
	unsigned int peek = current >> 16;
	if (used > 16)
	{
		peek |= next.word >> (48 - used);
	}
	const unsigned int dcEntry = state->m_dcTable[peek >> 9];
	const unsigned int dcSize = dcEntry >> 4;
	unsigned int dcLength = dcEntry & 0xF;
	int difference = 0;
	if (dcSize != 0)
	{
		const unsigned int codeLength = dcLength;
		dcLength += dcSize;
		difference = (peek & dec->m_dcCodeMasks[codeLength]) >> (16 - dcLength);
		const int half = 1 << (dcSize - 1);
		if ((difference & half) == 0)
		{
			difference += 1 - half * 2;
		}
		difference *= 8;
	}
	MPVABDEC_SKIP(dcLength);
	*state->m_dcPredictor += difference;
	MPVABDEC_PUT_DC();
	state->m_startIndex = 0;
	state->m_lastIndex = 0;
	const unsigned char* pos = dec->m_zigzag;
	if (dec->m_picAtr.m_pictureType == 4)
	{
		goto done;
	}

	// the AC codes
	for (;;)
	{
		unsigned int bits = current;
		if (used != 0)
		{
			bits |= next.word >> (32 - used);
		}
		const unsigned int shifted = bits << 1;
		switch (bits >> 24)
		{
		case 0x00:
		{
			// 0000 0000 0001 ... (14 bits) or the 15 to 17-bit codes
			short entry;
			unsigned int field;
			unsigned int rest = shifted;
			if ((rest & 0xFF000000) != 0)
			{
				field = rest >> 19;
				state->m_length = 14;
				entry = dec->m_codes14[field >> 1];
			}
			else
			{
				rest <<= 8;
				if (static_cast<int>(rest) < 0)
				{
					field = (rest >> 26) & 0x1F;
					state->m_length = 15;
					entry = dec->m_codes15[field >> 1];
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						field = (rest >> 26) & 0x1F;
						state->m_length = 16;
						entry = dec->m_codes16[field >> 1];
					}
					else
					{
						field = (rest >> 25) & 0x1F;
						state->m_length = 17;
						entry = dec->m_codes17[field >> 1];
					}
				}
			}
			run = entry & 0xFF;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_run = run;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(state->m_length);
		}
		break;
		case 0x01:
		{
			// 0000 0001 ... (13 bits)
			state->m_length = 13;
			const unsigned int field = (bits >> 19) & 0xFFF;
			const short entry = dec->m_codes13[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(13);
		}
		break;
		case 0x02:
		case 0x03:
		{
			// 0000 001 ... (11 bits)
			state->m_length = 11;
			const unsigned int field = (bits >> 21) & 0x3FF;
			const short entry = dec->m_codes11[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(11);
		}
		break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		{
			// 0000 01: the escape, a 6-bit run and an 8-bit level (16 bits when its low 7 are zero)
			const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
			state->m_run = static_cast<signed char>(fields >> 8);
			level = static_cast<signed char>(fields);
			state->m_length = 20;
			if ((level & 0x7F) == 0)
			{
				level = static_cast<unsigned char>(shifted >> 5) | level * 2;
				state->m_length = 28;
			}
			if (level < 0)
			{
				level = -level;
				state->m_negative = 1;
			}
			else
			{
				state->m_negative = 0;
			}
			pos += state->m_run + 1;
			state->m_level = level;
			if (pos >= dec->m_zigzag + 0x40 || level == 0)
			{
				goto error;
			}
			MPVABDEC_STORE(level, state->m_negative);
			MPVABDEC_SKIP(state->m_length);
		}
		continue;
		case 0x08:
			MPVABDEC_COEF(2, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x09:
			MPVABDEC_COEF(2, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0A:
			MPVABDEC_COEF(9, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0B:
			MPVABDEC_COEF(9, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0C:
			MPVABDEC_COEF(0, 4, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0D:
			MPVABDEC_COEF(0, 4, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0E:
			MPVABDEC_COEF(8, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0F:
			MPVABDEC_COEF(8, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x10:
		case 0x11:
			MPVABDEC_COEF(7, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x12:
		case 0x13:
			MPVABDEC_COEF(7, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x14:
		case 0x15:
			MPVABDEC_COEF(6, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x16:
		case 0x17:
			MPVABDEC_COEF(6, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x18:
		case 0x19:
			MPVABDEC_COEF(1, 2, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1A:
		case 0x1B:
			MPVABDEC_COEF(1, 2, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1C:
		case 0x1D:
			MPVABDEC_COEF(5, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1E:
		case 0x1F:
			MPVABDEC_COEF(5, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x20:
		case 0x21:
		case 0x22:
		case 0x23:
		case 0x24:
		case 0x25:
		case 0x26:
		case 0x27:
		{
			// 0010 0...: the decoder's table by the byte (run, level, length; an escape entry has run 64)
			const unsigned int entry = dec->m_codesByByte[shifted >> 25];
			state->m_run = entry & 0xFF;
			if (state->m_run != 0x40)
			{
				state->m_level = static_cast<signed char>(entry >> 8);
				state->m_length = entry >> 16;
				state->m_negative = (shifted >> (33 - state->m_length)) & 1;
			}
			else
			{
				const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
				state->m_run = static_cast<signed char>(fields >> 8);
				level = static_cast<signed char>(fields);
				state->m_length = 20;
				if ((level & 0x7F) == 0)
				{
					level = static_cast<unsigned char>(shifted >> 5) | level * 2;
					state->m_length = 28;
				}
				if (level < 0)
				{
					level = -level;
					state->m_negative = 1;
				}
				else
				{
					state->m_negative = 0;
				}
				state->m_level = level;
			}
			MPVABDEC_SKIP(state->m_length);
			run = state->m_run;
			level = state->m_level;
			negative = state->m_negative;
		}
		break;
		case 0x28:
		case 0x29:
		case 0x2B:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2A:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x2C:
		case 0x2D:
		case 0x2F:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2E:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x30:
		case 0x31:
		case 0x33:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x32:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x34:
		case 0x35:
		case 0x37:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x36:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x38:
		case 0x39:
		case 0x3B:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3A:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x3C:
		case 0x3D:
		case 0x3F:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3E:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x44:
		case 0x45:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x46:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x47:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x48:
		case 0x49:
		case 0x4A:
		case 0x4B:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x4C:
		case 0x4D:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x4E:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x4F:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x50:
		case 0x51:
		case 0x52:
		case 0x53:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x54:
		case 0x55:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x56:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x57:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x58:
		case 0x59:
		case 0x5A:
		case 0x5B:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x5C:
		case 0x5D:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x5E:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x5F:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x60:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(4);
			continue;
		case 0x66:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x67:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x68:
		case 0x69:
		case 0x6A:
		case 0x6B:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x6C:
		case 0x6D:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x6E:
		case 0x6F:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
		case 0x74:
		case 0x75:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(4);
			continue;
		case 0x76:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x77:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x78:
		case 0x79:
		case 0x7A:
		case 0x7B:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x7C:
		case 0x7D:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x7E:
		case 0x7F:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x80:
		case 0x81:
		case 0x82:
		case 0x83:
		case 0x84:
		case 0x85:
		case 0x86:
		case 0x87:
		case 0x88:
		case 0x89:
		case 0x8A:
		case 0x8B:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x91:
		case 0x92:
		case 0x93:
		case 0x94:
		case 0x95:
		case 0x96:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9A:
		case 0x9B:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
		case 0xA0:
		case 0xA1:
		case 0xA2:
		case 0xA3:
		case 0xA4:
		case 0xA5:
		case 0xA6:
		case 0xA7:
		case 0xA8:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xAF:
		case 0xB0:
		case 0xB1:
		case 0xB2:
		case 0xB3:
		case 0xB4:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xB8:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBD:
		case 0xBE:
		case 0xBF:
			MPVABDEC_SKIP(2);
			goto done;
		case 0xC0:
		case 0xC1:
		case 0xC2:
		case 0xC3:
		case 0xC4:
		case 0xC5:
		case 0xC6:
		case 0xC7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(3);
			continue;
		case 0xC8:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xC9:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCC:
		case 0xCD:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xCE:
		case 0xCF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xD0:
		case 0xD1:
		case 0xD2:
		case 0xD3:
		case 0xD4:
		case 0xD5:
		case 0xD6:
		case 0xD7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xD8:
		case 0xD9:
		case 0xDB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xDC:
		case 0xDD:
		case 0xDF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDE:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xE0:
		case 0xE1:
		case 0xE2:
		case 0xE3:
		case 0xE4:
		case 0xE5:
		case 0xE6:
		case 0xE7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(3);
			continue;
		case 0xE8:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xE9:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEC:
		case 0xED:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xEE:
		case 0xEF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xF0:
		case 0xF1:
		case 0xF2:
		case 0xF3:
		case 0xF4:
		case 0xF5:
		case 0xF6:
		case 0xF7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xF8:
		case 0xF9:
		case 0xFB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xFC:
		case 0xFD:
		case 0xFF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFE:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		}

		// a code from the tables
		pos += run + 1;
		if (pos >= dec->m_zigzag + 0x40 || level == 0)
		{
			goto error;
		}
		MPVABDEC_STORE(level, negative);
	}

error:
	dec->m_errorPending = 1;
done:
	state->m_lastIndex = state->m_lastIndex != state->m_startIndex ? -state->m_lastIndex : state->m_lastIndex;
	dec->m_bits.next = next.word;
	dec->m_bits.used = used;
	dec->m_bits.current = current;
	dec->m_bits.data = data;
	return state->m_lastIndex;
}

#undef MPVABDEC_FACTOR
#undef MPVABDEC_PUT
#undef MPVABDEC_PUT_DC

#define MPVABDEC_FACTOR(level) ((level) * 2)
#define MPVABDEC_PUT(index, coefficient) state->m_floatBlock[index] = dec->m_scales[index] * (coefficient)
#define MPVABDEC_PUT_DC() state->m_floatBlock[0] = static_cast<float>(*state->m_dcPredictor * 0.125)

extern "C" int mpvabdec_IntraBlockDc11_Fsri(MpvDecoder* dec, MpvBlockState* state)
{
	const unsigned char* data = dec->m_bits.data;
	MpvabdecWord next;
	next.word = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int run;
	int level;
	int negative;

	// the DC difference: its size code, then that many bits (the top bit set for a positive value)
	unsigned int peek = current;
	if (used != 0)
	{
		peek |= next.word >> (32 - used);
	}
	const unsigned int dcEntry = state->m_dcTable[peek >> 22];
	const unsigned int dcSize = dcEntry >> 4;
	unsigned int dcLength = dcEntry & 0xF;
	int difference = 0;
	if (dcSize != 0)
	{
		dcLength += dcSize;
		const int value = static_cast<int>((static_cast<int>(peek << (dcEntry & 0xF)) >> 1) ^ 0x80000000u);
		difference = (value >> (31 - dcSize)) + (static_cast<unsigned int>(value) >> 31);
	}
	MPVABDEC_SKIP(dcLength);
	*state->m_dcPredictor += difference;
	MPVABDEC_PUT_DC();
	state->m_startIndex = 0;
	state->m_lastIndex = 0;
	const unsigned char* pos = dec->m_zigzag;

	// the AC codes
	for (;;)
	{
		unsigned int bits = current;
		if (used != 0)
		{
			bits |= next.word >> (32 - used);
		}
		const unsigned int shifted = bits << 1;
		switch (bits >> 24)
		{
		case 0x00:
		{
			// 0000 0000 0001 ... (14 bits) or the 15 to 17-bit codes
			short entry;
			unsigned int field;
			unsigned int rest = shifted;
			if ((rest & 0xFF000000) != 0)
			{
				field = rest >> 19;
				state->m_length = 14;
				entry = dec->m_codes14[field >> 1];
			}
			else
			{
				rest <<= 8;
				if (static_cast<int>(rest) < 0)
				{
					field = (rest >> 26) & 0x1F;
					state->m_length = 15;
					entry = dec->m_codes15[field >> 1];
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						field = (rest >> 26) & 0x1F;
						state->m_length = 16;
						entry = dec->m_codes16[field >> 1];
					}
					else
					{
						field = (rest >> 25) & 0x1F;
						state->m_length = 17;
						entry = dec->m_codes17[field >> 1];
					}
				}
			}
			run = entry & 0xFF;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_run = run;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(state->m_length);
		}
		break;
		case 0x01:
		{
			// 0000 0001 ... (13 bits)
			state->m_length = 13;
			const unsigned int field = (bits >> 19) & 0xFFF;
			const short entry = dec->m_codes13[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(13);
		}
		break;
		case 0x02:
		case 0x03:
		{
			// 0000 001 ... (11 bits)
			state->m_length = 11;
			const unsigned int field = (bits >> 21) & 0x3FF;
			const short entry = dec->m_codes11[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(11);
		}
		break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		{
			// 0000 01: the escape, a 6-bit run and an 8-bit level (16 bits when its low 7 are zero)
			const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
			state->m_run = static_cast<signed char>(fields >> 8);
			level = static_cast<signed char>(fields);
			state->m_length = 20;
			if ((level & 0x7F) == 0)
			{
				level = static_cast<unsigned char>(shifted >> 5) | level * 2;
				state->m_length = 28;
			}
			if (level < 0)
			{
				level = -level;
				state->m_negative = 1;
			}
			else
			{
				state->m_negative = 0;
			}
			pos += state->m_run + 1;
			state->m_level = level;
			if (pos >= dec->m_zigzag + 0x40 || level == 0)
			{
				goto error;
			}
			MPVABDEC_STORE(level, state->m_negative);
			MPVABDEC_SKIP(state->m_length);
		}
		continue;
		case 0x08:
			MPVABDEC_COEF(2, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x09:
			MPVABDEC_COEF(2, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0A:
			MPVABDEC_COEF(9, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0B:
			MPVABDEC_COEF(9, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0C:
			MPVABDEC_COEF(0, 4, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0D:
			MPVABDEC_COEF(0, 4, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0E:
			MPVABDEC_COEF(8, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0F:
			MPVABDEC_COEF(8, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x10:
		case 0x11:
			MPVABDEC_COEF(7, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x12:
		case 0x13:
			MPVABDEC_COEF(7, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x14:
		case 0x15:
			MPVABDEC_COEF(6, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x16:
		case 0x17:
			MPVABDEC_COEF(6, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x18:
		case 0x19:
			MPVABDEC_COEF(1, 2, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1A:
		case 0x1B:
			MPVABDEC_COEF(1, 2, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1C:
		case 0x1D:
			MPVABDEC_COEF(5, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1E:
		case 0x1F:
			MPVABDEC_COEF(5, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x20:
		case 0x21:
		case 0x22:
		case 0x23:
		case 0x24:
		case 0x25:
		case 0x26:
		case 0x27:
		{
			// 0010 0...: the decoder's table by the byte (run, level, length; an escape entry has run 64)
			const unsigned int entry = dec->m_codesByByte[shifted >> 25];
			state->m_run = entry & 0xFF;
			if (state->m_run != 0x40)
			{
				state->m_level = static_cast<signed char>(entry >> 8);
				state->m_length = entry >> 16;
				state->m_negative = (shifted >> (33 - state->m_length)) & 1;
			}
			else
			{
				const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
				state->m_run = static_cast<signed char>(fields >> 8);
				level = static_cast<signed char>(fields);
				state->m_length = 20;
				if ((level & 0x7F) == 0)
				{
					level = static_cast<unsigned char>(shifted >> 5) | level * 2;
					state->m_length = 28;
				}
				if (level < 0)
				{
					level = -level;
					state->m_negative = 1;
				}
				else
				{
					state->m_negative = 0;
				}
				state->m_level = level;
			}
			MPVABDEC_SKIP(state->m_length);
			run = state->m_run;
			level = state->m_level;
			negative = state->m_negative;
		}
		break;
		case 0x28:
		case 0x29:
		case 0x2B:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2A:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x2C:
		case 0x2D:
		case 0x2F:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2E:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x30:
		case 0x31:
		case 0x33:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x32:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x34:
		case 0x35:
		case 0x37:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x36:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x38:
		case 0x39:
		case 0x3B:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3A:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x3C:
		case 0x3D:
		case 0x3F:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3E:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x44:
		case 0x45:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x46:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x47:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x48:
		case 0x49:
		case 0x4A:
		case 0x4B:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x4C:
		case 0x4D:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x4E:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x4F:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x50:
		case 0x51:
		case 0x52:
		case 0x53:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x54:
		case 0x55:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x56:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x57:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x58:
		case 0x59:
		case 0x5A:
		case 0x5B:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x5C:
		case 0x5D:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x5E:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x5F:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x60:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(4);
			continue;
		case 0x66:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x67:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x68:
		case 0x69:
		case 0x6A:
		case 0x6B:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x6C:
		case 0x6D:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x6E:
		case 0x6F:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
		case 0x74:
		case 0x75:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(4);
			continue;
		case 0x76:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x77:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x78:
		case 0x79:
		case 0x7A:
		case 0x7B:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x7C:
		case 0x7D:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x7E:
		case 0x7F:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x80:
		case 0x81:
		case 0x82:
		case 0x83:
		case 0x84:
		case 0x85:
		case 0x86:
		case 0x87:
		case 0x88:
		case 0x89:
		case 0x8A:
		case 0x8B:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x91:
		case 0x92:
		case 0x93:
		case 0x94:
		case 0x95:
		case 0x96:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9A:
		case 0x9B:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
		case 0xA0:
		case 0xA1:
		case 0xA2:
		case 0xA3:
		case 0xA4:
		case 0xA5:
		case 0xA6:
		case 0xA7:
		case 0xA8:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xAF:
		case 0xB0:
		case 0xB1:
		case 0xB2:
		case 0xB3:
		case 0xB4:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xB8:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBD:
		case 0xBE:
		case 0xBF:
			MPVABDEC_SKIP(2);
			goto done;
		case 0xC0:
		case 0xC1:
		case 0xC2:
		case 0xC3:
		case 0xC4:
		case 0xC5:
		case 0xC6:
		case 0xC7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(3);
			continue;
		case 0xC8:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xC9:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCC:
		case 0xCD:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xCE:
		case 0xCF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xD0:
		case 0xD1:
		case 0xD2:
		case 0xD3:
		case 0xD4:
		case 0xD5:
		case 0xD6:
		case 0xD7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xD8:
		case 0xD9:
		case 0xDB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xDC:
		case 0xDD:
		case 0xDF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDE:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xE0:
		case 0xE1:
		case 0xE2:
		case 0xE3:
		case 0xE4:
		case 0xE5:
		case 0xE6:
		case 0xE7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(3);
			continue;
		case 0xE8:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xE9:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEC:
		case 0xED:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xEE:
		case 0xEF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xF0:
		case 0xF1:
		case 0xF2:
		case 0xF3:
		case 0xF4:
		case 0xF5:
		case 0xF6:
		case 0xF7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xF8:
		case 0xF9:
		case 0xFB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xFC:
		case 0xFD:
		case 0xFF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFE:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		}

		// a code from the tables
		pos += run + 1;
		if (pos >= dec->m_zigzag + 0x40 || level == 0)
		{
			goto error;
		}
		MPVABDEC_STORE(level, negative);
	}

error:
	dec->m_errorPending = 1;
done:
	state->m_lastIndex = state->m_lastIndex != state->m_startIndex ? -state->m_lastIndex : state->m_lastIndex;
	dec->m_bits.next = next.word;
	dec->m_bits.used = used;
	dec->m_bits.current = current;
	dec->m_bits.data = data;
	return state->m_lastIndex;
}

#undef MPVABDEC_FACTOR
#undef MPVABDEC_PUT
#undef MPVABDEC_PUT_DC

#define MPVABDEC_FACTOR(level) ((level) * 2 + 1)
#define MPVABDEC_PUT(index, coefficient) state->m_floatBlock[index] = dec->m_scales[index] * (coefficient)

extern "C" int mpvabdec_NintraBlock_Fsri(MpvDecoder* dec, MpvBlockState* state)
{
	memset(state->m_block, 0, 0x100);
	const unsigned char* data = dec->m_bits.data;
	MpvabdecWord next;
	next.word = dec->m_bits.next;
	int used = dec->m_bits.used;
	unsigned int current = dec->m_bits.current;
	int run;
	int level;
	int negative;

	// the first code: "1s" is run 0, level 1
	{
		unsigned int first = current;
		if (used != 0)
		{
			first |= next.word >> (32 - used);
		}
		if (static_cast<int>(first) < 0)
		{
			state->m_negative = static_cast<int>(first << 1) < 0;
			state->m_level = 1;
			state->m_run = 0;
			state->m_length = 2;
		}
		else
		{
			const unsigned int shifted = first << 1;
			const short* codes;
			unsigned int field;
			switch (shifted >> 24)
			{
			case 0:
			{
				// 0000 0000 000 ...: the 15 to 17-bit codes
				unsigned int rest = shifted << 8;
				if (static_cast<int>(rest) < 0)
				{
					state->m_length = 15;
					codes = dec->m_codes15;
					field = rest >> 26;
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						state->m_length = 16;
						codes = dec->m_codes16;
						field = rest >> 26;
					}
					else
					{
						state->m_length = 17;
						codes = dec->m_codes17;
						field = rest >> 25;
					}
				}
				field &= 0x1F;
			}
			break;
			case 1:
				state->m_length = 14;
				codes = dec->m_codes14;
				field = shifted >> 19;
				break;
			case 2:
			case 3:
				state->m_length = 13;
				codes = dec->m_codes13;
				field = shifted >> 20;
				break;
			case 4:
			case 5:
			case 6:
			case 7:
				state->m_length = 11;
				codes = dec->m_codes11;
				field = shifted >> 22;
				break;
			default:
			{
				// the decoder's table by the byte (run, level, length; an escape entry has run 64)
				const unsigned int entry = dec->m_codesByByte[shifted >> 25];
				state->m_run = entry & 0xFF;
				if (state->m_run != 0x40)
				{
					state->m_level = static_cast<signed char>(entry >> 8);
					state->m_length = entry >> 16;
					state->m_negative = (shifted >> (33 - state->m_length)) & 1;
				}
				else
				{
					const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
					state->m_run = static_cast<signed char>(fields >> 8);
					level = static_cast<signed char>(fields);
					state->m_length = 20;
					if ((level & 0x7F) == 0)
					{
						level = static_cast<unsigned char>(shifted >> 5) | level * 2;
						state->m_length = 28;
					}
					if (level < 0)
					{
						level = -level;
						state->m_negative = 1;
					}
					else
					{
						state->m_negative = 0;
					}
					state->m_level = level;
				}
			}
			goto firstRead;
			}
			const short entry = codes[field >> 1];
			state->m_run = entry & 0xFF;
			state->m_negative = field & 1;
			state->m_level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
		}
	}
firstRead:
	MPVABDEC_SKIP(state->m_length);
	const unsigned char* pos = dec->m_zigzag + state->m_run;
	{
		const int index = static_cast<signed char>(*pos);
		state->m_startIndex = index;
		state->m_lastIndex = index;
		int coefficient = static_cast<int>(state->m_matrix[index] * MPVABDEC_FACTOR(state->m_level) * state->m_quantiser) >> 4;
		if (coefficient != 0)
		{
			coefficient = (coefficient - 1) | 1;
		}
		if (state->m_negative)
		{
			coefficient = -coefficient;
		}
		MPVABDEC_PUT(index, coefficient);
	}

	// the AC codes
	for (;;)
	{
		unsigned int bits = current;
		if (used != 0)
		{
			bits |= next.word >> (32 - used);
		}
		const unsigned int shifted = bits << 1;
		switch (bits >> 24)
		{
		case 0x00:
		{
			// 0000 0000 0001 ... (14 bits) or the 15 to 17-bit codes
			short entry;
			unsigned int field;
			unsigned int rest = shifted;
			if ((rest & 0xFF000000) != 0)
			{
				field = rest >> 19;
				state->m_length = 14;
				entry = dec->m_codes14[field >> 1];
			}
			else
			{
				rest <<= 8;
				if (static_cast<int>(rest) < 0)
				{
					field = (rest >> 26) & 0x1F;
					state->m_length = 15;
					entry = dec->m_codes15[field >> 1];
				}
				else
				{
					rest <<= 1;
					if (static_cast<int>(rest) < 0)
					{
						field = (rest >> 26) & 0x1F;
						state->m_length = 16;
						entry = dec->m_codes16[field >> 1];
					}
					else
					{
						field = (rest >> 25) & 0x1F;
						state->m_length = 17;
						entry = dec->m_codes17[field >> 1];
					}
				}
			}
			run = entry & 0xFF;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_run = run;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(state->m_length);
		}
		break;
		case 0x01:
		{
			// 0000 0001 ... (13 bits)
			state->m_length = 13;
			const unsigned int field = (bits >> 19) & 0xFFF;
			const short entry = dec->m_codes13[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(13);
		}
		break;
		case 0x02:
		case 0x03:
		{
			// 0000 001 ... (11 bits)
			state->m_length = 11;
			const unsigned int field = (bits >> 21) & 0x3FF;
			const short entry = dec->m_codes11[field >> 1];
			run = entry & 0xFF;
			state->m_run = run;
			level = static_cast<signed char>(static_cast<unsigned short>(entry) >> 8);
			negative = field & 1;
			state->m_level = level;
			state->m_negative = negative;
			MPVABDEC_SKIP(11);
		}
		break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		{
			// 0000 01: the escape, a 6-bit run and an 8-bit level (16 bits when its low 7 are zero)
			const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
			state->m_run = static_cast<signed char>(fields >> 8);
			level = static_cast<signed char>(fields);
			state->m_length = 20;
			if ((level & 0x7F) == 0)
			{
				level = static_cast<unsigned char>(shifted >> 5) | level * 2;
				state->m_length = 28;
			}
			if (level < 0)
			{
				level = -level;
				state->m_negative = 1;
			}
			else
			{
				state->m_negative = 0;
			}
			pos += state->m_run + 1;
			state->m_level = level;
			if (pos >= dec->m_zigzag + 0x40 || level == 0)
			{
				goto error;
			}
			MPVABDEC_STORE(level, state->m_negative);
			MPVABDEC_SKIP(state->m_length);
		}
		continue;
		case 0x08:
			MPVABDEC_COEF(2, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x09:
			MPVABDEC_COEF(2, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0A:
			MPVABDEC_COEF(9, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0B:
			MPVABDEC_COEF(9, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0C:
			MPVABDEC_COEF(0, 4, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0D:
			MPVABDEC_COEF(0, 4, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0E:
			MPVABDEC_COEF(8, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x0F:
			MPVABDEC_COEF(8, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x10:
		case 0x11:
			MPVABDEC_COEF(7, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x12:
		case 0x13:
			MPVABDEC_COEF(7, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x14:
		case 0x15:
			MPVABDEC_COEF(6, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x16:
		case 0x17:
			MPVABDEC_COEF(6, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x18:
		case 0x19:
			MPVABDEC_COEF(1, 2, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1A:
		case 0x1B:
			MPVABDEC_COEF(1, 2, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1C:
		case 0x1D:
			MPVABDEC_COEF(5, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x1E:
		case 0x1F:
			MPVABDEC_COEF(5, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x20:
		case 0x21:
		case 0x22:
		case 0x23:
		case 0x24:
		case 0x25:
		case 0x26:
		case 0x27:
		{
			// 0010 0...: the decoder's table by the byte (run, level, length; an escape entry has run 64)
			const unsigned int entry = dec->m_codesByByte[shifted >> 25];
			state->m_run = entry & 0xFF;
			if (state->m_run != 0x40)
			{
				state->m_level = static_cast<signed char>(entry >> 8);
				state->m_length = entry >> 16;
				state->m_negative = (shifted >> (33 - state->m_length)) & 1;
			}
			else
			{
				const unsigned int fields = static_cast<unsigned short>(shifted >> 11) >> 2;
				state->m_run = static_cast<signed char>(fields >> 8);
				level = static_cast<signed char>(fields);
				state->m_length = 20;
				if ((level & 0x7F) == 0)
				{
					level = static_cast<unsigned char>(shifted >> 5) | level * 2;
					state->m_length = 28;
				}
				if (level < 0)
				{
					level = -level;
					state->m_negative = 1;
				}
				else
				{
					state->m_negative = 0;
				}
				state->m_level = level;
			}
			MPVABDEC_SKIP(state->m_length);
			run = state->m_run;
			level = state->m_level;
			negative = state->m_negative;
		}
		break;
		case 0x28:
		case 0x29:
		case 0x2B:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2A:
			MPVABDEC_COEF(0, 3, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x2C:
		case 0x2D:
		case 0x2F:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x2E:
			MPVABDEC_COEF(0, 3, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x30:
		case 0x31:
		case 0x33:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x32:
			MPVABDEC_COEF(4, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x34:
		case 0x35:
		case 0x37:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x36:
			MPVABDEC_COEF(4, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x38:
		case 0x39:
		case 0x3B:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3A:
			MPVABDEC_COEF(3, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x3C:
		case 0x3D:
		case 0x3F:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0x3E:
			MPVABDEC_COEF(3, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0x40:
		case 0x41:
		case 0x42:
		case 0x43:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x44:
		case 0x45:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x46:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x47:
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x48:
		case 0x49:
		case 0x4A:
		case 0x4B:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x4C:
		case 0x4D:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x4E:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x4F:
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x50:
		case 0x51:
		case 0x52:
		case 0x53:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(5);
			continue;
		case 0x54:
		case 0x55:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x56:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x57:
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x58:
		case 0x59:
		case 0x5A:
		case 0x5B:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(5);
			continue;
		case 0x5C:
		case 0x5D:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(7);
			goto done;
		case 0x5E:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x5F:
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x60:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(4);
			continue;
		case 0x66:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x67:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x68:
		case 0x69:
		case 0x6A:
		case 0x6B:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x6C:
		case 0x6D:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x6E:
		case 0x6F:
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
		case 0x74:
		case 0x75:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(4);
			continue;
		case 0x76:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0x77:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0x78:
		case 0x79:
		case 0x7A:
		case 0x7B:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(6);
			goto done;
		case 0x7C:
		case 0x7D:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0x7E:
		case 0x7F:
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0x80:
		case 0x81:
		case 0x82:
		case 0x83:
		case 0x84:
		case 0x85:
		case 0x86:
		case 0x87:
		case 0x88:
		case 0x89:
		case 0x8A:
		case 0x8B:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x91:
		case 0x92:
		case 0x93:
		case 0x94:
		case 0x95:
		case 0x96:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9A:
		case 0x9B:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
		case 0xA0:
		case 0xA1:
		case 0xA2:
		case 0xA3:
		case 0xA4:
		case 0xA5:
		case 0xA6:
		case 0xA7:
		case 0xA8:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xAF:
		case 0xB0:
		case 0xB1:
		case 0xB2:
		case 0xB3:
		case 0xB4:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xB8:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBD:
		case 0xBE:
		case 0xBF:
			MPVABDEC_SKIP(2);
			goto done;
		case 0xC0:
		case 0xC1:
		case 0xC2:
		case 0xC3:
		case 0xC4:
		case 0xC5:
		case 0xC6:
		case 0xC7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(3);
			continue;
		case 0xC8:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xC9:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xCC:
		case 0xCD:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xCE:
		case 0xCF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xD0:
		case 0xD1:
		case 0xD2:
		case 0xD3:
		case 0xD4:
		case 0xD5:
		case 0xD6:
		case 0xD7:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xD8:
		case 0xD9:
		case 0xDB:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDA:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xDC:
		case 0xDD:
		case 0xDF:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xDE:
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xE0:
		case 0xE1:
		case 0xE2:
		case 0xE3:
		case 0xE4:
		case 0xE5:
		case 0xE6:
		case 0xE7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(3);
			continue;
		case 0xE8:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xE9:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 2, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 0);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(2, 1, 1);
			MPVABDEC_SKIP(8);
			continue;
		case 0xEC:
		case 0xED:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 0);
			MPVABDEC_SKIP(7);
			continue;
		case 0xEE:
		case 0xEF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(1, 1, 1);
			MPVABDEC_SKIP(7);
			continue;
		case 0xF0:
		case 0xF1:
		case 0xF2:
		case 0xF3:
		case 0xF4:
		case 0xF5:
		case 0xF6:
		case 0xF7:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(5);
			goto done;
		case 0xF8:
		case 0xF9:
		case 0xFB:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFA:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 0);
			MPVABDEC_SKIP(8);
			goto done;
		case 0xFC:
		case 0xFD:
		case 0xFF:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(6);
			continue;
		case 0xFE:
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_COEF(0, 1, 1);
			MPVABDEC_SKIP(8);
			goto done;
		}

		// a code from the tables
		pos += run + 1;
		if (pos >= dec->m_zigzag + 0x40 || level == 0)
		{
			goto error;
		}
		MPVABDEC_STORE(level, negative);
	}

error:
	dec->m_errorPending = 1;
done:
	state->m_lastIndex = state->m_lastIndex != state->m_startIndex ? -state->m_lastIndex : state->m_lastIndex;
	dec->m_bits.next = next.word;
	dec->m_bits.used = used;
	dec->m_bits.current = current;
	dec->m_bits.data = data;
	return state->m_lastIndex;
}

#undef MPVABDEC_FACTOR
#undef MPVABDEC_PUT

#undef MPVABDEC_COEF
#undef MPVABDEC_STORE
#undef MPVABDEC_SKIP

// the block decoders of each coefficient form: intra, intra with an 11-bit DC, non-intra
// (mpv_small.cpp MPVBDEC_StartFrame picks one through g_mpvbdec_Tables)
extern "C"
{
	extern const MpvBlockDecodeFn g_mpvbdec_TableA[3] = {                       // 0x00A5F060
		mpvabdec_IntraBlock_General, mpvabdec_IntraBlockDc11_General, mpvabdec_NintraBlock_General
	};
	extern const MpvBlockDecodeFn g_mpvbdec_TableB[3] = {                       // 0x00A5F06C
		mpvabdec_IntraBlock_Fsri, mpvabdec_IntraBlockDc11_Fsri, mpvabdec_NintraBlock_Fsri
	};

	// the library version (nothing reads it)
	extern const char* const g_smv_VersionString =                               // 0x00A5F0A8
		"\nSVM/PCx86 Ver.1.67 Build:Mar 19 2009 16:00:53\n";                       // 0x00A5F078
}
