#include "Libraries/Navigation/Game/Source/KSiffLoader.h"
#include "NavLoader.h"

#include "Navigation.h"
#include "SlMemory/Common/SlMemory.h"
#include <map>
#include "SlFile/Common/SlHeapAllocator.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Navigation/Game/Source/SiffLoader_NavigationData.h"

NavLoader g_NavLoader;                                                    // 0x00EC203C
int g_Navigation_ExposedValues;                                              // 0x00E9A314 (the debug values ExposeValues names "Navigation")

void NavLoader::SetupNavData(void* data, unsigned int size)
{
	m_pData = data;
	if (data == 0)
	{
		return;
	}
	NavFileHandle* const file = new NavFileHandle(m_pData, size);
	m_pFile = file;
	KSiffLoader_LinkFile(*file);
	const std::multimap<unsigned int, char*>::iterator found = g_NavigationDataLoader_Chunks.find(Hash("NavData"));
	char* const navigation = found == g_NavigationDataLoader_Chunks.end() ? 0 : found->second;
	m_pNavigation = navigation;
	if (navigation != 0)
	{
		reinterpret_cast<Siff::NavData::Navigation*>(navigation)->FixupPointers();
	}
}

void NavLoader::CleanUpNavData()
{
	NavFileHandle* const file = m_pFile;
	if (file != 0)
	{
		KSiffLoader_UnlinkFile(*file);
		delete m_pFile;
	}
	m_pData = 0;
	m_pFile = 0;
	Siff::NavData::Navigation::s_pNavigation = 0;
	if (g_Navigation_ExposedValues != 0)
	{
		g_Navigation_ExposedValues = 0;
	}
}

// KSiffLoader::RegisterChunkHandler<T>(): a handler for the type unless it has one ('TRAK' for
// the navigation data)
template <typename T>
void KSiffLoader::RegisterChunkHandler()
{
	const unsigned int id = 0x4B415254;
	if (g_KSiffLoader_ChunkHandlers.find(id) == g_KSiffLoader_ChunkHandlers.end())
	{
		g_KSiffLoader_ChunkHandlers[id] = new T;
	}
}

template void KSiffLoader::RegisterChunkHandler<NavigationDataLoader>();
