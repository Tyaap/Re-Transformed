// Identifiers that are not from the matched symbols
// (m_iVote, m_iScore, m_stickers, the k* constants, parameter names) are
// descriptive guesses; read_rankstats and the write_* functions are the console build's names. Of the five rank statistics only the first is known (the rank, averaged by
// NetMatch::GetAverageRank); the rest are known by their order and widths in the packet.
#include "SlMemory/Common/SlMemory.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "NetMatchPlayer.h"

namespace SumoNet
{
	namespace
	{
		// bits each rank statistic takes in a packet
		const int kRankStat0Bits = 24;
		const int kRankStat1Bits = 32;
		const int kRankStat2Bits = 16;
		const int kRankStat3Bits = 16;
		const int kRankStat4Bits = 16;

		const int kVoteBits = 2;
		const int kScoreBits = 16;
		const int kNumStickers = 3;
	}

	bool NetMatchPlayer::has_vote() const
	{
		return m_iVote > 0;
	}

	void NetMatchPlayer::reset_vote()
	{
		m_iVote = 0;
	}

	int NetMatchPlayer::get_score() const
	{
		return m_iScore;
	}

	void NetMatchPlayer::write_character(NetOutPacket* packet) const
	{
		m_character.Write(packet);
	}

	void NetMatchPlayer::write_vote(NetOutPacket* packet) const
	{
		packet->Write(m_iVote, kVoteBits);
	}

	void NetMatchPlayer::write_score(NetOutPacket* packet) const
	{
		packet->Write(m_iScore, kScoreBits);
	}

	void NetMatchPlayer::write_stickers(NetOutPacket* packet) const
	{
		packet->WriteBytes(m_stickers, kNumStickers);
	}

	// writes the five values read_rankstats reads.
	void NetMatchPlayer::write_rankstats(NetOutPacket* packet) const
	{
		packet->Write(m_rankStats[0], kRankStat0Bits);
		packet->Write(m_rankStats[1], kRankStat1Bits);
		packet->Write(m_rankStats[2], kRankStat2Bits);
		packet->Write(m_rankStats[3], kRankStat3Bits);
		packet->Write(m_rankStats[4], kRankStat4Bits);
	}

	// reads the five values get_rankstats returns.
	void NetMatchPlayer::read_rankstats(NetInPacket& packet)
	{
		m_rankStats[0] = packet.Read(kRankStat0Bits);
		m_rankStats[1] = packet.Read(kRankStat1Bits);
		m_rankStats[2] = packet.Read(kRankStat2Bits);
		m_rankStats[3] = packet.Read(kRankStat3Bits);
		m_rankStats[4] = packet.Read(kRankStat4Bits);
	}

	void NetMatchPlayer::get_rankstats(unsigned int& stat0, unsigned int& stat1, unsigned int& stat2,
		unsigned int& stat3, unsigned int& stat4) const
	{
		stat0 = m_rankStats[0];
		stat1 = m_rankStats[1];
		stat2 = m_rankStats[2];
		stat3 = m_rankStats[3];
		stat4 = m_rankStats[4];
	}

	void NetMatchPlayer::get_stickers(int& sticker0, int& sticker1, int& sticker2) const
	{
		sticker0 = m_stickers[0];
		sticker1 = m_stickers[1];
		sticker2 = m_stickers[2];
	}
}
