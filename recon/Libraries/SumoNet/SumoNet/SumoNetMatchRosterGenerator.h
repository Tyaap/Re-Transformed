#pragma once
// SumoNet::NetMatchRosterGenerator (hand-written; the generator includes it for the class): the
// host's builder of the race roster from the setup state, the character roster and the computer
// player limit. It sits in the match (0x60 bytes). Names from the original's symbols
// (SumoNetMatchRosterGenerator.cpp: Init(NetMatch*, NetMatchSetupState*, unsigned, unsigned,
// CoOpType, bool), SetCharRoster, SetMaxComs, IsInitialised); the two counts and the flag are
// descriptive. Init is part of NetMatch_EnterLobby and the setters of NetMatch.
#include "SumoNetCharacter.h"
#include <string.h>

namespace SumoNet
{
	class NetMatch;
	class NetMatchSetupState;
	class NetMatchPeer;

	class NetMatchRosterGenerator
	{
	public:
		enum
		{
			MAX_ROSTER = 0x44
		};

		// nothing yet: no match, no characters, the first roster flag set
		NetMatchRosterGenerator() : m_pMatch(0), m_maxPlayers(0), m_maxHumans(0), m_playersPerTeam(0), m_numRosterChars(0), m_maxComs(0), m_rosterExtra(-1)
		{
			m_coOpType = 0;
			m_flag = 1;
			memset(m_rosterChars, 0, 0x41);
		}

		void Init(NetMatch* match, NetMatchSetupState* setupState, unsigned int maxPlayers, unsigned int maxHumans, int coOpType, bool flag)
		{
			m_maxPlayers = static_cast<unsigned char>(maxPlayers);
			m_maxHumans = static_cast<unsigned char>(maxHumans);
			m_coOpType = coOpType;
			m_flag = flag;
			m_pMatch = match;
			m_pSetupState = setupState;
			m_playersPerTeam = 1;
		}

		void SetCharRoster(const void* roster, unsigned int size, int extra)
		{
			m_numRosterChars = static_cast<unsigned char>(size);
			memcpy(m_rosterChars, roster, size);
			m_rosterExtra = extra;
		}

		void SetMaxComs(int maxComs) { m_maxComs = maxComs; }
		// no match, no players, the first roster flag set again (the setup state is kept)
		void Reset()
		{
			m_coOpType = 0;
			m_flag = 1;
			m_pMatch = 0;
			m_maxPlayers = 0;
			m_maxHumans = 0;
			m_playersPerTeam = 0;
			m_numRosterChars = 0;
			m_maxComs = 0;
			m_rosterExtra = -1;
		}
		void UpdateHumanCharacters();                       // 0x0047CE90 (this on the stack)
		void GenerateRoster(bool force);                    // 0x0047C800
		void ClearErroneousSlots(bool force);               // 0x0047C9D0
		bool FindPlayerSpace(const NetMatchPeer* peer, int index, int& slot, int& localUser, bool anyCharacter) const;  // 0x0047C870
		void ForceUnselectedHumans();                       // 0x0047D180
		void AddHumanPlayers();                             // 0x0047CF90
		void AddComPlayers();                               // 0x0047D350
		void SortPlayers();                                 // 0x0047D4B0
		int GetNumComsInSetup() const;                      // 0x0047D880
		bool FindFreeSlot(int& slot, int& localUser) const;  // 0x0047D780 (this on the stack, localUser in EDX)
		bool FindCharacterInSetup(const SumoNet::NetCharacter& character, int& slot, int& localUser) const;   // 0x0047D6F0
		// the roster characters not in the setup (with includeComs also those computers hold) that the peer
		// has unlocked, shuffled; this in EAX
		void GetFreeCharacters(const NetMatchPeer* peer, bool includeComs, const NetCharacter** characters, int* count) const;   // 0x0047D8F0
		void SetUsedFlagOnce(bool* used, const SumoNet::NetCharacter& character) const;   // 0x0047D6A0 (this in EDI)

		NetMatch* m_pMatch;                                 // +0x00
		NetMatchSetupState* m_pSetupState;                  // +0x04
		unsigned int m_coOpType : 8;                        // +0x08
		unsigned int m_flag : 1;
		unsigned char m_maxPlayers;                         // +0x0C
		unsigned char m_maxHumans;                          // +0x0D
		unsigned char m_playersPerTeam;                     // +0x0E the columns of the setup, always 1
		unsigned char m_numRosterChars;                     // +0x0F
		SumoNet::NetCharacter m_rosterChars[MAX_ROSTER];  // +0x10
		int m_maxComs;                                      // +0x54
		int m_rosterExtra;                                  // +0x58
		unsigned char m_pad5C[4];
	};
}
