#pragma once
// Hand-written: one of WaterManager's two task byte buffers (0xC bytes). Starts with room for
// 0x2000 bytes, grown by WaterManager::AllocTask. Nothing frees it. Not verified against the
// running game.
#include <vector>

class WaterTaskBuffer
{
public:
	WaterTaskBuffer();  // 0x00454A50

	char* m_data;               // +0x00
	unsigned int m_size;        // +0x04
	unsigned int m_capacity;    // +0x08
};
