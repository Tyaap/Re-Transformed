#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffChunkHandler.h"

class ST_CustomTextureLoader : public SiffChunkHandler
{
public:
    virtual ~ST_CustomTextureLoader() {} // 0x004EF970
    virtual void Link(char*, unsigned int, bool, void*, const char*) const override; // 0x004A18D0
    virtual void Unlink(char*, unsigned int, void*) const override; // 0x004A1900
};
