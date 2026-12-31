#pragma once
#include "NavFileHandle.h"
#include <map>

class KSiffLoader
{
public:
	template <typename T> void RegisterChunkHandler();
	// RegisterChunkHandler<NavigationDataLoader>();  // 0x004E6570
};

void __stdcall KSiffLoader_LinkFile(KSiffFileHandle file);  // 0x004EAB80
void __stdcall KSiffLoader_UnlinkFile(KSiffFileHandle file);  // 0x004EAC40

class KSiffChunkHandler;
extern std::map<unsigned int, KSiffChunkHandler*> g_KSiffLoader_ChunkHandlers;  // 0x00EEC450
