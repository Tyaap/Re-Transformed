// The match options are the bit fields of NetMatchOptions (m_options; see SumoNetMatchOptions.h):
// the ranked and party flags, the player, private and computer maximums, the level id and three
// level options, the count down (63 meaning none), the match and sub modes, the difficulty, the
// round count, number and progress, the random seed and the round state (signed).
#include "SlMemory/Common/SlMemory.h"
#include "HostState.h"
#include "NetMatchOptionsState.h"
#include "BitPacker.h"
#include "HostManager.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include <string.h>

namespace
{
	const unsigned int kNoCountDown = 63;

	const unsigned int kLobbyNameMax = 55;
}

namespace SumoNet
{
	unsigned int NetMatchOptionsState::GetMatchMode() const
	{
		return m_options.m_matchMode;
	}

	unsigned int NetMatchOptionsState::GetSubMatchMode() const
	{
		return m_options.m_subMatchMode;
	}

	unsigned int NetMatchOptionsState::GetPlayerMax() const
	{
		return m_options.m_playerMax;
	}

	unsigned int NetMatchOptionsState::GetPrivateMax() const
	{
		return m_options.m_privateMax;
	}

	unsigned int NetMatchOptionsState::GetComMax() const
	{
		return m_options.m_comMax;
	}

	int NetMatchOptionsState::GetRoundState() const
	{
		return m_options.m_roundState;
	}

	unsigned int NetMatchOptionsState::GetLevelId() const
	{
		return m_options.m_levelId;
	}

	unsigned int NetMatchOptionsState::GetLevelOption(int option) const
	{
		return (m_options.m_levelOptions >> (option * 8)) & 0xFF;
	}

	unsigned int NetMatchOptionsState::GetCountDown() const
	{
		const unsigned int countDown = m_options.m_countDown;
		if (countDown >= kNoCountDown)
		{
			return 0xFFFFFFFF;
		}
		return countDown;
	}

	unsigned int NetMatchOptionsState::GetDifficulty() const
	{
		return m_options.m_difficulty;
	}

	int NetMatchOptionsState::GetNumRounds() const
	{
		return m_options.m_numRounds;
	}

	unsigned int NetMatchOptionsState::GetRoundNum() const
	{
		return m_options.m_roundNum;
	}

	int NetMatchOptionsState::GetRoundProgress() const
	{
		return m_options.m_roundProgress;
	}

	// The rest of the options: construction, the setters (each logs the change and tells the host
	// manager which property changed: 1 party, 5 level id, 6 level options, 7 match mode, 8 sub mode,
	// 9 round state, 10 count down, 11 difficulty, 14 round progress, 15 random seed; the party and
	// match mode setters only when the state has a host manager), the packet forms (the whole state
	// as bit fields in a fixed order, a single property preceded by its 5-bit index) and the
	// checksum of every field and the lobby name (at most 0x37 characters).
	// Read uses NetInPacket::Read (the bit unpacker on the packet's data and position, then the
	// position advanced).
	NetMatchOptionsState::NetMatchOptionsState()
	{
		m_options.m_roundState = RoundState_Idle;
		m_options.m_levelOptions = 0;
		m_options.m_countDown = 0;
		m_options.m_matchMode = 0;
		m_options.m_subMatchMode = 0;
		m_options.m_difficulty = 0;
		m_options.m_numRounds = 0;
		m_options.m_roundNum = 0;
		m_options.m_roundProgress = 0;
		m_options.m_ranked = 0;
		m_options.m_party = 1;
		m_options.m_playerMax = 4;
		m_options.m_privateMax = 0;
		m_options.m_comMax = 0;
		m_options.m_levelId = 0;
		m_lobbyName[0] = '?';
		m_lobbyName[1] = '\0';
		m_options.m_randomSeed = 0;
	}

	NetMatchOptionsState::NetMatchOptionsState(bool ranked, bool party, unsigned int playerMax, unsigned int privateMax, unsigned int comMax,
		unsigned int levelId, unsigned int matchMode, unsigned int subMode, unsigned int numRounds,
		unsigned int difficulty, const char* lobbyName)
	{
		m_options.m_roundState = RoundState_Idle;
		m_options.m_randomSeed = 0;
		m_options.m_ranked = ranked;
		m_options.m_party = party;
		m_options.m_playerMax = playerMax;
		m_options.m_privateMax = privateMax;
		m_options.m_comMax = comMax;
		m_options.m_levelId = levelId;
		m_options.m_matchMode = matchMode;
		m_options.m_subMatchMode = subMode;
		m_options.m_difficulty = difficulty;
		m_options.m_numRounds = numRounds;
		m_options.m_roundNum = 0;
		m_options.m_roundProgress = 0;
		m_lobbyName[0] = '?';
		m_lobbyName[1] = '\0';
		m_options.m_levelOptions = 0;
		m_options.m_countDown = kNoCountDown;
		size_t length = strlen(lobbyName);
		if (static_cast<int>(length) >= 56)
		{
			length = kLobbyNameMax;
		}
		strncpy_s(m_lobbyName, 56, lobbyName, length);
		m_lobbyName[length] = '\0';
	}

