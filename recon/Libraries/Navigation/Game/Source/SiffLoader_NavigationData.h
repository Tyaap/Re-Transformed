#pragma once
// The classes of  and the data it defines for other files.

#include <map>
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"

extern std::multimap<unsigned int, char*> g_NavigationDataLoader_Chunks;   // 0x00EEC460

class NavigationDataLoader : public KSiffChunkHandler
{
public:
    virtual ~NavigationDataLoader() {} // 0x004E63E0
    virtual void Link(char*, unsigned int, void*) const override; // 0x004EB950
    virtual void Unlink(char*, unsigned int) const override; // 0x004EB980
};
