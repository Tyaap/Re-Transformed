#pragma once
// SumoNet::NetPartyState (hand-written; the generator includes it for the class): the party's
// shared state (NetParty): up to four players (NetPartyState::PlayerData: an address and an id),
// their count, the host block (a flag and 8 address bytes) and the callbacks that hear about added and
// removed players. Layout from the code; class, method and callback signatures from the original's
// symbols (RegisterPlayerAddCallback / RegisterPlayerRemoveCallback); the member names are
// descriptive. Not verified against the running game.
#include "HostState.h"
#include "SumoNetAddr.h"
#include "SumoNetMatchId.h"

namespace SumoNet
{
	class NetInPacket;
	class NetOutPacket;

	class NetPartyState : public SumoNet::HostState
	{
	public:
		// NetParty's state slot and the property numbers. Guessed: the names.
		enum
		{
			kSlot = 0,
			kProperty_Add = 0,
			kProperty_Remove = 1,
			kProperty_Match = 2
		};

		enum
		{
			MAX_PLAYERS = 4
		};

		typedef void (*PlayerAddFn)(const SumoNet::NetAddr& address, const int& id, void* data);
		typedef void (*PlayerRemoveFn)(const int& id, void* data);

		// a party member
		struct PlayerData
		{
			PlayerData();                               // 0x004891D0 (empty, folded with other empty constructors)
			~PlayerData();                              // 0x0075B850 (empty, folded with other empty functions)

			SumoNet::NetAddr m_address;               // +0x00
			int m_id;                                   // +0x10
			unsigned char m_pad14[4];
		};

		NetPartyState();                                                            // inlined in NetParty's constructor
		virtual void Write(SumoNet::NetOutPacket& packet) const override;         // 0x004894B0
		virtual void Read(SumoNet::NetInPacket& packet) override;                 // 0x00489560
		virtual void WriteProperty(unsigned int property, SumoNet::NetOutPacket& packet) const override;   // 0x0047E280 (folded)
		virtual void ReadProperty(SumoNet::NetInPacket& packet) override;         // 0x004896D0
		virtual int CalculateChecksum() const override;                             // 0x00489830

		void AddPlayer(const SumoNet::NetAddr& address, const int& id);           // 0x004891E0
		void AddPlayerToParty(const SumoNet::NetAddr& address, const int& id);    // 0x004893C0
		void RemovePlayerFromParty(const int& id);                                  // 0x00489430
		void SetMatch(const SumoNet::NetMatchId& match);                                        // 0x004892D0

		unsigned int m_numPlayers;                      // +0x08
		unsigned char m_padC[4];
		PlayerData m_players[MAX_PLAYERS];              // +0x10
		unsigned char m_hasMatch;                       // +0x70
		unsigned char m_pad71[7];
		SumoNet::NetMatchId m_matchId;                    // +0x78
		PlayerAddFn m_onPlayerAdded;                    // +0x80
		void* m_onPlayerAddedData;                      // +0x84
		PlayerRemoveFn m_onPlayerRemoved;               // +0x88
		void* m_onPlayerRemovedData;                    // +0x8C
	};
}
