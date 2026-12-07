#pragma once
// Hand-written: what SumoUser keeps at +0x0C, the last answer of a platform callback about the user.
// Not verified against the running game; the names are descriptive guesses.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlStringT.h"

class SumoUser;

// the callback's answer
class SumoPresenceData
{
public:
	SumoPresenceData() {}
	SumoPresenceData(const SumoPresenceData& other);
	~SumoPresenceData();

	bool operator==(const SumoPresenceData& other) const;

	SlStringT<char> m_id;                 // +0x00 "NOT_SET" until the callback has answered
	int m_unknown20;                          // +0x20
	int m_unknown24;                          // +0x24
	SlStringT<char> m_text28;             // +0x28
	SlStringT<char> m_text48;             // +0x48
	int m_unknown68;                          // +0x68
	int m_unknown6C;                          // +0x6C
	SlStringT<wchar_t> m_wideText70;      // +0x70
	int m_unknown90;                          // +0x90
	int m_unknown94;                          // +0x94
	int m_unknown98;                          // +0x98
};

class SumoPresence
{
public:
	typedef SumoPresenceData(*CallbackFunc)(SumoUser* user);

	SumoPresence();
	~SumoPresence();

	// asks the callback again, under the lock
	void Update(SumoUser* user);

	SlMutex m_lock;                       // +0x00
	CallbackFunc m_callback;                    // +0x1C
	int m_unknown20;                          // +0x20
	SumoPresenceData m_info;                  // +0x24
};
