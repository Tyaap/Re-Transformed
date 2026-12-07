#pragma once
// SumoNet::NetMatchFound (hand-written; the generator includes it for the class): a match a search
// found (0x68 bytes; NetMatchSearch keeps 50). The class name is from the original's symbols
// (NetMatchSearch::AddMatchFound, ReadQosPacket); the member names are descriptive. The quality of
// service packet fills the two nibbles and a word after the options state.
#include "Libraries/SumoNet/SumoNet/SumoNetMatchId.h"
#include "Libraries/SumoNet/SumoNet/NetMatchOptionsState.h"

namespace SumoNet
{
	class NetMatchFound
	{
	public:
		NetMatchFound();                                    // 0x004867E0
		~NetMatchFound();                                   // 0x00486820

		// member by member (the padding after the last word not copied)
		NetMatchFound& operator=(const NetMatchFound& other)
		{
			m_matchId = other.m_matchId;
			m_qosLow = other.m_qosLow;
			m_qosHigh = other.m_qosHigh;
			m_qosValue = other.m_qosValue;
			m_unknownC = other.m_unknownC;
			m_optionsState = other.m_optionsState;
			m_unknown60 = other.m_unknown60;
			return *this;
		}

		SumoNet::NetMatchId m_matchId;                    // +0x00
		unsigned char m_qosLow : 4;                         // +0x08
		unsigned char m_qosHigh : 4;
		unsigned short m_qosValue;                          // +0x0A
		unsigned short m_unknownC;                           // +0x0C
		unsigned char m_padE[2];
		SumoNet::NetMatchOptionsState m_optionsState;     // +0x10
		unsigned int m_unknown60;                             // +0x60
		unsigned char m_pad64[4];                           // (the id is a packed 64 bit word here)
	};
}
