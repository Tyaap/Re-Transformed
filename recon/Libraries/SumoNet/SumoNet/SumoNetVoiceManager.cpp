#include "SoundInputMgr.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"
#include "SumoNetVoiceManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "steam_api.h"
#include "SumoNetVoiceSteam.h"
#include "NetBandwidthStats.h"
#include "NetManager.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SumoNetSupport.h"
#include <string.h>

namespace SumoNet
{
	// the recording off and the voice buffer freed
	void NetVoiceSteam::Stop()
	{
		if (SteamUser() != 0)
		{
			SteamUser()->StopVoiceRecording();
			m_recording = 0;
		}
		if (m_pBuffer != 0)
		{
			MemFree(m_pBuffer);
			m_pBuffer = 0;
		}
	}

	NetVoiceManager::NetVoiceManager()
	{
		m_contexts[0].m_flags &= ~kContext_Active;
		m_contexts[1].m_flags &= ~kContext_Active;
		m_contexts[2].m_flags &= ~kContext_Active;
		m_contexts[0].m_numPeers = 0;
		m_contexts[1].m_numPeers = 0;
		m_contexts[2].m_numPeers = 0;
	}

	void NetVoiceManager::Reset()
	{
		m_contexts[0].m_locals.m_count = 0;
		m_contexts[1].m_locals.m_count = 0;
		m_contexts[2].m_locals.m_count = 0;
		m_steamVoice.Stop();
		m_steamVoice.m_recording = 0;
		m_steamVoice.m_pBuffer = 0;
		m_steamVoice.Start();
		m_contexts[0].m_flags &= ~kContext_Active;
		m_contexts[1].m_flags &= ~kContext_Active;
		m_contexts[2].m_flags &= ~kContext_Active;
		m_contexts[0].m_numPeers = 0;
		m_contexts[1].m_numPeers = 0;
		m_contexts[2].m_numPeers = 0;
	}

	// the match's local players take the first context; a pad's talking word goes when its player
	// has gone from the voice's contexts
	void NetVoiceManager::AddContext(const SumoNet::NetLocals& locals)
	{
		for (int i = 0; i < locals.GetNumLocals(); ++i)
		{
			const NetLocalPlayer& player = locals.m_players[i];
			if (!locals.IsGuest(i))
			{
				const unsigned int pad = player.m_padIndex;
				if (!IsLocalPadIndex(pad) && pad < 4)
				{
					m_steamVoice.m_talking[pad] = 0;
				}
			}
		}
		m_contexts[0].m_flags |= kContext_Active | kContext_Enabled;
		m_contexts[0].m_locals = locals;
	}

	// whether a local player of an active context plays with the pad
	bool NetVoiceManager::IsLocalPadIndex(int padIndex) const
	{
		for (int i = 0; i < 3; ++i)
		{
			if (m_contexts[i].m_flags & kContext_Active)
			{
				const NetLocals& locals = m_contexts[i].m_locals;
				for (int j = 0; j < locals.m_count; ++j)
				{
					if (locals.m_players[j].m_padIndex == padIndex)
					{
						return true;
					}
				}
			}
		}
		return false;
	}

	namespace
	{
		// the sound input playing this user's voice
		SoundInput* FindStream(NetVoiceSteam& voice, const NetOnlineId& id)
		{
			for (int i = 0; i < 16; ++i)
			{
				if (id.m_low == voice.m_streams[i].m_idLow && id.m_high == voice.m_streams[i].m_idHigh && id.m_index == voice.m_streams[i].m_idIndex)
				{
					return &voice.m_streams[i];
				}
			}
			return 0;
		}

		// a sound input playing nobody's
		SoundInput* FindFreeStream(NetVoiceSteam& voice)
		{
			for (int i = 0; i < 16; ++i)
			{
				if (voice.m_streams[i].m_idLow == 0xFF && voice.m_streams[i].m_idHigh == 0)
				{
					return &voice.m_streams[i];
				}
			}
			return 0;
		}
	}

