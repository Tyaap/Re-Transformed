#pragma once
// Hand-written (SlTempPrimitive.cpp): a primitive drawn
// once with vertices and indices from this thread's temporary buffer. Names of the two members
// follow their use as SlMaterial2_Platform::Set's arguments.
#include "SlMaterial2.h"
#include "SlVertexDeclaration.h"
#include "SlPrimitive.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceCounter.h"
#include <windows.h>
#include "SlRender/Common/SlPrimitiveType.h"

class SlRenderContext;
class SlTempPrimitive;

extern SlResourceCounter g_SlTempPrimitiveCounter;  // 0x00EBFFDC

class SlTempPrimitiveCreationParams
{
public:
	SlTempPrimitiveCreationParams()                                         // 0x00442A40
		: m_type(SlPrimitiveType_TriangleList), m_vertexCount(0), m_indexCount(0), m_indexSize(2), m_pass(0), m_passArg(0)
	{
	}

	unsigned int m_type;                                    // +0x0
	unsigned int m_vertexCount;                             // +0x4
	unsigned int m_indexCount;                              // +0x8
	unsigned int m_indexSize;                               // +0xC
	SlResPtr<SlMaterial2> m_material;                  // +0x10
	unsigned int m_pass;                                    // +0x14
	unsigned int m_passArg;                                 // +0x18
	SlResPtr<SlVertexDeclaration> m_declaration;       // +0x1C
};

class SlTempPrimitive_Platform
{
public:
	void Begin(SlRenderContext& context, void** vertices, void** indices);    // 0x00447B00
	void End(SlRenderContext& context);                                       // 0x00447B20

	SlTempPrimitive* m_pPrimitive;                        // +0x0
	void* m_pVertices;                                      // +0x4
	void* m_pIndices;                                       // +0x8
};

class SlTempPrimitive
{
public:
	SlTempPrimitive();                                                          // 0x00447D50
	~SlTempPrimitive()                                                          // 0x004429A0
	{
		InterlockedDecrement(&g_SlTempPrimitiveCounter.m_count);
	}
	void Create(SlRenderContext& context, SlTempPrimitiveCreationParams& params);   // 0x00447D90

	unsigned int m_type;                                    // +0x0
	unsigned int m_vertexCount;                             // +0x4
	unsigned int m_indexCount;                              // +0x8
	unsigned int m_indexSize;                               // +0xC
	SlResPtr<SlMaterial2> m_material;                  // +0x10
	unsigned int m_pass;                                    // +0x14
	unsigned int m_passArg;                                 // +0x18
	SlResPtr<SlVertexDeclaration> m_declaration;                 // +0x1C
	SlTempPrimitive_Platform m_platform;                  // +0x20
};
