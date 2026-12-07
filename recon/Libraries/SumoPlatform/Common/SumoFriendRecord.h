#pragma once
// Hand-written: one of the 100 records SumoUser's constructor helper allocates when friends are on
// (0x58 bytes each). Guessed: the class
// name and the names of everything in it (from the string capacities only). Not verified
// against the running game.
#include "SlCore/Common/SlStringT.h"

class SumoFriendRecord
{
public:
	SumoFriendRecord();                     // 0x0048E090
	~SumoFriendRecord();                    // 0x0048E1C0

	SlStringT<char> m_id;                 // +0x00 "NOT_SET", capacity 0x80
	SlStringT<char> m_name;               // +0x20 "NOT_SET", capacity 0x200
	unsigned char m_unknown40[0x10];
	int m_isOnline;                         // +0x50
	int m_unknown54;                          // +0x54
};
