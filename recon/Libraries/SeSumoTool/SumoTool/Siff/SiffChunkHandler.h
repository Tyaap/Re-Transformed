#pragma once

namespace Siff { namespace Relocation { class Entry; }}

class SiffChunkHandler
{
public:
	virtual ~SiffChunkHandler(); // 0x004EF970
	virtual void Relocate(char* base, const Siff::Relocation::Entry* entries) const; // 0x00497B10
	virtual void Link(char*, unsigned int, bool, void*, const char*) const = 0;
	virtual void Unlink(char*, unsigned int, void*) const = 0;
};