	// whether a peer of any context has this user
	bool NetVoiceManager::IsOnlineId(const NetOnlineId& id) const
	{
		for (int c = 0; c < 3; ++c)
		{
			const Context& context = m_contexts[c];
			for (int p = 0; p < context.m_numPeers; ++p)
			{
				const NetVoicePeer* const peer = context.m_peers[p];
				const int numUsers = peer->m_numUsers;
				for (int u = 0; u < numUsers; ++u)
				{
					const NetOnlineId& other = peer->m_users[u].m_onlineId;
					if (id.m_low == other.m_low && id.m_high == other.m_high)
					{
						return true;
					}
				}
			}
		}
		return false;
	}

	// A new peer of the match's context: a sound input for each user not heard yet. Not in the original: a peer already
	// listed is not listed again (this runs for every data packet of a peer that is still joining, and the list was
	// written past its end); its users without a sound input get one.
	void NetVoiceManager::AddPeer(const NetOnlineId* const* ids, int count, NetVoicePeer* peer)
	{
		Context& context = m_contexts[0];
		bool listed = false;
		for (int i = 0; i < context.m_numPeers; ++i)
		{
			listed = listed || context.m_peers[i] == peer;
		}
		if (!listed && context.m_numPeers >= sizeof(context.m_peers) / sizeof(context.m_peers[0]))
		{
			return;
		}
		peer->Init(ids, count);
		if (!listed)
		{
			context.m_peers[context.m_numPeers] = peer;
		}
		for (int u = 0; u < peer->m_numUsers; ++u)
		{
			const NetOnlineId& id = peer->m_users[u].m_onlineId;
			if (listed ? FindStream(m_steamVoice, id) == 0 : !IsOnlineId(id))
			{
				SoundInput* stream = FindStream(m_steamVoice, id);
				if (stream == 0)
				{
					stream = FindFreeStream(m_steamVoice);
				}
				if (stream != 0)
				{
					stream->InputOn(id.m_low, id.m_high, id.m_index);
				}
				MuteOnlineId(id);
			}
		}
		InitLocalFlags(peer);
		if (!listed)
		{
			++context.m_numPeers;
		}
	}

	// A peer gone: the sound inputs of the users no other peer has are off.
	void NetVoiceManager::RemovePeer(int index)
	{
		Context& context = m_contexts[0];
		NetVoicePeer* const peer = context.m_peers[index];
		memmove(&context.m_peers[index], &context.m_peers[index + 1], (context.m_numPeers - index - 1) * sizeof(NetVoicePeer*));
		--context.m_numPeers;
		for (int u = 0; u < peer->m_numUsers; ++u)
		{
			const NetOnlineId& id = peer->m_users[u].m_onlineId;
			if (!IsOnlineId(id))
			{
				SoundInput* const stream = FindStream(m_steamVoice, id);
				if (stream != 0)
				{
					stream->InputOff();
				}
			}
		}
		peer->Clear();
	}

	void NetVoiceManager::RemovePeer(NetVoicePeer* peer)
	{
		Context& context = m_contexts[0];
		if ((context.m_flags & kContext_Active) != 0)
		{
			for (int i = 0; i < context.m_numPeers; ++i)
			{
				if (context.m_peers[i] == peer)
				{
					RemovePeer(i);
					return;
				}
			}
		}
		peer->Clear();
	}

	// What the peers' users sent, to their sound inputs. The function notes which locals hear it and
	// does nothing with that.
	void NetVoiceManager::UpdateRemoteVoice()
	{
		unsigned char heard[4];
		for (int c = 0; c < 3; ++c)
		{
			const Context& context = m_contexts[c];
			for (int p = 0; p < context.m_numPeers; ++p)
			{
				NetVoicePeer* const peer = context.m_peers[p];
				for (int u = 0; u < peer->m_numUsers; ++u)
				{
					if (peer->m_users[u].m_numBytes == 0)
					{
						continue;
					}
					const int numLocals = context.m_locals.m_count;
					for (int l = 0; l < numLocals; ++l)
					{
						if ((peer->m_parts[l].m_users[u] & NetVoicePeer::kVoice_Silent) == 0 && (peer->m_users[u].m_flags[l] & NetVoicePeer::kVoice_Silent) == 0)
						{
							heard[context.m_locals.m_players[0].m_padIndex] = 1;
						}
					}
					const int played = m_steamVoice.PlayReceivedVoice(&peer->m_users[u].m_onlineId, peer->m_users[u].m_numBytes,
						reinterpret_cast<const unsigned short*>(peer->m_users[u].m_data));
					memmove(peer->m_users[u].m_data, peer->m_users[u].m_data + played, peer->m_users[u].m_numBytes - played);
					peer->m_users[u].m_numBytes = static_cast<unsigned short>(peer->m_users[u].m_numBytes - played);
				}
			}
		}
	}

