#pragma once
// SumoNet::NetVoiceManager (hand-written; the generator includes it for the class): the voice chat
// of the network manager (SumoNet::g_NetManager.m_pVoice). Three contexts of local players
// (NetVoiceManager::Context: a flag word and the locals, looked over in IsLocalPadIndex), the Steam
// voice and a talking word per pad. Layout from the code (constructor, Reset, IsLocalPadIndex); class
// names from the original's symbols, the member names and the flag names are descriptive. Not verified
// against the running game.
#include "NetLocals.h"
#include "SumoNetVoicePeer.h"
#include "SumoNetVoiceSteam.h"

namespace SumoNet
{
	class NetVoiceManager
	{
	public:
		// a context's flags (m_flags)
		enum
		{
			kContext_Active = 0x1,      // its locals are looked at (Reset clears it)
			kContext_Enabled = 0x2,     // set with kContext_Active when the match's locals are added
		};

		// the local players of one context
		struct Context
		{
			unsigned char m_flags;                  // +0x00 kContext_*
			unsigned char m_numPeers;               // +0x01
			unsigned char m_pad2[6];
			SumoNet::NetLocals m_locals;          // +0x08
			SumoNet::NetVoicePeer* m_peers[16];   // +0x110
		};

		NetVoiceManager();                          // 0x0047B840
		void Reset();                               // 0x0047B8F0
		void SetMatchLocals(const SumoNet::NetLocals& locals);   // 0x0047B970
		bool IsLocalPadIndex(int padIndex) const;   // 0x0047C060
		void AddPeer(const SumoNet::NetOnlineId* const* ids, int count, SumoNet::NetVoicePeer* peer);   // 0x0047B9E0 (this in ESI, ids in ECX, count in EAX)
		void RemovePeer(SumoNet::NetVoicePeer* peer);   // 0x0047BAF0 (this in ESI, peer in EAX)
		void RemovePeer(int index);                 // 0x0047C160 (this in EDI, index in EAX)
		void UpdateRemoteVoice();                   // 0x0047BD80
		void UpdatePeers();                         // 0x0047BED0 (this in EAX)
		bool IsOnlineId(const SumoNet::NetOnlineId& id) const;   // 0x0047C0B0
		void InitLocalFlags(SumoNet::NetVoicePeer* peer);   // 0x0047C240 (peer in EAX)
		void MuteOnlineId(const SumoNet::NetOnlineId& id);   // 0x0047C320
		void UnmuteOnlineId(const SumoNet::NetOnlineId& id);   // 0x0047C4E0
		bool IsOnlineIdMuted(const SumoNet::NetOnlineId& id) const;   // 0x0047C680
		void AddLocalVoice();                       // 0x0047BC10 (this on the stack)
		// a context's local player: a headset (none known to the Steam voice: false) and talking; a remote
		// user talking (the Steam voice does not tell: false)
		bool IsMicrophone(int, int) const
		{
			return false;
		}
		bool IsTalking(int context, int player) const
		{
			if ((m_contexts[context].m_flags & kContext_Active) == 0)
			{
				return false;
			}
			return m_steamVoice.IsTalking(m_contexts[context].m_locals.GetPadIndex(player));
		}
		bool IsTalking(int, const SumoNet::NetOnlineId&) const
		{
			return false;
		}
		// the match's context emptied (inlined in ~NetMatch)
		void ClearMatchLocals()
		{
			Context& context = m_contexts[0];
			if ((context.m_flags & kContext_Active) != 0)
			{
				while (context.m_numPeers != 0)
				{
					RemovePeer(context.m_numPeers - 1);
				}
				context.m_flags &= ~kContext_Active;
				context.m_locals.m_count = 0;
			}
		}

		Context m_contexts[3];                      // +0x000
		SumoNet::NetVoiceSteam m_steamVoice;      // +0x3F0
	};
}
