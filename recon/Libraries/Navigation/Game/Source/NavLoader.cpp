#include "KSiffLoader.h"
#include "Libraries/DataConvert/Common/DataConvert.h"
#include "SlCore/Common/SlDebug.h"
#include "NavLoader.h"
#include "Navigation.h"
#include "NavRacingLineTracker.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SiffLoader_NavigationData.h"
#include <map>

NavLoader g_NavLoader;  // 0x00EC203C
int g_Navigation_ExposedValues;  // 0x00E9A314 (the debug values ExposeValues names "Navigation")

void NavLoader::SetupNavData(void* data, unsigned int size)
{
	if (DataConvert::kNeeded && data != 0)
	{
		DataConvert::Failure failure;
		data = DataConvert::ConvertNavigation(data, size, &size, &failure);
		if (data == 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "Navigation data not converted: %s, chunk %x, type %x, offset %x\n",
				DataConvert::GetErrorText(failure.m_error), failure.m_chunk, failure.m_type, failure.m_offset);
		}
	}
	m_pData = data;
	if (data == 0)
	{
		return;
	}
	KSiffFileHandle* const file = new KSiffFileHandle(m_pData, size);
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
	NavRacingLineTracker::DetachAll();  // not in the original
	KSiffFileHandle* const file = m_pFile;
	if (file != 0)
	{
		KSiffLoader_UnlinkFile(*file);
		delete m_pFile;
	}
	if (DataConvert::kNeeded)
	{
		DataConvert::FreeBlock(m_pData);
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
