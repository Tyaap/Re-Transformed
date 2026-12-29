// The PC voice engine (Steam voice).
// NetVoice_BarCommunication (the platform's communication privilege).
#include "SumoNetVoiceSteam.h"
#include "SoundInputMgr.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "SumoNetVoiceManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "steam_api.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "SumoNetSupport.h"
#include "SoundInput.h"

// When the master user is barred from communication the part hears nobody (flag 2).
void NetVoice_BarCommunication(int part, SumoNet::NetVoicePeer* peer, int user)
{
	if (SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->IsAllowedCommunication() != 0)
	{
		return;
	}
	if ((peer->m_parts[part].m_users[user] & SumoNet::NetVoicePeer::kVoice_NotAllowed) == 0)
	{
		peer->m_parts[part].m_users[user] |= SumoNet::NetVoicePeer::kVoice_NotAllowed;
		peer->m_flagsChanged = 1;
	}
	if (peer->m_parts[part].m_numBytes != 0 && !SumoNetVoice_HasFreeChannel(peer, part))
	{
		peer->m_parts[part].m_numBytes = 0;
	}
}

namespace SumoNet
{
	NetVoiceSteam::~NetVoiceSteam()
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

	// the input manager started, the buffer for the voice data and the recording on
	void NetVoiceSteam::Start()
	{
		SoundInputMgr::Instance()->Initialize();
		m_pBuffer = MemAllocAligned(22050, 16);
		if (SteamUser() != 0)
		{
			SteamUser()->StartVoiceRecording();
		}
		m_pfnIsPushToTalkOn = 0;
		m_pfnIsTalkButtonDown = 0;
		m_talking[0] = 0;
		m_talking[1] = 0;
		m_talking[2] = 0;
		m_talking[3] = 0;
	}
}

// the sound input whose Steam id and index match the id, or none
SoundInput* __fastcall SumoNet_FindPeerEntry(int, const SumoNet::NetOnlineId* id, SumoNet::NetVoiceSteam* voice)
{
	for (int i = 0; i < 16; ++i)
	{
		if (voice->m_streams[i].m_idLow == id->m_low && voice->m_streams[i].m_idHigh == id->m_high && voice->m_streams[i].m_idIndex == id->m_index)
		{
			return &voice->m_streams[i];
		}
	}
	return 0;
}

namespace SumoNet
{
	void NetVoiceSteam::SetTalkCallbacks(bool (*isPushToTalkOn)(int), bool (*isTalkButtonDown)(int))
	{
		m_pfnIsPushToTalkOn = isPushToTalkOn;
		m_pfnIsTalkButtonDown = isTalkButtonDown;
	}

	bool NetVoiceSteam::IsTalking(int pad) const
	{
		return m_talking[pad] > 0;
	}

	// What the pad's player said into the buffer, when push to talk allows it.
	int NetVoiceSteam::GetLocalVoice(int pad, void* buffer)
	{
		if (pad < 4)
		{
			bool talk = true;
			if (m_pfnIsPushToTalkOn != 0 && m_pfnIsPushToTalkOn(pad))
			{
				talk = m_pfnIsTalkButtonDown(pad);
			}
			m_talking[pad] = 0;
			if (SteamUser() != 0 && talk)
			{
				uint32 size = 0;
				const EVoiceResult available = SteamUser()->GetAvailableVoice(&size, 0, 0);
				m_talking[pad] = size;
				if (size != 0 && available == k_EVoiceResultOK)
				{
					const EVoiceResult result = SteamUser()->GetVoice(true, buffer, 2048, &size, false, 0, 0, 0, 0);
					if (result == k_EVoiceResultOK && size != 0)
					{
						RaceNetDebugPrintf("VOIP %d from source %016llx\n", size, SteamUser()->GetSteamID().ConvertToUint64());
						return size;
					}
				}
			}
		}
		return 0;
	}

	// Each chunk (its size, then its bytes) decompressed to the user's sound input.
	unsigned short NetVoiceSteam::PlayReceivedVoice(const NetOnlineId* id, unsigned short size, const unsigned short* data)
	{
		if (SteamUser() != 0 && m_pBuffer != 0)
		{
			const unsigned char* chunk = reinterpret_cast<const unsigned char*>(data);
			uint32 written = 0;
			unsigned short remaining = size;
			while (remaining >= 2)  // the original goes on until exactly 0
			{
				const unsigned int chunkSize = *reinterpret_cast<const unsigned short*>(chunk);
				if (chunkSize > remaining - 2u)  // not in the original: the test
				{
					break;
				}
				chunk += 2;
				const EVoiceResult result = SteamUser()->DecompressVoice(chunk, chunkSize, m_pBuffer, 22050, &written, 11025);
				remaining = static_cast<unsigned short>(remaining + (0xFFFE - chunkSize));
				chunk += chunkSize;
				if (result == k_EVoiceResultOK && written != 0)
				{
					SoundInput* const stream = SumoNet_FindPeerEntry(0, id, this);
					RaceNetDebugPrintf("VOIP %d to %016llx - %016llx\n", chunkSize,
						static_cast<unsigned long long>(id->m_high) << 32 | id->m_low, static_cast<unsigned long long>(reinterpret_cast<size_t>(stream)));
					if (stream != 0)
					{
						SumoNetVoice_RingWrite(stream, m_pBuffer, written);
					}
				}
			}
		}
		return size;
	}
}
