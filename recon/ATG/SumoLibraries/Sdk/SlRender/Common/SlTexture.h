#pragma once
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlRenderContext;
class SlTextureCreationParams;

// Base class given by hand (docs/Overrides.csv).
class SlTexture : public SlResourceHeader
{
public:
    SlTexture();  // 0x00440CA0
    ~SlTexture();  // 0x00440CF0 [scored]
    void Create(SlRenderContext&, const SlTextureCreationParams&);  // 0x00440DB0

    unsigned int m_width; // +0xC
    unsigned int m_height; // +0x10
    unsigned int m_depth; // +0x14
    unsigned int m_format; // +0x18
    unsigned int m_arraySize; // +0x1C
    unsigned int m_cubeMap; // +0x20
    SlTexture_Platform m_platform; // +0x24
};

SlResPtr<SlTexture> SlTexture_Create();  // 0x00443FD0

struct SlResourceCounter;
extern SlResourceCounter g_SlTextureCounter;  // 0x00EBEF24

class SlTextureCreationParams
{
public:
    SlTextureCreationParams();  // 0x00440C60 [scored]

    int m_usage; // +0x0
    unsigned int m_pool; // +0x4
    unsigned int m_width; // +0x8
    unsigned int m_height; // +0xC
    unsigned int m_depth; // +0x10
    unsigned int m_format; // +0x14
    unsigned int m_arraySize; // +0x18
    unsigned int m_renderTarget; // +0x1C
    unsigned int m_ownsSurface; // +0x20
    unsigned int m_cubeMap; // +0x24
    unsigned int m_compressed; // +0x28
    unsigned int m_creationFlags; // +0x2C
};