	void NetMatchOptionsState::Write(SumoNet::NetOutPacket& packet) const
	{
		Write(packet, true);
	}

	void NetMatchOptionsState::Write(SumoNet::NetOutPacket& packet, bool countDown) const
	{
		const int length = static_cast<int>(strlen(m_lobbyName));
		packet.Write(m_options.m_ranked, 1);
		packet.Write(m_options.m_party, 1);
		packet.Write(m_options.m_matchMode, 6);
		packet.Write(m_options.m_subMatchMode, 8);
		packet.Write(m_options.m_playerMax, 4);
		packet.Write(m_options.m_privateMax, 4);
		packet.Write(m_options.m_comMax, 3);
		packet.Write(static_cast<unsigned int>(m_options.m_roundState), 3);
		packet.Write(m_options.m_levelId, 8);
		packet.Write(m_options.m_levelOptions, 24);
		if (countDown)
		{
			packet.Write(m_options.m_countDown, 6);
		}
		packet.Write(m_options.m_difficulty, 2);
		packet.Write(m_options.m_numRounds, 4);
		packet.Write(m_options.m_roundNum, 4);
		packet.Write(m_options.m_roundProgress, 7);
		packet.Write(static_cast<unsigned short>(m_options.m_randomSeed), 16);
		packet.Write(static_cast<unsigned int>(length), 6);
		for (int i = 0; length != 0 && i < length; ++i)
		{
			packet.Write(static_cast<unsigned char>(m_lobbyName[i]), 8);
		}
	}

	// A lobby name of a sent length (up to 63) into its buffer: what does not fit is read past and dropped
	static void ReadLobbyName(SumoNet::NetInPacket& packet, char (&name)[kLobbyNameMax + 1], unsigned int length)
	{
		const unsigned int kept = length < kLobbyNameMax ? length : kLobbyNameMax;
		packet.PeekString(name, static_cast<int>(kept));
		name[kept] = '\0';
		packet.DiscardBits(static_cast<int>(length * 8));
	}

	void NetMatchOptionsState::Read(SumoNet::NetInPacket& packet)
	{
		m_options.m_ranked = packet.Read(1);
		m_options.m_party = packet.Read(1);
		m_options.m_matchMode = packet.Read(6);
		m_options.m_subMatchMode = packet.Read(8);
		m_options.m_playerMax = packet.Read(4);
		m_options.m_privateMax = packet.Read(4);
		m_options.m_comMax = packet.Read(3);
		m_options.m_roundState = packet.Read(3);
		m_options.m_levelId = packet.Read(8);
		m_options.m_levelOptions = packet.Read(24);
		m_options.m_countDown = packet.Read(6);
		m_options.m_difficulty = packet.Read(2);
		m_options.m_numRounds = packet.Read(4);
		m_options.m_roundNum = packet.Read(4);
		m_options.m_roundProgress = packet.Read(7);
		m_options.m_randomSeed = static_cast<unsigned short>(packet.Read(16));
		const unsigned int length = packet.Read(6);
		ReadLobbyName(packet, m_lobbyName, length);
	}

