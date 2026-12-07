#pragma once
// Hand-written (docs/Overrides.csv: hand). The navigation loader (g_NavLoader): the
// navigation file's data, the file handle made for it and the navigation found in it.
// Known: the fields (NavLoader::SetupNavData / CleanUpNavData) and that it is
// a KSiffLoader: TrackManager's constructor calls KSiffLoader::RegisterChunkHandler<T> with ECX =
// g_NavLoader. Assumed: the member names. Not verified against the running game.
#include "KSiffLoader.h"
#include "NavFileHandle.h"

class NavLoader : public KSiffLoader
{
public:
	NavLoader() : m_pData(0), m_pFile(0), m_pNavigation(0) {}
	~NavLoader() {}

	void SetupNavData(void* data, unsigned int size);               // 0x004E6430
	void CleanUpNavData();                                          // 0x004E64F0

	void* m_pData;                                                  // +0x0
	NavFileHandle* m_pFile;                                       // +0x4
	char* m_pNavigation;                                            // +0x8
};

extern int g_Navigation_ExposedValues;                                       // 0x00E9A314
extern NavLoader g_NavLoader;                                      // 0x00EC203C
