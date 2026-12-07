#pragma once
// Hand-written. An entry of a SumoNet message manager's pending queue (SumoNetMessageManager.cpp):
// a received (or looped-back) reliable message and how long it still waits before delivery.
namespace SumoNet
{
	class NetMessage;

	// a message manager's sent / received callback (with the user data given alongside it)
	typedef void (*NetMessageCallback)(const SumoNet::NetMessage* message, const void* data);

	struct NetPendingMessage
	{
		int m_delay;                        // +0x0
		SumoNet::NetMessage* m_pMessage;  // +0x4
	};
}
