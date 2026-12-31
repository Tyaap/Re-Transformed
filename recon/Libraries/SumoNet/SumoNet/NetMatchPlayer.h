#pragma once
#include "NetId.h"
#include "Libraries/Race/Source/Frontend/SumoNetOnlineId.h"
#include "SumoNetCharacter.h"

namespace SumoNet { class NetInPacket; class NetOutPacket; }

namespace SumoNet
{
class NetMatchPlayer
{
public:
	// m_talking. Guessed: the name.
	enum
	{
		kTalking_Microphone = 1
	};

	const SumoNet::NetCharacter& GetCharacter() const;  // 0x0047B6D0
	bool IsReady() const;  // 0x0047B6E0
	int get_vote() const;  // 0x0047B6F0
	bool has_vote() const;  // 0x0047B700
	void reset_vote();  // 0x0047B710
	int get_score() const;  // 0x0047B720
	void read_rankstats(SumoNet::NetInPacket& packet);  // 0x0047B730
	void get_rankstats(unsigned int& stat0, unsigned int& stat1, unsigned int& stat2, unsigned int& stat3, unsigned int& stat4) const;  // 0x0047B7E0
	void get_stickers(int& sticker0, int& sticker1, int& sticker2) const;  // 0x0047B810
	// the talk hold counted down, the microphone bit, talking held
	void Update()
	{
		if (m_talkTimer != 0)
		{
			--m_talkTimer;
		}
	}
	void SetMicrophone(bool on) { m_talking = (m_talking & ~kTalking_Microphone) | (on ? 1 : 0); }
	void SetTalking() { m_talkTimer = 30; }
	const SumoNet::NetOnlineId& GetOnlineId() const { return m_onlineId; }
	// WritePeerData writes the properties with them
	void write_character(SumoNet::NetOutPacket* packet) const;
	void write_vote(SumoNet::NetOutPacket* packet) const;
	void write_score(SumoNet::NetOutPacket* packet) const;
	void write_stickers(SumoNet::NetOutPacket* packet) const;
	void write_rankstats(SumoNet::NetOutPacket* packet) const;

	char m_name[32]; // +0x0
	unsigned int m_rankStats[5]; // +0x20
	char m_unknown34[0x4];
	SumoNet::NetOnlineId m_onlineId; // +0x38
	SumoNet::NetId m_id; // +0x48
	SumoNet::NetCharacter m_character; // +0x4A
	int m_iVote; // +0x4C
	int m_iScore; // +0x50
	unsigned char m_stickers[3]; // +0x54
	unsigned char m_rankingsReady; // +0x57
	char m_unknown58[0x120];
	unsigned char m_talking; // +0x178
	unsigned char m_talkTimer; // +0x179
	char m_pad17A[0x2];
	char m_unknown17C[0x4]; // up to the class size 0x180
};
}
