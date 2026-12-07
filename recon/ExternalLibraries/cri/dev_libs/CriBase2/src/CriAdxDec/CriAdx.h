#pragma once
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriSj/CriSjObjects.h"
#include <stddef.h>
class _criheap_struct;
// Hand-written. The CRI ADX decoder (cri_adxdec.cpp) and the movie player's ADX audio decoder
// (cri_adec.cpp). C linkage.

// the start of an ADX stream's header as stored (big-endian): 0x8000, the header's size (after
// these four bytes), the encoding, the block size, the bits per sample, the channels, the rate,
// the samples, the cutoff frequency, the version and flags, then (version 4) the delay values of
// each channel
struct CriAdxFileHeader
{
	unsigned short m_signature;
	unsigned short m_headerSize;
	unsigned char m_encoding;
	unsigned char m_blockSize;
	unsigned char m_bits;
	unsigned char m_channels;
	unsigned int m_rate;
	unsigned int m_samples;
	unsigned short m_cutoff;
	unsigned char m_version;
	unsigned char m_flags;
	unsigned char m_unknown14[4];
	struct
	{
		unsigned short m_first;
		unsigned short m_second;
	} m_delays[8];
};

// a block of one channel (18 bytes): its scale (big-endian), then 32 4-bit samples
// packed: the ADX stream block is 18 bytes and its sample words sit at +2 (no natural layout)
#pragma pack(push, 1)
struct CriAdxBlock
{
	unsigned char m_scale[2];
	unsigned int m_nibbles[4];
};
#pragma pack(pop)

// the decoder core (0x6C bytes): the channels, the encryption key (the key, its multiplier, its
// increment), the prediction coefficients (4.12 fixed point), the delay values per channel and
// the float history per channel
struct CriAdxDecCore
{
	unsigned char m_channels;
	unsigned char m_unused1;
	unsigned short m_key;
	short m_keyMultiplier;
	short m_keyIncrement;
	short m_coefficient1;
	short m_coefficient2;
	struct
	{
		short m_first;
		short m_second;
	} m_delays[8];
	struct
	{
		float m_first;
		float m_second;
	} m_history[8];
};

// an ADX header as criAdxDec_DecodeHeader decodes it (0x74 bytes): the version and flags, the
// basic information, the cutoff, the delay values, the loop, the AINF block
struct CriAdxHeader
{
	unsigned char m_version;
	unsigned char m_flags;
	unsigned char m_encoding;
	char m_bits;
	char m_blockSize;
	char m_channels;
	unsigned char m_unused6[2];
	unsigned int m_rate;
	unsigned int m_samples;
	int m_samplesPerBlock;
	short m_cutoff;
	unsigned short m_delayFirst[8];
	unsigned short m_delaySecond[8];
	unsigned char m_unused36[2];
	unsigned int m_loopAlignment;
	unsigned short m_loops;
	unsigned short m_loopType;
	unsigned int m_loopStartSample;
	unsigned int m_loopStartByte;
	unsigned int m_loopEndSample;
	unsigned int m_loopEndByte;
	unsigned char m_ainf[0x10];
	unsigned short m_volume;
	unsigned short m_pan[2];
	unsigned char m_unused66[0xE];
};

// the movie player's ADX decoder (0x104 bytes): the heap, the input ended, the status (1 waiting
// for the header, 2 decoding, 3 ended), the input joint, the output joints (one per channel), the
// header, the decoder core, float output, a sample's size, the samples decoded
struct CriAdec
{
	_criheap_struct* m_heap;
	unsigned char m_unused4[4];
	int m_inputEnded;
	unsigned char m_status;
	unsigned char m_unusedD[3];
	CriSjObject* m_input;
	CriSjObject** m_outputs;
	CriAdxHeader m_header;
	CriAdxDecCore m_core;
	int m_floatOutput;
	int m_sampleSize;
	unsigned int m_samplesDecoded;
};
