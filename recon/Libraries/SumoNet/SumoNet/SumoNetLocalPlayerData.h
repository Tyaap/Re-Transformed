#pragma once
// What a NetLocalPlayer holds: a guest (m_flags bit
// 0) has its name and whether it really is a second player of the machine, anybody else their Steam user id and name.
// The names are descriptive.
#include "SumoNetBoardsRecord.h"

namespace SumoNet
{
	union NetLocalPlayerData
	{
		struct
		{
			char m_guestName[32]; // +0x00
			char m_guest; // +0x20
		};
		struct
		{
			NetBoardsUserId m_userId; // +0x00 (the pad index in byte 8)
			char m_name[32]; // +0x10
		};
	};
}
