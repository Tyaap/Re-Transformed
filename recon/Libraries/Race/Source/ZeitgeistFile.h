#pragma once
// Hand-written. A packed ghost recording (Zeitgeist::Compress / Zeitgeist::Decompress in
// SpectreService.cpp): this 0x28-byte header, then the zipped records - per sample a
// ZeitgeistPackedSample, then per drive-mode change one word (kind in the low 3 bits, time in
// the 29 above it).

struct ZeitgeistFileHeader
{
	int m_numEvents;                // +0x0
	int m_numSamples;               // +0x4
	unsigned int m_compressedSize;  // +0x8
	unsigned int m_rawSize;         // +0xC
	unsigned int m_characterHash;   // +0x10
	unsigned int m_packedRate;      // +0x14 (29 bits, 0..600)
	unsigned int m_packedLength;    // +0x18 (29 bits, 0..600)
	unsigned int m_reserved[2];     // +0x1C (never written)
	unsigned char m_bigEndian;      // +0x24
	unsigned char m_pad[3];         // +0x25
};

struct ZeitgeistPackedSample
{
	int m_direction;                // +0x0 (32-bit compressed direction)
	int m_rotation;                 // +0x4 (29-bit compressed quaternion)
	unsigned short m_length;        // +0x8 (16 bits, 0..5000)
	unsigned short m_pad;           // +0xA
};
