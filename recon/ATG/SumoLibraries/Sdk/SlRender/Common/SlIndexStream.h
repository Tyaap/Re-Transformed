#pragma once
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlVertexStream;

class SlRenderContext;

// Base class given by hand (docs/Overrides.csv).
class SlIndexStream : public SlResourceHeader
{
public:
    SlIndexStream();  // 0x00445D70
    ~SlIndexStream();  // 0x00445E00
    void Create(SlRenderContext&, void*);  // 0x00445E30

    unsigned int m_indexCount; // +0xC
    unsigned int m_indexSize; // +0x10
    SlIndexStream_Platform m_platform; // +0x14
};

SlResPtr<SlVertexStream> SlVertexStream_Create();  // 0x00425750
SlResPtr<SlIndexStream> SlIndexStream_Create();    // 0x0046A010

struct SlResourceCounter;
extern SlResourceCounter g_SlIndexStreamCounter;  // 0x00EBFFB8
