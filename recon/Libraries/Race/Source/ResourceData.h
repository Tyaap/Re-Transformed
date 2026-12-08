#pragma once
// What ResourceManager::GetResource hands out: the loaded resource's data and its size, the two words of its
// ResourceDataBaseEntry (binary and text files: the bytes; SumoEngine resources: the root node; SumoTool resources: the
// SiffLoadSet). Guessed: the names.

struct ResourceData
{
	void* m_data; // +0x0
	unsigned int m_size; // +0x4
};
