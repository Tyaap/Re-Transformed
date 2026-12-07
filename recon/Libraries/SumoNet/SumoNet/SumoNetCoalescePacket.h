#pragma once
// SumoNet::NetCoalescePacket / NetOutCoalescePacket (hand-written): the packets for one machine gathered into one datagram. Each is a 6 bit type, a 2 bit
// size class, its length in that class's bits (above the smaller classes' range), then its data;
// voice data follows byte-aligned. The datagram is a 16 bit payload size, then the payload. Layout
// from the code (1200 bytes); names from the original's symbols.
#include "BitPacker.h"
#include "NetOutPacket.h"
#include "NetInPacket.h"

namespace SumoNet { class NetOutCoalescePacket; }

namespace SumoNet
{
	class NetCoalescePacket
	{
	public:
		enum
		{
			NUM_SIZE_CLASSES = 4
		};

		// the length bits of each size class
		static const unsigned char SIZE_BITS[NUM_SIZE_CLASSES]; // 0x00A61E38

		// the longest packet (bits) a size class holds: each class counts on from the one below
		static int GetMaxSize(int sizeClass);                   // 0x0047B3E0
	};

	// a received packet (console build: SumoNetInCoalescePacket.cpp): a 16-bit length, the game data (the
	// packet itself, its sub-packets taken off by RemovePacket) and the voice data behind it (m_voice)
	class NetInCoalescePacket : public SumoNet::NetInPacket
	{
	public:
		NetInCoalescePacket(const unsigned char* data, int size);  // 0x00480180
		bool RemovePacket(int& type, SumoNet::NetInPacket& packet);  // 0x004801F0
		// in line only (console build names)
		void Discard() { DiscardBits(GetBitsLeft()); }
		bool GetVoicePacket(SumoNet::NetInPacket& packet) const { packet = m_voice; return packet.GetBitsLeft() != 0; }

		SumoNet::NetInPacket m_voice;  // +0x10
	};

	class NetOutCoalescePacket
	{
	public:
		enum
		{
			MAX_BYTES = 1200,
			HEADER_BYTES = 2
		};

		// the header at the start of the buffer, the packets after it; nothing gathered yet
		NetOutCoalescePacket() : m_header(m_buffer, HEADER_BYTES), m_payload(m_buffer + HEADER_BYTES, MAX_BYTES - HEADER_BYTES)
		{
			NetOutPacket& header = m_header;
			header.Write(0u, 16);
		}

		~NetOutCoalescePacket() {}                              // 0x0047B460 (in EAX)

		bool AddPacket(int type, const NetOutPacket& packet);   // 0x0047B480
		static int GetPacketHeaderSize(int bits);               // 0x0047B590
		bool AddVoicePacket(const NetOutPacket& packet);        // 0x0047B630

		// nothing gathered: a zero size in the header and an empty payload
		void Reset()
		{
			NetOutPacket& header = m_header;
			m_header.Reset();
			header.Write(0u, 16);
			m_payload.Reset();
		}

		// the header holds the size of the packets and the voice data after them
		int GetVoiceByteSize() const
		{
			unsigned int size;
			BitPacker::UnPackBits(&size, 16, m_header.m_pData, 0);
			return static_cast<int>(size) - static_cast<int>(m_payload.GetByteSize());
		}

		int GetPayloadBitSize() const
		{
			return m_payload.m_bitPos + GetVoiceByteSize() * 8;
		}

		unsigned char m_buffer[MAX_BYTES];
		NetOutPacket m_header;                                  // +0x4B0: the payload size
		NetOutPacket m_payload;                                 // +0x4C0
	};
}
