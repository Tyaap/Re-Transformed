#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoNet/SumoNet/SumoNetHelpers.h"
#include "SumoNetPacketManagerClasses.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	// an unreliable packet: its channel (4 bits), on an ordered channel its sequence (10 bits;
	// an older one is dropped), then the data for the channel's callback
	void NetUnreliableInManager::Read(NetInPacket& packet)
	{
		const int channelIndex = packet.Read(4);
		Channel& channel = m_channels[channelIndex];
		if (!channel.m_initialised)
		{
			return;
		}
		if (channel.m_ordered)
		{
			const int sequence = packet.Read(10);
			if (LoopingNumbersSubtract(sequence, channel.m_lastSequence, 10) < 0)
			{
				return;
			}
			channel.m_lastSequence = sequence;
		}
		if (channel.m_callback != 0)
		{
			channel.m_callback(channelIndex, packet, m_pPeer, channel.m_pData);
			return;
		}
		RaceNetDebugPrintf("Warning: Callback for channel %i is NULL.\n", channelIndex);
	}
}
