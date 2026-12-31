#pragma once
// SumoNet::NetVoicePeer: a peer's voice data, at NetMatchPeer (0x2088 bytes). Layout from the code
// (NetVoicePeer::ReadVoice, AddVoiceData, NetMatch_UpdatePeers / UpdatePeerStates): four users, each with its online
// id, flags (bit 4: talking) and a received voice ring, their count, then four outgoing voice parts.
// The bytes not used are padding.
#include "Libraries/Race/Source/Frontend/SumoNetOnlineId.h"

class User;

namespace SumoNet
{
	class NetInPacket;
	class NetOutPacket;

	class NetVoicePeer
	{
	public:
		// a user's flags in a part (Part::m_users), or as the peer sent them (User::m_flags). Guessed: the names.
		enum
		{
			kVoice_Unused = 1,  // cleared once the user is set up
			kVoice_NotAllowed = 2,  // communication is barred
			kVoice_ChatOff = 4,
			kVoice_Muted = 8,
			kVoice_Silent = 0xF,  // any of them
			kVoice_Microphone = 0x10,
			kVoice_HeaderMask = 0xFFF
		};

		enum
		{
			MAX_USERS = 4,
			MAX_PARTS = 4
		};

		struct User
		{
			SumoNet::NetOnlineId m_onlineId; // +0x00
			unsigned char m_flags[MAX_PARTS]; // +0x10 (per part; bit 4 of the first: talking)
			unsigned short m_numBytes; // +0x14
			unsigned char m_data[1026]; // +0x16
		};

		struct Part
		{
			unsigned char m_users[MAX_USERS]; // +0x00
			unsigned short m_numBytes; // +0x04
			unsigned char m_data[1024]; // +0x06
		};

		NetVoicePeer()
		{
			Clear();
		}

		// the voice flags of the packet's {user, part} headers (16 bits each: the flags in the low
		// byte, the user in bits 12-13, the part in bits 14-15); false when one names a user this
		// peer does not have and is not the empty header (1)
		bool ReadVoiceFlags(SumoNet::NetInPacket& packet);  // 0x0047FC70
		// the voice parts of a packet, each after a 16 bit {user, size} header, into the users' rings
		void ReadVoice(SumoNet::NetInPacket& packet);  // 0x0047FE40
		// when a flag changed, the {user, part} flag headers broadcast on channel 3
		void UpdateLocalVoiceFlagsPacket();  // 0x0047FFE0
		// the users of these ids, all their flags up and nothing pending
		void Init(const SumoNet::NetOnlineId* const* ids, int count);  // 0x0047FF50
		// the pending voice of each part, each after a 16 bit {part, size} header
		void WriteVoice(SumoNet::NetOutPacket& packet);  // 0x0047FD40
		// a local player's voice added to its outgoing part, after a 16 bit size
		void AddVoiceData(int part, const void* data, int size);
		bool IsInitialised() const
		{
			return m_numUsers != 0;
		}
		bool IsMicrophone(int user) const
		{
			return (m_users[user].m_flags[0] & kVoice_Microphone) != 0;
		}
		void Clear()
		{
			m_numUsers = 0;
			m_lastWriteTime = 0;
			m_flagsChanged = 0;
		}

		unsigned char m_flagsChanged; // +0x0000 set when a part's user flags change
		unsigned char m_pad1[7];
		User m_users[MAX_USERS]; // +0x0008
		unsigned char m_numUsers; // +0x1068
		unsigned int m_lastWriteTime; // +0x106C the SumoNet clock at WriteVoice
		Part m_parts[MAX_PARTS]; // +0x1070
	};
}
