#pragma once

class Message;

class MessageReceiver
{
public:
	// m_mask: the broadcast groups. Guessed: the names.
	enum
	{
		kGroup_All = 1,
		kGroup_Racers = 4,
		kGroup_Services = 8,
		kGroup_HUD = 0x10,
		kGroup_Behaviours = 0x20
	};

	virtual ~MessageReceiver(); // 0x006B0220
	virtual void OnMsg(Message*); // 0x0068CB30

	static MessageReceiver* s_pMessageReceivers;  // 0x00BCF514

	static unsigned char Validate();  // 0x006AFA30
	MessageReceiver();  // 0x006AFFC0

	MessageReceiver* m_pPrev; // +0x4
	MessageReceiver* m_pNext; // +0x8
	unsigned int m_mask; // +0xC
	int m_validateStamp; // +0x10
	static int s_iNextValidationCheck;  // 0x00B67EC4
};
