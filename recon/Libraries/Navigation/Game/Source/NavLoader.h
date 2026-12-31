#pragma once
// The navigation loader (g_NavLoader): the navigation file's data, the file handle made for it and the navigation found
// in it. Guessed: the member names.
#include "KSiffLoader.h"
#include "NavFileHandle.h"

class NavLoader : public KSiffLoader
{
public:
	NavLoader() : m_pData(0), m_pFile(0), m_pNavigation(0) {}
	~NavLoader() {}

	void SetupNavData(void* data, unsigned int size);  // 0x004E6430
	void CleanUpNavData();  // 0x004E64F0

	void* m_pData; // +0x0
	KSiffFileHandle* m_pFile; // +0x4
	char* m_pNavigation; // +0x8
};

extern int g_Navigation_ExposedValues;  // 0x00E9A314
extern NavLoader g_NavLoader;  // 0x00EC203C
