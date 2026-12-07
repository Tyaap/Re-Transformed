#pragma once
#include "SoftResetType.h"
#include <map>
class SoftResetInterface;

struct SoftResetState
{
	int m_enabled;                                           // +0x0
	int m_polling;                                           // +0x4
	int m_inProgress;                                        // +0x8
	int m_stage;                                             // +0xC
	SoftResetType m_type;                                  // +0x10
	void (*m_pCallback)(SoftResetType);                    // +0x14
	std::map<SoftResetInterface*, int> m_listeners;      // +0x18 .. +0x27

	SoftResetState();
};
