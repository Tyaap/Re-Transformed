#pragma once
// SumoNet::NetCharacter (hand-written; the generator includes it for the class): a player's
// character, one byte: the initialised bit and the player id (bitfields, compared one after
// the other by operator==). The byte is also written and read whole (m_data). Names from the original's
// symbols (SumoNetCharacter.cpp: IsInitialised, operator==, GetPlayerId, SetPlayerId, Read); the
// member names are descriptive. Not verified against the running game.

namespace SumoNet
{
	class NetInPacket;
	class NetOutPacket;

	class NetCharacter
	{
	public:
		NetCharacter();                                     // 0x004891D0
		void Read(SumoNet::NetInPacket* packet);          // 0x00478050
		void Write(SumoNet::NetOutPacket* packet) const;  // in line only (console build: NetCharacter::Write)
		int GetPlayerId() const;                            // 0x004780B0
		void SetPlayerId(int playerId);                     // 0x004780C0

		bool IsInitialised() const { return m_initialised; }
		bool operator==(const NetCharacter& other) const;   // 0x00478020

		union
		{
			unsigned char m_data;                           // +0x0 the whole byte
			struct
			{
				unsigned char m_initialised : 1;            // bit 0
				unsigned char m_playerId : 7;               // bits 1-7
			};
		};
	};
}
