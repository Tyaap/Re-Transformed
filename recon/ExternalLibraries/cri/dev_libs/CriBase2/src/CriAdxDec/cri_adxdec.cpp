// Parameter lists and every local name are descriptive
// guesses.
//
// The decoder core (0x6C bytes): the channels, the encryption key (+0x2: the key, its multiplier,
// its increment), the prediction coefficients (+0x8 / +0xA, 4.12 fixed point), the delay values
// per channel (+0xC, two shorts each) and the float history per channel (+0x2C, two floats each).
// ADX is big-endian: the header's fields are swapped on reading.
#include "CriAdx.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <math.h>
#include <string.h>

extern "C"
{
	extern const float g_criAdxDec_NibbleValues[0x10] = {
		0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f,
		-8.0f, -7.0f, -6.0f, -5.0f, -4.0f, -3.0f, -2.0f, -1.0f
	};                     // 0x00A5EE90
	extern const int g_criAdxDec_NibbleInts[0x10] = {
		0, 1, 2, 3, 4, 5, 6, 7,
		-8, -7, -6, -5, -4, -3, -2, -1
	};                                     // 0x00A5EE50  the same as integers
	const char* g_criAdxDec_VersionString;                          // 0x00E9869C
}

// one sample of a block from its nibble: the scaled nibble with the two samples before it
#define ADX_SAMPLE(n, nibble) \
    out[n] = scale * g_criAdxDec_NibbleValues[nibble] + c2 * out[(n) - 2] + c1 * out[(n) - 1]

// eight samples from a 32-bit word of nibbles (the bytes in order, the high nibble first)
#define ADX_WORD(n, word) \
    ADX_SAMPLE(n, (word) >> 4 & 0xF); \
    ADX_SAMPLE((n) + 1, (word) & 0xF); \
    ADX_SAMPLE((n) + 2, (word) >> 0xC & 0xF); \
    ADX_SAMPLE((n) + 3, (word) >> 8 & 0xF); \
    ADX_SAMPLE((n) + 4, (word) >> 0x14 & 0xF); \
    ADX_SAMPLE((n) + 5, (word) >> 0x10 & 0xF); \
    ADX_SAMPLE((n) + 6, (word) >> 0x1C); \
    ADX_SAMPLE((n) + 7, (word) >> 0x18 & 0xF)