	// A peer's user flags for the match's locals (flag 1 down; flag 4 up when the context is not enabled).
	void NetVoiceManager::InitLocalFlags(NetVoicePeer* peer)
	{
		const Context& context = m_contexts[0];
		const int numLocals = context.m_locals.m_count;
		for (int u = 0; u < peer->m_numUsers; ++u)
		{
			for (int l = 0; l < numLocals; ++l)
			{
				if ((peer->m_parts[l].m_users[u] & NetVoicePeer::kVoice_Unused) != 0)
				{
					peer->m_parts[l].m_users[u] ^= NetVoicePeer::kVoice_Unused;
					peer->m_flagsChanged = 1;
				}
				NetVoice_BarCommunication(l, peer, u);
				if ((context.m_flags & kContext_Enabled) == 0)
				{
					if ((peer->m_parts[l].m_users[u] & NetVoicePeer::kVoice_ChatOff) == 0)
					{
						peer->m_parts[l].m_users[u] |= NetVoicePeer::kVoice_ChatOff;
						peer->m_flagsChanged = 1;
					}
					if (peer->m_parts[l].m_numBytes != 0 && !SumoNetVoice_HasFreeChannel(peer, l))
					{
						peer->m_parts[l].m_numBytes = 0;
					}
				}
			}
		}
	}

	// Flag 8 on this user in every part of every peer that has them, when communication is allowed.
	void NetVoiceManager::MuteOnlineId(const NetOnlineId& id)
	{
		if (SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->IsAllowedCommunication() == 0)
		{
			return;
		}
		for (int c = 0; c < 3; ++c)
		{
			const Context& context = m_contexts[c];
			for (int p = 0; p < context.m_numPeers; ++p)
			{
				NetVoicePeer* const peer = context.m_peers[p];
				for (int u = 0; u < peer->m_numUsers; ++u)
				{
					const NetOnlineId& other = peer->m_users[u].m_onlineId;
					if (other.m_low != id.m_low || other.m_high != id.m_high)
					{
						continue;
					}
					for (int part = 0; part < NetVoicePeer::MAX_PARTS; ++part)
					{
						if ((peer->m_parts[part].m_users[u] & NetVoicePeer::kVoice_Muted) == 0)
						{
							peer->m_parts[part].m_users[u] |= NetVoicePeer::kVoice_Muted;
							peer->m_flagsChanged = 1;
						}
						if (peer->m_parts[part].m_numBytes != 0 && !SumoNetVoice_HasFreeChannel(peer, part))
						{
							peer->m_parts[part].m_numBytes = 0;
						}
					}
				}
			}
		}
	}

	inline void NetVoicePeer::AddVoiceData(int part, const void* data, int size)
	{
		Part& target = m_parts[part];
		const int used = target.m_numBytes;
		if (used + size + 2 <= 1023)
		{
			*reinterpret_cast<unsigned short*>(&target.m_data[used]) = static_cast<unsigned short>(size);
			memcpy(&target.m_data[used + 2], data, size);
			target.m_numBytes = static_cast<unsigned short>(target.m_numBytes + size + 2);
		}
		else
		{
			RaceNetDebugPrintf("NetVoicePeer::AddVoiceData - warning no space for voice\n");
		}
	}

	// The recorded voice of each pad goes to the outgoing parts of every peer of every context whose
	// local player uses that pad, and into the bandwidth sample's voice category.
	void NetVoiceManager::UpdateLocalVoice()
	{
		for (int pad = 0; pad < 4; ++pad)
		{
			unsigned char buffer[2048];
			const int size = m_steamVoice.GetLocalVoice(pad, buffer);
			if (size > 0)
			{
				for (int c = 0; c < 3; ++c)
				{
					Context& context = m_contexts[c];
					for (int p = 0; p < context.m_numPeers; ++p)
					{
						SumoNet::NetVoicePeer* const peer = context.m_peers[p];
						for (int i = 0; i < context.m_locals.m_count; ++i)
						{
							if (context.m_locals.m_players[i].m_padIndex == pad && SumoNetVoice_HasFreeChannel(peer, i))
							{
								peer->AddVoiceData(i, buffer, size);
							}
						}
					}
				}
				SumoNet::NetBandwidthStats* const stats = SumoNet::g_NetManager.m_pBandwidthStats;
				if (stats != 0 && stats->m_pCurrent != 0)
				{
					stats->m_pCurrent->m_bits[1] += size * 8;
				}
			}
		}
	}

