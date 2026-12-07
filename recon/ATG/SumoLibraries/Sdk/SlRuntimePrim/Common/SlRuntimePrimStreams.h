#pragma once
// Hand-written (docs/Overrides.csv: hand). What a runtime primitive render buffer is made of, from the code
// (SlRuntimePrim.cpp):
// - SlRuntimePrimStreamPair, 0x1C bytes: a vertex and an index stream, locked for the whole of a frame's writing, with
// the running counts of what has been handed out of them. The render buffer has one for each vertex format. The
// original has a template per format; one class is written here, with an allocation function for each format;
// - SlRtPrimitive, 0x54 bytes: the creation parameters of one draw and the key it is sorted by;
// - the packets: where the caller of GetPosCol[Tex]Buffer writes its indices and vertices.
// Guessed: the member names of the pair and the packets; the vertex members (from the two vertex declarations of
// SlRuntimePrim::Init_RT_Task).
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"

class SlRenderContext;

struct SlPrimVertex_PosCol
{
	float m_position[3];        // +0x0
	unsigned int m_colour;      // +0xC
};

struct SlPrimVertex_PosColTex
{
	float m_position[3];        // +0x0
	unsigned int m_colour;      // +0xC
	float m_texCoord[2];        // +0x10
};

class SlPrimPacket_PosCol
{
public:
	SlPrimPacket_PosCol() : m_pIndices(0), m_pVertices(0), m_baseVertex(0)
	{
	}

	unsigned int* m_pIndices;               // +0x0
	SlPrimVertex_PosCol* m_pVertices;     // +0x4
	unsigned int m_baseVertex;              // +0x8 (the primitive's vertices so far)
};

class SlPrimPacket_PosColTex
{
public:
	SlPrimPacket_PosColTex() : m_pIndices(0), m_pVertices(0), m_baseVertex(0)
	{
	}

	unsigned int* m_pIndices;               // +0x0
	SlPrimVertex_PosColTex* m_pVertices;  // +0x4
	unsigned int m_baseVertex;              // +0x8 (the primitive's vertices so far)
};

class SlRuntimePrimStreamPair
{
public:
	SlRuntimePrimStreamPair()
		: m_pVertices(0), m_pIndices(0), m_indexCount(0), m_vertexCount(0), m_locked(0)
	{
	}
	~SlRuntimePrimStreamPair();                                                 // 0x00629190

	int AllocatePosCol(unsigned int numIndices, unsigned int numVertices,
		unsigned int** outIndices, SlPrimVertex_PosCol** outVertices);        // 0x00628500
	int AllocatePosColTex(unsigned int numIndices, unsigned int numVertices,
		unsigned int** outIndices, SlPrimVertex_PosColTex** outVertices);  // 0x00628560
	void Lock(SlRenderContext& context);                                      // 0x00629060
	void Unlock(SlRenderContext& context);
	bool IsLost() const;
	void Forget();
	void SetVertexStream(SlResPtr<SlVertexStream> stream);                 // 0x00629410
	void SetIndexStream(SlResPtr<SlIndexStream> stream);                   // 0x006294D0

	void* m_pVertices;                          // +0x0  while locked
	unsigned int* m_pIndices;                   // +0x4  while locked
	unsigned int m_indexCount;                  // +0x8  handed out since the lock
	unsigned int m_vertexCount;                 // +0xC  handed out since the lock
	int m_locked;                               // +0x10
	SlResPtr<SlIndexStream> m_indexStream;     // +0x14
	SlResPtr<SlVertexStream> m_vertexStream;   // +0x18
};

struct SlRtPrimitive : public SlPrimitiveCreationParams
{
	void Reset(bool);                           // 0x00628730

	unsigned int m_sortKey;                     // +0x50
};

// back to the state of the creation parameters' constructor (the pass is left alone); a header inline (no Wii U symbol
// of its own): its first user is SlRuntimePrim.
inline void SlRtPrimitive::Reset(bool)
{
	m_type = SlPrimitiveType_TriangleList;
	m_baseVertex = 0;
	m_minIndex = 0;
	m_vertexCount = 0;
	m_startIndex = 0;
	m_indexCount = 0;
	m_material.Reset();
	m_declaration.Reset();
	for (unsigned int stream = 0; stream < 8; ++stream)
	{
		m_streams[stream].Reset();
	}
	m_indices.Reset();
	m_callbackData = 0;
	m_callback = 0;
	m_sortKey = 0xFFFFFFFF;
}
