#pragma once
// Hand-written. What ResourceManager::GetResource hands out: the loaded resource's data and its
// size, the two words of its ResourceDataBaseEntry at +0x4C (binary and text files: the bytes;
// SumoEngine resources: the root node; SumoTool resources: the SiffLoadSet).
// Assumed: the names. Not verified against the running game.

struct ResourceData
{
	void* m_data;                       // +0x0
	unsigned int m_size;                // +0x4
};