	// The online id's user is heard again on every part of every peer that has them.
	void NetVoiceManager::UnmuteOnlineId(const NetOnlineId& id)
	{
		if (SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->IsAllowedCommunication() == 0)
		{
			return;
		}
		for (int c = 0; c < 3; ++c)
		{
			const Context& context = m_contexts[c];
			for (int p = 0; p < context.m_numPeers; ++p)
			{
				NetVoicePeer* const peer = context.m_peers[p];
				for (int u = 0; u < peer->m_numUsers; ++u)
				{
					const NetOnlineId& other = peer->m_users[u].m_onlineId;
					if (other.m_low != id.m_low || other.m_high != id.m_high)
					{
						continue;
					}
					for (int part = 0; part < NetVoicePeer::MAX_PARTS; ++part)
					{
						if ((peer->m_parts[part].m_users[u] & NetVoicePeer::kVoice_Muted) != 0)
						{
							peer->m_parts[part].m_users[u] ^= NetVoicePeer::kVoice_Muted;
							peer->m_flagsChanged = 1;
						}
					}
				}
			}
		}
	}

	// Muted by the local mute flag or the user's own remote flag; a player not allowed to communicate
	// hears nobody, so everyone counts as muted.
	bool NetVoiceManager::IsOnlineIdMuted(const NetOnlineId& id) const
	{
		if (SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->IsAllowedCommunication() == 0)
		{
			return true;
		}
		for (int c = 0; c < 3; ++c)
		{
			const Context& context = m_contexts[c];
			for (int p = 0; p < context.m_numPeers; ++p)
			{
				const NetVoicePeer* const peer = context.m_peers[p];
				for (int u = 0; u < peer->m_numUsers; ++u)
				{
					const NetOnlineId& other = peer->m_users[u].m_onlineId;
					if (other.m_low != id.m_low || other.m_high != id.m_high)
					{
						continue;
					}
					for (int part = 0; part < NetVoicePeer::MAX_PARTS; ++part)
					{
						if ((peer->m_users[u].m_flags[0] & NetVoicePeer::kVoice_NotAllowed) != 0 || (peer->m_parts[part].m_users[u] & NetVoicePeer::kVoice_Muted) != 0)
						{
							return true;
						}
					}
				}
			}
		}
		return false;
	}

	// While the master user may not communicate, every user of every peer is barred (flag 2) from each local's part
	// and voice waiting in a part nobody can hear is dropped. Each peer then sends any flag that changed.
	void NetVoiceManager::UpdatePeers()
	{
		for (int c = 0; c < 3; ++c)
		{
			Context& context = m_contexts[c];
			for (int p = 0; p < context.m_numPeers; ++p)
			{
				SumoNet::NetVoicePeer* const peer = context.m_peers[p];
				for (int l = 0; l < context.m_locals.m_count; ++l)
				{
					for (int u = 0; u < peer->m_numUsers; ++u)
					{
						const SumoUser_Platform* const master = SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->m_pImpl;
						if (master == 0 || master->m_isAllowedCommunication == 0)
						{
							if ((peer->m_parts[l].m_users[u] & NetVoicePeer::kVoice_NotAllowed) == 0)
							{
								peer->m_parts[l].m_users[u] |= NetVoicePeer::kVoice_NotAllowed;
								peer->m_flagsChanged = 1;
							}
							if (peer->m_parts[l].m_numBytes != 0 && !SumoNetVoice_HasFreeChannel(peer, l))
							{
								peer->m_parts[l].m_numBytes = 0;
							}
						}
					}
				}
				peer->UpdateLocalVoiceFlagsPacket();
			}
		}
	}
}
