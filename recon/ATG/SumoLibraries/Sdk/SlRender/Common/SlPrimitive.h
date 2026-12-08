#pragma once
// A primitive (one draw call of the render library), its platform part and its creation parameters:
// - SlPrimitiveCreationParams: the primitive type, the vertex and index ranges and the material pass, the material, the
// vertex declaration, eight vertex streams and the index stream (counted references);
// - SlPrimitive, a counted render resource: the same, then its platform part;
// - SlPrimitive_Platform: the primitive count is (index count - the type's leading indices) / indices per primitive.
// Guessed: the member names (the ranges from Direct3D's DrawIndexedPrimitive arguments and the particle system's
// "BV VS BI IC" print).
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlVertexDeclaration.h"

class SlMaterial2;
class SlVertexStream;
class SlIndexStream;
class SlRenderContext;
class SlPrimitive;

class SlPrimitiveCreationParams;
typedef void (*SlPrimitiveDrawCallback)(const SlPrimitiveCreationParams*, SlRenderContext&, bool);

class SlPrimitiveCreationParams
{
public:
	SlPrimitiveCreationParams();  // 0x004454A0
	~SlPrimitiveCreationParams();  // 0x0051B000

	unsigned int m_type; // +0x00 (3 by default)
	int m_baseVertex; // +0x04
	unsigned int m_minIndex; // +0x08
	unsigned int m_vertexCount; // +0x0C
	unsigned int m_startIndex; // +0x10
	unsigned int m_indexCount; // +0x14
	unsigned int m_pass; // +0x18
	SlResPtr<SlMaterial2> m_material; // +0x1C
	SlResPtr<SlVertexDeclaration> m_declaration; // +0x20
	SlResPtr<SlVertexStream> m_streams[8]; // +0x24
	SlResPtr<SlIndexStream> m_indices; // +0x44
	void* m_callbackData; // +0x48 (runtime primitives)
	SlPrimitiveDrawCallback m_callback; // +0x4C (runtime primitives)
};

class SlPrimitive_Platform
{
public:
	void CalcNumPrims();  // 0x00447870

	SlPrimitive* m_pPrimitive; // +0x0 the primitive this is part of
	unsigned int m_primCount; // +0x4
};

class SlPrimitive : public SlResourceHeader
{
public:
	SlPrimitive();  // 0x004455C0
	~SlPrimitive();  // 0x004456F0
	void Create(SlRenderContext& context, SlPrimitiveCreationParams* params);  // 0x004457F0
	void Draw(SlRenderContext& context);  // 0x00445980
	// Sets the draw range, then works out the primitive count again.
	void SetDrawRange(int baseVertex, unsigned int minIndex, unsigned int vertexCount, unsigned int startIndex,
		unsigned int indexCount)  // 0x00524CC0
	{
		m_baseVertex = baseVertex;
		m_minIndex = minIndex;
		m_vertexCount = vertexCount;
		m_startIndex = startIndex;
		m_indexCount = indexCount;
		m_platform.CalcNumPrims();
	}

	unsigned int m_type; // +0x0C
	int m_baseVertex; // +0x10 "BV"
	unsigned int m_minIndex; // +0x14
	unsigned int m_vertexCount; // +0x18 "VS"
	unsigned int m_startIndex; // +0x1C "BI"
	unsigned int m_indexCount; // +0x20 "IC"
	unsigned int m_pass; // +0x24
	SlResPtr<SlMaterial2> m_material; // +0x28
	SlResPtr<SlVertexDeclaration> m_declaration; // +0x2C
	SlResPtr<SlVertexStream> m_streams[8]; // +0x30
	SlResPtr<SlIndexStream> m_indices; // +0x50
	SlPrimitive_Platform m_platform; // +0x54
};

SlResPtr<SlPrimitive> SlPrimitive_Create();  // 0x0051AF80
