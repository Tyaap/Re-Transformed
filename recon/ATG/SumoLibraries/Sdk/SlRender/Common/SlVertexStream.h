#pragma once
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

class SlRenderContext;

class SlVertexStream : public SlResourceHeader
{
public:
	void Unlock(SlRenderContext&);  // 0x00429340
	SlVertexStream();  // 0x00445C90
	~SlVertexStream();  // 0x00445D10
	void Create(SlRenderContext& context, void* params);  // 0x00445D40

	unsigned int m_vertexCount; // +0xC
	unsigned int m_stride; // +0x10
	SlVertexStream_Platform m_platform; // +0x14
};

struct SlResourceCounter;
extern SlResourceCounter g_SlVertexStreamCounter;  // 0x00EBFFAC
