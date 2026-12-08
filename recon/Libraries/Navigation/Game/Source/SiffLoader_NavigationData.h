#pragma once

#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include <map>

extern std::multimap<unsigned int, char*> g_NavigationDataLoader_Chunks;  // 0x00EEC460

class NavigationDataLoader : public KSiffChunkHandler
{
public:
	virtual ~NavigationDataLoader() {} // 0x004E63E0
	virtual void Link(char*, unsigned int, void*) const override; // 0x004EB950
	virtual void Unlink(char*, unsigned int) const override; // 0x004EB980
};
