#pragma once
#include "SiffChunkHandler.h"

class SceneLoader : public SiffChunkHandler
{
public:
    virtual void Link(char*, unsigned int, bool, void*, const char*) const override; // 0x004EF9B0
    virtual void Unlink(char*, unsigned int, void*) const override; // 0x004EF9D0
};
