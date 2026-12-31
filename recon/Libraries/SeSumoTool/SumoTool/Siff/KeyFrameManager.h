#pragma once
#include "SiffKeyFrame.h"

class KeyFrameManager
{
public:
	~KeyFrameManager();  // 0x00496680
	CKeyFrameEntry* GetKeyFrameEntry(unsigned int hash) const;  // 0x004966A0

	int m_count; // +0x0
	CKeyFrameEntry* m_pEntries; // +0x4
};
