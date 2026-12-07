#pragma once
// SiffLoader (hand-written; the generator includes it for the class): the chunk handler registry, by
// the chunk's four character code. Not verified against the running game.
#include <map>

class SiffChunkHandler;

class SiffLoader : public std::map<unsigned int, SiffChunkHandler*>
{
public:
	// Each chunk with a handler is relocated and linked; the relocation chunks are a file of their own.
	void LinkFile(char* data, unsigned int size, char* relocations, unsigned int relocationsSize, bool isAsync, void* file, const char* name);   // 0x00497B40
	void UnlinkFile(char* data, unsigned int size, void* file);   // 0x00497C10
};

extern SiffLoader g_SiffLoader_ChunkHandlers;     // 0x00EC1F34
