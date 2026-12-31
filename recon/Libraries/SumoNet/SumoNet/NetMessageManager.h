#pragma once
#include "SumoNetPendingMessage.h"

namespace SumoNet { class INetMessageFactory; }

namespace SumoNet
{
class NetMessageManager
{
public:
	virtual ~NetMessageManager(); // 0x004EC3A0
	virtual void SendMessage(SumoNet::NetMessage* message, int deliveryType); // 0x004EC3F0

	NetMessageManager(unsigned int maxMessages, SumoNet::INetMessageFactory* factory, void (*onRecv)(const SumoNet::NetMessage*, const void*), void* recvData,
		void (*onSent)(const SumoNet::NetMessage*, const void*), void* sentData);

	void DelayMessage(SumoNet::NetMessage* message, unsigned int delay);  // 0x004EC440
	void Update(unsigned int elapsed);  // 0x004EC500
	void UpdateStoredMessages(unsigned int elapsed);  // 0x004EC520

	unsigned int m_maxMessages; // +0x4
	SumoNet::INetMessageFactory* m_pFactory; // +0x8
	SumoNet::NetMessageCallback m_onSent; // +0xC
	void* m_sentData; // +0x10
	SumoNet::NetPendingMessage m_pending[64]; // +0x14
	unsigned int m_numPending; // +0x214
	SumoNet::NetMessageCallback m_onRecv; // +0x218
	void* m_recvData; // +0x21C
};
}
