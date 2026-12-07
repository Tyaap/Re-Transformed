#pragma once
#include <map>
#include "NavFileHandle.h"

class KSiffLoader
{
public:
    template <typename T> void RegisterChunkHandler();
    // RegisterChunkHandler<NavigationDataLoader>();  // 0x004E6570
};

void __stdcall KSiffLoader_LinkFile(NavFileHandle file);    // 0x004EAB80
void __stdcall KSiffLoader_UnlinkFile(NavFileHandle file);  // 0x004EAC40

class KSiffChunkHandler;
extern std::map<unsigned int, KSiffChunkHandler*> g_KSiffLoader_ChunkHandlers;   // 0x00EEC450
