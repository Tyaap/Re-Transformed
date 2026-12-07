#pragma once
#include "SiffChunkHandler.h"

class FontLoader : public SiffChunkHandler
{
public:
    virtual void Link(char*, unsigned int, bool, void*, const char*) const override; // 0x004EFAB0
    virtual void Unlink(char*, unsigned int, void*) const override; // 0x004EFAD0
};
