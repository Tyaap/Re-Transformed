// NavigationDataLoader::Link adds each navigation chunk to a multimap from the chunk's id to its
// data, Unlink erases the id's range, and NavLoader::SetupNavData finds the navigation data
// (id sumohash(7)). The multimap is a global.
#include "Libraries/Navigation/Game/Source/SiffLoader_NavigationData.h"
#include "SlMemory/Common/SlMemory.h"
#include <map>
// a navigation chunk linked: kept by its id (its first word)

std::multimap<unsigned int, char*> g_NavigationDataLoader_Chunks;        // 0x00EEC460

template class std::_Tree<std::_Tmap_traits<unsigned int, char*, std::less<unsigned int>, std::allocator<std::pair<const unsigned int, char*> >, true> >;
template class std::multimap<unsigned int, char*>;

void NavigationDataLoader::Link(char* data, unsigned int, void*) const
{
	g_NavigationDataLoader_Chunks.insert(std::make_pair(*reinterpret_cast<const unsigned int*>(data), data));
}

// every chunk of the id taken out
void NavigationDataLoader::Unlink(char* data, unsigned int) const
{
	g_NavigationDataLoader_Chunks.erase(*reinterpret_cast<const unsigned int*>(data));
}