extern "C"
{
	namespace
	{
		inline int ClampSint16(int value)
		{
			if (value > 0x7FFF || value < -0x8000)
			{
				if (value < -0x8000)
				{
					value = -0x8000;
				}
				else if (value > 0x7FFF)
				{
					value = 0x7FFF;
				}
			}
			return value;
		}
	}

	// The same blocks decoded into 16-bit samples, the delay values being the history.
	int criAdxDecCore_DecodeSint16(CriAdxDecCore* core, int samples, const unsigned char* data, unsigned int size, int* used, unsigned int channels, short** buffers, unsigned int room)
	{
		const unsigned int own = core->m_channels;
		if (channels != own)
		{
			criErr_NotifyAll(0, "E05063001A", channels, own, core);
			return 0;
		}
		unsigned int blocks = size / (own * 0x12);
		if (room >> 5 <= blocks)
		{
			blocks = room >> 5;
		}
		const unsigned int asked = (samples + 0x1Fu) >> 5;
		if (asked <= blocks)
		{
			blocks = asked;
		}
		const int c1 = core->m_coefficient1;
		const int c2 = core->m_coefficient2;
		unsigned int block = 0;
		for (; block < blocks; ++block)
		{
			for (unsigned int channel = 0; channel < core->m_channels; ++channel)
			{
				const unsigned short head = static_cast<unsigned short>(data[0] << 8 | data[1]);
				if (static_cast<short>(head) < 0)
				{
					goto ended;
				}
				data += 2;
				const unsigned short key = core->m_key;
				core->m_key = static_cast<unsigned short>(core->m_keyMultiplier * key + core->m_keyIncrement & 0x7FFF);
				int first = core->m_delays[channel].m_first;
				int second = core->m_delays[channel].m_second;
				short* out = buffers[channel] + block * 0x20;
				const int scale = static_cast<short>(((key ^ head) & 0x1FFF) + 1);
				for (int i = 0x10; i != 0; --i)
				{
					const int nibbles = static_cast<signed char>(*data);
					const int low = g_criAdxDec_NibbleInts[nibbles & 0xF];
					++data;
					second = ClampSint16(((second * c2 + first * c1) >> 0xC) + scale * (nibbles >> 4));
					*out = static_cast<short>(second);
					++out;
					first = ClampSint16(((second * c1 + first * c2) >> 0xC) + scale * low);
					*out = static_cast<short>(first);
					++out;
					const int previous = second;
					second = first;
					first = previous;
				}
				core->m_delays[channel].m_first = static_cast<short>(second);
				core->m_delays[channel].m_second = static_cast<short>(first);
			}
		}
	ended:
		*used = core->m_channels * block * 0x12;
		return static_cast<int>(block << 5);
	}

	// ADX blocks (18 bytes a channel: a scale, then 32 4-bit samples) decoded into float samples, as
	// many whole blocks as the data, the room and the samples asked for allow; an end block (its top
	// bit set) stops; the bytes used; the samples decoded
	int criAdxDecCore_DecodeFloat32(CriAdxDecCore* core, int samples, const unsigned char* data, unsigned int size, int* used, unsigned int channels, float** buffers, unsigned int room)
	{
		const unsigned int own = core->m_channels;
		if (channels != own)
		{
			criErr_NotifyAll(0, "E05122201A", channels, own, core);
			return 0;
		}
		unsigned int blocks = size / (own * 0x12);
		if (room >> 5 <= blocks)
		{
			blocks = room >> 5;
		}
		const unsigned int asked = (samples + 0x1Fu) >> 5;
		if (asked <= blocks)
		{
			blocks = asked;
		}
		const float c1 = core->m_coefficient1 * 0.00024414062f;
		unsigned int block = 0;
		const float c2 = core->m_coefficient2 * 0.00024414062f;
		for (; block < blocks; ++block)
		{
			float* history = &core->m_history[0].m_second;
			for (unsigned int channel = 0; channel < core->m_channels; ++channel)
			{
				const CriAdxBlock* const adx = reinterpret_cast<const CriAdxBlock*>(data);
				if (static_cast<signed char>(data[0]) < 0)
				{
					goto ended;
				}
				unsigned short& key = core->m_key;
				const float scale = static_cast<short>(((key ^ static_cast<unsigned short>(data[0] << 8 | data[1])) & 0x1FFF) + 1) * 3.0517578e-05f;
				key = static_cast<unsigned short>(core->m_keyMultiplier * static_cast<short>(key) + core->m_keyIncrement & 0x7FFF);
				float* const out = buffers[channel] + block * 0x20;
				const float before = history[-1];
				unsigned int word = adx->m_nibbles[0];
				out[0] = c1 * before + c2 * history[0] + scale * g_criAdxDec_NibbleValues[word >> 4 & 0xF];
				out[1] = scale * g_criAdxDec_NibbleValues[word & 0xF] + c2 * before + c1 * out[0];
				ADX_SAMPLE(2, word >> 0xC & 0xF);
				ADX_SAMPLE(3, word >> 8 & 0xF);
				ADX_SAMPLE(4, word >> 0x14 & 0xF);
				ADX_SAMPLE(5, word >> 0x10 & 0xF);
				ADX_SAMPLE(6, word >> 0x1C);
				ADX_SAMPLE(7, word >> 0x18 & 0xF);
				word = adx->m_nibbles[1];
				ADX_WORD(8, word);
				word = adx->m_nibbles[2];
				ADX_WORD(0x10, word);
				word = adx->m_nibbles[3];
				ADX_WORD(0x18, word);
				data += 0x12;
				history[-1] = out[0x1F] + 1.9074068e-06f;
				history[0] = out[0x1E] + 1.9074068e-06f;
				history += 2;
			}
		}
	ended:
		*used = core->m_channels * block * 0x12;
		return static_cast<int>(block << 5);
	}

	void criAdxDecCore_Reset(void* core)
	{
		memset(core, 0, 0x6C);
	}

	void criAdxDecCore_SetNumChan(CriAdxDecCore* core, char channels)
	{
		core->m_channels = channels;
	}

	void criAdxDecCore_SetEncryptionKey(CriAdxDecCore* core, short key, short multiplier, short increment)
	{
		core->m_key = key;
		core->m_keyMultiplier = multiplier;
		core->m_keyIncrement = increment;
	}

	// a channel's delay values, kept as shorts and as floats
	void criAdxDecCore_SetDlyVal(CriAdxDecCore* core, int channel, short first, short second)
	{
		core->m_delays[channel].m_first = first;
		core->m_delays[channel].m_second = second;
		core->m_history[channel].m_first = static_cast<float>(first / 32767.0);
		core->m_history[channel].m_second = static_cast<float>(second / 32767.0);
	}

	// the prediction coefficients for the cutoff frequency at the sampling rate
	void criAdxDecCore_SetCutoffFreqency(CriAdxDecCore* core, unsigned int cutoff, unsigned int rate)
	{
		const float root = static_cast<float>(sqrt(2.0));
		const float wave = static_cast<float>(cos(static_cast<double>(static_cast<float>(cutoff) * 6.2831855f / static_cast<float>(rate))));  // the double cos (C library)
		const float a = root - wave;
		const float b = static_cast<float>(sqrt(2.0)) - 1.0f;
		const float c = static_cast<float>(sqrt(static_cast<double>((a + b) * (a - b))));
		const float d = (a - c) / b;
		core->m_coefficient1 = static_cast<short>((d + d) * 4096.0);
		core->m_coefficient2 = static_cast<short>(-d * d * 4096.0);
	}

	// the header's version and flags
	int criAdxDec_DecodeInfoVer(const unsigned char* data, unsigned int len, unsigned char* version, unsigned char* flags)
	{
		if (len < 0x14)
		{
			return -1;
		}
		if (static_cast<unsigned short>(data[0] << 8 | data[1]) != 0x8000)
		{
			return -2;
		}
		if (static_cast<short>(static_cast<unsigned short>((reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) >> 8 | (reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) << 8)) < 0x10)
		{
			return -1;
		}
		*version = data[0x12];
		*flags = data[0x13];
		return 0;
	}

	// the header's basic information: the data's offset, the encoding, the bits per sample, the block
	// size, the channels, the rate, the samples, the samples per block
	int criAdxDec_DecodeBasicInfo(const unsigned char* data, unsigned int len, short* offset, unsigned char* encoding, char* bits, char* blockSize, char* channels, unsigned int* rate, unsigned int* samples, int* samplesPerBlock)
	{
		if (len < 0x10)
		{
			return -1;
		}
		if (static_cast<unsigned short>(data[0] << 8 | data[1]) != 0x8000)
		{
			return -2;
		}
		*offset = static_cast<short>((data[2] << 8 | data[3]) + 4);
		*encoding = data[4];
		*blockSize = static_cast<char>(data[5]);
		*bits = static_cast<char>(data[6]);
		*channels = data[7];
		*rate = static_cast<unsigned int>(data[8] << 24 | data[9] << 16 | data[10] << 8 | data[0xB]);
		*samples = static_cast<unsigned int>(data[0xC] << 24 | data[0xD] << 16 | data[0xE] << 8 | data[0xF]);
		if (*bits == 0)
		{
			*samplesPerBlock = 0;
		}
		else
		{
			*samplesPerBlock = (*blockSize * 8 - 0x10) / *bits;
		}
		return 0;
	}

	// the delay values of each channel (version 4 headers; none before)
	int criAdxDec_DecodeInfoInitialDelay(const unsigned char* data, unsigned int len, unsigned short* first, unsigned short* second)
	{
		unsigned char version;
		unsigned char flags;
		int result = criAdxDec_DecodeInfoVer(data, len, &version, &flags);
		if (result >= 0)
		{
			if (version >= 4)
			{
				if (static_cast<short>(static_cast<unsigned short>((reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) >> 8 | (reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) << 8)) < 0x1C)
				{
					return -1;
				}
				const CriAdxFileHeader* const file = reinterpret_cast<const CriAdxFileHeader*>(data);
				first[0] = static_cast<unsigned short>(file->m_delays[0].m_first >> 8 | file->m_delays[0].m_first << 8);
				second[0] = static_cast<unsigned short>(file->m_delays[0].m_second >> 8 | file->m_delays[0].m_second << 8);
				first[1] = static_cast<unsigned short>(file->m_delays[1].m_first >> 8 | file->m_delays[1].m_first << 8);
				second[1] = static_cast<unsigned short>(file->m_delays[1].m_second >> 8 | file->m_delays[1].m_second << 8);
				const unsigned int channels = static_cast<unsigned int>(static_cast<signed char>(data[7]));
				if (channels >= 3)
				{
					for (unsigned int i = 2; i < channels; ++i)
					{
						first[i] = static_cast<unsigned short>(file->m_delays[i].m_first >> 8 | file->m_delays[i].m_first << 8);
						second[i] = static_cast<unsigned short>(file->m_delays[i].m_second >> 8 | file->m_delays[i].m_second << 8);
					}
				}
			}
			else
			{
				second[1] = 0;
				first[1] = 0;
				second[0] = 0;
				first[0] = 0;
			}
			result = 0;
		}
		return result;
	}

	// the loop information: the alignment, whether it loops, its type, its start and end samples and
	// bytes
	int criAdxDec_DecodeInfoLoop(const unsigned char* data, unsigned int len, unsigned int* alignment, unsigned short* loops, unsigned short* type, unsigned int* startSample, unsigned int* startByte, unsigned int* endSample, unsigned int* endByte)
	{
		*loops = 0;
		unsigned char version;
		unsigned char flags;
		const int result = criAdxDec_DecodeInfoVer(data, len, &version, &flags);
		if (result < 0)
		{
			return result;
		}
		unsigned int needed = 0x30;
		if (version == 4)
		{
			needed = 0x3C;
			if (data[7] >= 3)
			{
				needed = static_cast<signed char>(data[7]) * 4 + 0x34;
			}
		}
		if (len < needed || static_cast<unsigned int>(static_cast<short>(static_cast<unsigned short>((reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) >> 8 | (reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) << 8))) < needed - 4)
		{
			return -1;
		}
		int at = 0x14;
		if (version == 4)
		{
			at = 0x20;
		}
		*alignment = static_cast<short>(static_cast<unsigned short>((*reinterpret_cast<const unsigned short*>(data + at)) >> 8 | (*reinterpret_cast<const unsigned short*>(data + at)) << 8));
		at += 2;
		const unsigned short looping = static_cast<unsigned short>((*reinterpret_cast<const unsigned short*>(data + at)) >> 8 | (*reinterpret_cast<const unsigned short*>(data + at)) << 8);
		*loops = looping;
		if (looping != 1)
		{
			return -2;
		}
		at += 4;
		*type = static_cast<unsigned short>((*reinterpret_cast<const unsigned short*>(data + at)) >> 8 | (*reinterpret_cast<const unsigned short*>(data + at)) << 8);
		at += 2;
		*startSample = ((*reinterpret_cast<const unsigned int*>(data + at)) << 0x10 | (*reinterpret_cast<const unsigned int*>(data + at)) & 0xFF00) << 8 | (*reinterpret_cast<const unsigned int*>(data + at)) >> 0x18 | ((*reinterpret_cast<const unsigned int*>(data + at)) >> 0x10 & 0xFF) << 8;
		at += 4;
		*startByte = ((*reinterpret_cast<const unsigned int*>(data + at)) << 0x10 | (*reinterpret_cast<const unsigned int*>(data + at)) & 0xFF00) << 8 | (*reinterpret_cast<const unsigned int*>(data + at)) >> 0x18 | ((*reinterpret_cast<const unsigned int*>(data + at)) >> 0x10 & 0xFF) << 8;
		at += 4;
		*endSample = ((*reinterpret_cast<const unsigned int*>(data + at)) << 0x10 | (*reinterpret_cast<const unsigned int*>(data + at)) & 0xFF00) << 8 | (*reinterpret_cast<const unsigned int*>(data + at)) >> 0x18 | ((*reinterpret_cast<const unsigned int*>(data + at)) >> 0x10 & 0xFF) << 8;
		at += 4;
		*endByte = ((*reinterpret_cast<const unsigned int*>(data + at)) << 0x10 | (*reinterpret_cast<const unsigned int*>(data + at)) & 0xFF00) << 8 | (*reinterpret_cast<const unsigned int*>(data + at)) >> 0x18 | ((*reinterpret_cast<const unsigned int*>(data + at)) >> 0x10 & 0xFF) << 8;
		return 0;
	}

	// the AINF block after the loop information: its size, its 16-byte data and three values
	int criAdxDec_DecodeInfoAinf(const unsigned char* data, unsigned int len, unsigned int* size, void* info, unsigned short* volume, unsigned short* pan)
	{
		*size = 0;
		unsigned char version;
		unsigned char flags;
		int result = criAdxDec_DecodeInfoVer(data, len, &version, &flags);
		if (-1 < result)
		{
			unsigned int needed = 0x3C;
			if (version == 4)
			{
				needed = 0x48;
				if (2 < data[7])
				{
					needed = static_cast<signed char>(data[7]) * 4 + 0x40;
				}
			}
			if (len < needed || static_cast<unsigned int>(static_cast<short>(static_cast<unsigned short>((reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) >> 8 | (reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) << 8))) < needed - 4)
			{
				result = -1;
			}
			else
			{
				int at = 0x14;
				if (version == 4)
				{
					at = 0x20;
					if (2 < data[7])
					{
						at = static_cast<signed char>(data[7]) * 4 + 0x18;
					}
				}
				const unsigned short looping = *reinterpret_cast<const unsigned short*>(data + at + 2);
				int block = at + 4;
				if (looping >> 8 != 0 || (looping & 0xFF) != 0)
				{
					block = at + 0x18;
				}
				const unsigned char* const ainf = data + block;
				if ((ainf[0] << 24 | ainf[1] << 16 | ainf[2] << 8 | ainf[3]) == 0x41494E46)
				{
					*size = ((*reinterpret_cast<const unsigned int*>(data + block + 4)) << 0x10 | (*reinterpret_cast<const unsigned int*>(data + block + 4)) & 0xFF00) << 8 | (*reinterpret_cast<const unsigned int*>(data + block + 4)) >> 0x18 | ((*reinterpret_cast<const unsigned int*>(data + block + 4)) >> 0x10 & 0xFF) << 8;
					memcpy(info, data + block + 8, 0x10);
					*volume = static_cast<unsigned short>((*reinterpret_cast<const unsigned short*>(data + block + 0x18)) >> 8 | (*reinterpret_cast<const unsigned short*>(data + block + 0x18)) << 8);
					pan[0] = static_cast<unsigned short>((*reinterpret_cast<const unsigned short*>(data + block + 0x1C)) >> 8 | (*reinterpret_cast<const unsigned short*>(data + block + 0x1C)) << 8);
					pan[1] = static_cast<unsigned short>((*reinterpret_cast<const unsigned short*>(data + block + 0x1E)) >> 8 | (*reinterpret_cast<const unsigned short*>(data + block + 0x1E)) << 8);
					result = 0;
				}
				else
				{
					result = -2;
				}
			}
		}
		return result;
	}

	int criAdxDec_DecodeInfoExADPCM2(const unsigned char* data, int len, short* value)
	{
		if (len < 0x12)
		{
			return -1;
		}
		if (static_cast<unsigned short>(data[0] << 8 | data[1]) != 0x8000)
		{
			return -2;
		}
		if (static_cast<short>(static_cast<unsigned short>((reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) >> 8 | (reinterpret_cast<const CriAdxFileHeader*>(data)->m_headerSize) << 8)) < 0xE)
		{
			return -1;
		}
		*value = static_cast<unsigned short>((reinterpret_cast<const CriAdxFileHeader*>(data)->m_cutoff) >> 8 | (reinterpret_cast<const CriAdxFileHeader*>(data)->m_cutoff) << 8);
		return 0;
	}

	// the whole ADX header decoded into the decoder's header (0x74 bytes); the data's offset
	unsigned int criAdxDec_DecodeHeader(const unsigned char* data, unsigned int len, CriAdxHeader* header)
	{
		unsigned int offset = 0;
		g_criAdxDec_VersionString = "\nCRI ADX Decoder/PCx86 Ver.1.00.04 Build:Mar 12 2009 21:35:28\n\0Append: MSC1400\n";
		criAdxDec_DecodeInfoVer(data, len, &header->m_version, &header->m_flags);
		criAdxDec_DecodeBasicInfo(data, len, reinterpret_cast<short*>(&offset), &header->m_encoding, &header->m_bits, &header->m_blockSize, &header->m_channels, &header->m_rate, &header->m_samples, &header->m_samplesPerBlock);
		criAdxDec_DecodeInfoInitialDelay(data, len, header->m_delayFirst, header->m_delaySecond);
		criAdxDec_DecodeInfoLoop(data, len, &header->m_loopAlignment, &header->m_loops, &header->m_loopType, &header->m_loopStartSample, &header->m_loopStartByte, &header->m_loopEndSample, &header->m_loopEndByte);
		unsigned int ainf;
		criAdxDec_DecodeInfoAinf(data, len, &ainf, header->m_ainf, &header->m_volume, header->m_pan);
		criAdxDec_DecodeInfoExADPCM2(data, static_cast<int>(len), &header->m_cutoff);
		return offset & 0xFFFF;
	}
}  // extern "C"