	void NetMatchOptionsState::WriteProperty(unsigned int property, SumoNet::NetOutPacket& packet) const
	{
		packet.Write(property, 5);
		switch (property)
		{
		case kProperty_Ranked:
			packet.Write(m_options.m_ranked, 1);
			return;
		case kProperty_Party:
			packet.Write(m_options.m_party, 1);
			return;
		case kProperty_PlayerMax:
			packet.Write(m_options.m_playerMax, 4);
			return;
		case kProperty_PrivateMax:
			packet.Write(m_options.m_privateMax, 4);
			return;
		case kProperty_ComMax:
			packet.Write(m_options.m_comMax, 3);
			return;
		case kProperty_LevelId:
			packet.Write(m_options.m_levelId, 8);
			return;
		case kProperty_LevelOptions:
			packet.Write(m_options.m_levelOptions, 24);
			return;
		case kProperty_MatchMode:
			packet.Write(m_options.m_matchMode, 6);
			return;
		case kProperty_SubMatchMode:
			packet.Write(m_options.m_subMatchMode, 8);
			return;
		case kProperty_RoundState:
			packet.Write(static_cast<unsigned int>(m_options.m_roundState), 3);
			return;
		case kProperty_CountDown:
			packet.Write(m_options.m_countDown, 6);
			return;
		case kProperty_Difficulty:
			packet.Write(m_options.m_difficulty, 2);
			return;
		case kProperty_RoundNum:
			packet.Write(m_options.m_roundNum, 4);
			return;
		case kProperty_NumRounds:
			packet.Write(m_options.m_numRounds, 4);
			return;
		case kProperty_RoundProgress:
			packet.Write(m_options.m_roundProgress, 7);
			return;
		case kProperty_RandomSeed:
			packet.Write(static_cast<unsigned short>(m_options.m_randomSeed), 16);
			return;
		case kProperty_LobbyName:
		{
			const int length = static_cast<int>(strlen(m_lobbyName));
			packet.Write(static_cast<unsigned int>(length), 6);
			if (length != 0)
			{
				packet.WriteString(m_lobbyName, length);
			}
			return;
		}
		default:
			return;
		}
	}

	void NetMatchOptionsState::ReadProperty(SumoNet::NetInPacket& packet)
	{
		switch (packet.Read(5))
		{
		case kProperty_Ranked:
			m_options.m_ranked = packet.Read(1);
			return;
		case kProperty_Party:
			m_options.m_party = packet.Read(1);
			return;
		case kProperty_PlayerMax:
			m_options.m_playerMax = packet.Read(4);
			return;
		case kProperty_PrivateMax:
			m_options.m_privateMax = packet.Read(4);
			return;
		case kProperty_ComMax:
			m_options.m_comMax = packet.Read(3);
			return;
		case kProperty_LevelId:
			m_options.m_levelId = packet.Read(8);
			return;
		case kProperty_LevelOptions:
			m_options.m_levelOptions = packet.Read(24);
			return;
		case kProperty_MatchMode:
			m_options.m_matchMode = packet.Read(6);
			return;
		case kProperty_SubMatchMode:
			m_options.m_subMatchMode = packet.Read(8);
			return;
		case kProperty_RoundState:
			m_options.m_roundState = packet.Read(3);
			return;
		case kProperty_CountDown:
			m_options.m_countDown = packet.Read(6);
			return;
		case kProperty_Difficulty:
			m_options.m_difficulty = packet.Read(2);
			return;
		case kProperty_RoundNum:
			m_options.m_roundNum = packet.Read(4);
			return;
		case kProperty_NumRounds:
			m_options.m_numRounds = packet.Read(4);
			return;
		case kProperty_RoundProgress:
			m_options.m_roundProgress = packet.Read(7);
			return;
		case kProperty_RandomSeed:
			m_options.m_randomSeed = static_cast<unsigned short>(packet.Read(16));
			return;
		case kProperty_LobbyName:
		{
			const unsigned int length = packet.Read(6);
			if (length != 0)
			{
				ReadLobbyName(packet, m_lobbyName, length);
			}
			return;
		}
		default:
			return;
		}
	}

	void NetMatchOptionsState::SetParty(bool party)
	{
		if (m_options.m_party == static_cast<unsigned int>(party))
		{
			return;
		}
		m_options.m_party = party;
		if (m_pHostManager != 0)
		{
			RaceNetDebugPrintf("Options State Changed: Party = %s\n", party ? "true" : "false");
			m_pHostManager->StateChanged(kSlot, kProperty_Party, 0);
		}
	}

	void NetMatchOptionsState::SetMatchMode(unsigned int mode)
	{
		const unsigned int old = m_options.m_matchMode;
		m_options.m_matchMode = mode;
		if (old != mode && m_pHostManager != 0)
		{
			RaceNetDebugPrintf("Options State Changed: Match mode = %d\n", mode);
			m_pHostManager->StateChanged(kSlot, kProperty_MatchMode, 0);
		}
	}

	void NetMatchOptionsState::SetSubMatchMode(unsigned int mode)
	{
		const unsigned int old = m_options.m_subMatchMode;
		m_options.m_subMatchMode = mode;
		if (old != mode)
		{
			RaceNetDebugPrintf("Options State Changed: Sub match mode = %d\n", mode);
			m_pHostManager->StateChanged(kSlot, kProperty_SubMatchMode, 0);
		}
	}

