#pragma once
// SumoNet::NetCharacter: a player's character, one byte: the initialised bit and the player id. The byte is also
// written and read whole (m_data).

namespace SumoNet
{
	class NetInPacket;
	class NetOutPacket;

	class NetCharacter
	{
	public:
		// m_data: the fields as masks. Guessed: the names.
		enum
		{
			kCharacter_Initialised = 0x1,
			kCharacter_IdMask = 0xFE
		};

		NetCharacter();  // 0x004891D0
		void Read(SumoNet::NetInPacket* packet);  // 0x00478050
		void Write(SumoNet::NetOutPacket* packet) const;
		int GetPlayerId() const;  // 0x004780B0
		void SetPlayerId(int playerId);  // 0x004780C0

		bool IsInitialised() const { return m_initialised; }
		bool operator==(const NetCharacter& other) const;  // 0x00478020

		union
		{
			unsigned char m_data; // +0x0 the whole byte
			struct
			{
				unsigned char m_initialised : 1;            // bit 0
				unsigned char m_playerId : 7;               // bits 1-7
			};
		};
	};
}
