#pragma once
#include "SiffChunkHandler.h"

class ObjectLoader : public SiffChunkHandler
{
public:
    virtual void Link(char*, unsigned int, bool, void*, const char*) const override; // 0x004EFA30
    virtual void Unlink(char*, unsigned int, void*) const override; // 0x004EFA50
};