	void NetMatchOptionsState::SetRoundState(int state)
	{
		const int old = m_options.m_roundState;
		m_options.m_roundState = state;
		if (old != state)
		{
			RaceNetDebugPrintf("Options State Changed: Round state = %d\n", state);
			m_pHostManager->StateChanged(kSlot, kProperty_RoundState, 0);
		}
	}

	void NetMatchOptionsState::SetLevelId(int level)
	{
		const unsigned int old = m_options.m_levelId;
		m_options.m_levelId = level;
		if (old != static_cast<unsigned int>(level))
		{
			RaceNetDebugPrintf("Options State Changed: Level Id = %d\n", level);
			m_pHostManager->StateChanged(kSlot, kProperty_LevelId, 0);
		}
	}

	void NetMatchOptionsState::SetLevelOptions(int a, int b, int c)
	{
		const unsigned int old = m_options.m_levelOptions;
		const unsigned int options = (static_cast<unsigned int>(c) << 8 | static_cast<unsigned int>(b)) << 8 | static_cast<unsigned int>(a);
		m_options.m_levelOptions = options;
		if (old != options)
		{
			RaceNetDebugPrintf("Options State Changed: Level options = %d, %d, %d\n", a, b, c);
			m_pHostManager->StateChanged(kSlot, kProperty_LevelOptions, 0);
		}
	}

	void NetMatchOptionsState::SetCountDown(int countDown)
	{
		const unsigned int old = m_options.m_countDown;
		if (countDown == -1)
		{
			m_options.m_countDown = kNoCountDown;
		}
		else
		{
			m_options.m_countDown = countDown;
		}
		if (old != static_cast<unsigned int>(countDown))
		{
			RaceNetDebugPrintf("Options State Changed: Count down = %d\n", countDown);
			m_pHostManager->StateChanged(kSlot, kProperty_CountDown, 0);
		}
	}

	void NetMatchOptionsState::SetDifficulty(int difficulty)
	{
		const unsigned int old = m_options.m_difficulty;
		m_options.m_difficulty = difficulty;
		if (old != static_cast<unsigned int>(difficulty))
		{
			RaceNetDebugPrintf("Options State Changed: Difficulty = %d\n", difficulty);
			m_pHostManager->StateChanged(kSlot, kProperty_Difficulty, 0);
		}
	}

	void NetMatchOptionsState::SetRoundProgress(int progress)
	{
		const unsigned int old = m_options.m_roundProgress;
		m_options.m_roundProgress = progress;
		if (old != static_cast<unsigned int>(progress))
		{
			RaceNetDebugPrintf("Options State Changed: Round progress = %d\n", progress);
			m_pHostManager->StateChanged(kSlot, kProperty_RoundProgress, 0);
		}
	}

	void NetMatchOptionsState::SetRandomSeed(unsigned short seed)
	{
		const unsigned short old = static_cast<unsigned short>(m_options.m_randomSeed);
		m_options.m_randomSeed = seed;
		if (old != seed)
		{
			RaceNetDebugPrintf("Options State Changed: Random seed = %d\n", seed);
			m_pHostManager->StateChanged(kSlot, kProperty_RandomSeed, 0);
		}
	}

	unsigned int NetMatchOptionsState::IsParty() const
	{
		return m_options.m_party;
	}

	unsigned short NetMatchOptionsState::GetRandomSeed() const
	{
		return static_cast<unsigned short>(m_options.m_randomSeed);
	}

	int NetMatchOptionsState::CalculateChecksum() const
	{
		int sum = m_options.m_roundState + static_cast<int>(m_options.m_countDown) + static_cast<int>(m_options.m_levelId) +
			static_cast<int>(m_options.m_subMatchMode) + static_cast<int>(m_options.m_privateMax) + static_cast<int>(m_options.m_comMax) +
			static_cast<int>(m_options.m_playerMax) + static_cast<int>(m_options.m_party) + static_cast<int>(m_options.m_roundNum) +
			static_cast<int>(m_options.m_numRounds) + static_cast<int>(m_options.m_difficulty) + static_cast<int>(m_options.m_ranked) +
			static_cast<int>(m_options.m_levelOptions) + static_cast<int>(m_options.m_matchMode) +
			static_cast<int>(static_cast<unsigned short>(m_options.m_randomSeed));
		for (unsigned int i = 0; i < 56 && m_lobbyName[i] != '\0'; ++i)
		{
			sum += m_lobbyName[i];
		}
		return sum;
	}
}
