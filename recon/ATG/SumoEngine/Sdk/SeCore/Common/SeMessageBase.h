#pragma once
// The file name is Guessed: SeMessageBase on its own, so that SeAttribute.h (an attribute
// keeps its message by value) does not pull in SeMessageManager.h and with it SeNodeBase.h.
#include "SlCore/Common/SlStringT.h"
#include "SePtr.h"

class SeNodeBase;

class SeMessageBase
{
public:
	// m_flags. Guessed: the names.
	enum
	{
		kMessage_Queued = 1,  // waits in the queue though it is due
		kMessage_FromHeap = 2  // made by AllocMessage
	};

	virtual ~SeMessageBase() { m_name.Clear(); m_parameter.Clear(); } // 0x00451EE0
	virtual void Send(); // 0x0050CB30

	SeMessageBase& operator=(const SeMessageBase&);
	SeMessageBase()
	{
		m_timeFraction = 0.0f;
		m_timeSeconds = 0;
		m_value = 0;
		m_kind = 0;
		m_id = 0;
		m_group = 0;
		m_pCallback = 0;
		m_callbackData = 0;
		m_allocSize = 0;
		m_flags = 0;
	}

	void Reset();  // 0x0050D0F0

	unsigned int m_timeSeconds; // +0x4
	float m_timeFraction; // +0x8
	SePtr<SeNodeBase> m_pSender; // +0xC
	SePtr<SeNodeBase> m_pTarget; // +0x14
	void* m_pCallback; // +0x1C
	int m_callbackData; // +0x20
	int m_allocSize; // +0x24
	int m_flags; // +0x28
	int m_value; // +0x2C
	int m_kind; // +0x30
	int m_id; // +0x34
	int m_group; // +0x38
	SlStringT<char> m_name; // +0x3C
	SlStringT<char> m_parameter; // +0x5C
};
