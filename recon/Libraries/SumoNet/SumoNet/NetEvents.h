#pragma once
#include "SumoNetMatchId.h"

namespace SumoNet
{
class NetEvents
{
public:
	int GetResetPadIndex() const;  // 0x00484490
	void ClearResetEvent();  // 0x004DC820
	bool IsResetEvent() const;  // 0x00484480 folded into SumoNet::NetMatch::IsInitialised on PC
	int GetResetEvent() const;  // 0x00747D30 folded into cTouchAreaList::GetNumAreas on PC
	bool IsMatchInviteIdChanged() const;  // 0x004844B0

	int m_resetEvent; // +0x0
	unsigned char m_resetPadIndex; // +0x4
	SumoNet::NetMatchId m_inviteMatchId; // +0x8
	char m_unknown10[0x8]; // up to the class size 0x18
};
}
