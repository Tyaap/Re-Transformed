#pragma once
// SumoNet::NetVoiceSteam (hand-written; the generator includes it for NetVoiceManager): the
// Steam voice chat of the voice manager. NetVoiceManager's constructor clears the
// recording flag and the buffer and builds the 16 sound inputs (0x30 bytes each). The names are
// descriptive.
#include "Libraries/SumoNet/SumoNet/SoundInput.h"
#include "Libraries/Race/Source/Frontend/SumoNetOnlineId.h"

namespace SumoNet { class NetVoicePeer; }

namespace SumoNet
{
	struct NetVoiceSteam
	{
		NetVoiceSteam() : m_recording(0), m_pBuffer(0)
		{
			Start();
		}
		~NetVoiceSteam();                               // 0x00483FB0 (called with the object pushed: LTCG)
		void Start();                                   // 0x00484030
		void Stop();                                    // inlined: the recording off and the buffer freed
		void SetTalkCallbacks(bool (*isPushToTalkOn)(int), bool (*isTalkButtonDown)(int));   // 0x00484120
		bool IsTalking(int pad) const;                  // 0x00484140
		int GetLocalVoice(int pad, void* buffer);       // 0x00484160 (this in ESI); the bytes recorded
		unsigned short PlayReceivedVoice(const SumoNet::NetOnlineId* id, unsigned short size, const unsigned short* data);   // 0x00484260

		unsigned char m_recording;                      // +0x0 (StopVoiceRecording clears it)
		unsigned char m_pad1[3];
		void* m_pBuffer;                                // +0x4
		SoundInput m_streams[16];                     // +0x8
		bool (*m_pfnIsPushToTalkOn)(int pad);           // +0x308
		bool (*m_pfnIsTalkButtonDown)(int pad);         // +0x30C
		unsigned int m_talking[4];                               // +0x310 by pad index: the pad's player is talking
	};
}

void NetVoice_BarCommunication(int part, SumoNet::NetVoicePeer* peer, int user);  // 0x00483ED0
