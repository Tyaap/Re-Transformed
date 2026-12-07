#pragma once
#include "SiffChunkHandler.h"

class QuickLookupLoader : public SiffChunkHandler
{
public:
    virtual void Link(char*, unsigned int, bool, void*, const char*) const override; // 0x004EFC00
    virtual void Unlink(char*, unsigned int, void*) const override; // 0x004EFC40
};
