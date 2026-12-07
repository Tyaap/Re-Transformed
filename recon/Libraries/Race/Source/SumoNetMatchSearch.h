#pragma once
// Hand-written (docs/Overrides.csv: hand;SumoNet::NetMatchSearch): the generated layout plus the
// search filters' type and the bit at +0x15B9 (field rows cannot hold bitfields).
// Not verified against the running game.
#include "Libraries/SumoNet/SumoNet/NetLocals.h"
#include "Libraries/SumoNet/SumoNet/NetSocket.h"
#include "Libraries/SumoNet/SumoNet/SumoNetCharacter.h"
#include "SumoNetMatchFound.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSteamLobbyBrowser.h"

namespace SumoNet { class NetMatchSearch; }

namespace SumoNet {
	class NetMatchesBlocked;

	// what a match search looks for: flag bits (Network_StartGameSearch sets bits 0, 8, 10 and a
	// value in bits 0-7).
	struct NetMatchFilters
	{
		union
		{
			unsigned int m_bits;        // +0x0
			unsigned char m_value;      // +0x0 bits 0-7
			struct
			{
				unsigned int : 8;
				unsigned int m_flags : 11;  // bits 8-18
			};
			struct
			{
				unsigned int m_any : 1;     // bit 0 (the test bed's quick match sets it, clearing 1-7)
				unsigned int m_mode : 7;    // bits 1-7
			};
		};
	};

	// one of the search's ten slots nobody reads on PC (original: part of the NEX search); built with
	// the character constructor, its destructor is empty
	class NetMatchSearchSlot
	{
	public:
		NetMatchSearchSlot() {}
		~NetMatchSearchSlot();                                                  // 0x0075B850 (folded)

		SumoNet::NetCharacter m_character;                                    // +0x0
		unsigned char m_rest[0x17];                                             // +0x1
	};

	class NetMatchSearch
	{
	public:
		// the search's steps (Update): 4 is the end, a failure goes there at once; guessed names
		enum State
		{
			State_Idle = 0,
			State_Searching = 1,
			State_Reading = 2,
			State_Qos = 3,
			State_Done = 4
		};

		NetMatchSearch();                                                       // 0x004866E0
		~NetMatchSearch();                                                      // 0x00486830
		void Reset();                                                           // 0x00486910
		bool IsSearching() const;                                               // 0x00486E20
		int GetFoundNum() const;                                                // 0x0048A6C0
		const SumoNet::NetMatchFound* GetMatchFound(int) const;               // 0x0048A6D0
		// copies the search's parameters and empties the found list (filters in EAX, this on the stack)
		void InitCommon(const SumoNet::NetMatchFilters& filters, const SumoNet::NetMatchOptionsState& optionsState,
			const SumoNet::NetLocals& locals, const SumoNet::NetMatchesBlocked* pBlocked, bool primary);   // 0x0048A6F0
		// the search with no filters and default options (this in EAX, locals in EDX)
		void InitDefaults(const SumoNet::NetLocals& locals);                  // 0x0048A740
		void AddMatchFound(const SumoNet::NetMatchFound& found);              // 0x0048A830
		// the packet arrives in ESI and the match in EDI
		static void ReadQosPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchFound& found);   // 0x0048A7A0
		// the found list takes the order of the pointers (this on the stack)
		void ReorderMatchesFound(SumoNet::NetMatchFound** order);             // 0x0048A950
		void WeightedSort(void (*sort)(SumoNet::NetMatchFound**, unsigned int));   // 0x0048AA70
		// the lobbies of the options' match mode are asked for (a search under way or without
		// somebody to play is an error)
		void Search(const SumoNet::NetMatchFilters& filters, const SumoNet::NetMatchOptionsState& options,
			const SumoNet::NetLocals& locals, const SumoNet::NetMatchesBlocked* pBlocked, bool primary);   // 0x00486960
		// the one lobby of a match id is asked for
		void Search(const SumoNet::NetMatchId& id, const SumoNet::NetLocals& locals);   // 0x00486A70
		// (this in EAX)
		void Update();                                                          // 0x00486B70
		// (these two take this on the stack) the lobbies not read yet become matches found
		void ReadLobbies();                                                     // 0x00486C20
		// the matches found get their quality of service again from the lobbies' new data
		void UpdateFoundQos();                                                  // 0x00486D60

		SumoNet::NetMatchFilters m_filters; // +0x0
		SumoNet::NetMatchOptionsState m_optionsState; // +0x4
		char m_unknown54[0x4];
		SumoNet::NetLocals m_locals; // +0x58
		const SumoNet::NetMatchesBlocked* m_pBlocked; // +0x160
		char m_unknown164[0x4];
		SumoNet::NetMatchFound m_found[50]; // +0x168
		unsigned char m_foundCount; // +0x15B8
		unsigned char m_primary : 1; // +0x15B9 bit 0: InitCommon's bool, Network_StartGameSearch's primary (Guessed: the name)
		char m_pad15BA[0x2];
		char m_unknown15BC[0x4];
		SumoNet::NetSteamLobbyBrowser m_lobbyBrowser; // +0x15C0
		unsigned int m_lobbiesRead; // +0x1610
		int m_state; // +0x1614
		unsigned char m_flags; // +0x1618
		char m_pad1619[0x3];
		unsigned int m_searchStartMs; // +0x161C
		SumoNet::NetSocket m_socket0; // +0x1620
		int m_searchState; // +0x1654
		unsigned char m_hasResults; // +0x1658 only cleared
		char m_pad1659[0x3];
		char m_unknown165C[0x4];
		SumoNet::NetMatchSearchSlot m_results[10]; // +0x1660 only cleared
		char m_unknown1750[0x4];
		SumoNet::NetSocket m_socket1; // +0x1754
	};
}
