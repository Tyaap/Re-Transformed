#pragma once
// Hand-written: the triangles a decal instance draws (the original's SeRender: SeDecalGeometry, held by
// SeInstanceDecalNode through SlResPtr<SeDecalGeometry> - SetDecalGeometryPtr(SlResPtr<...>),
// CreatePrimData(SeDecalPrimData&, const SeInstanceDecalNode*, SlRenderContext&)).
// Known (PC): a virtual deleting destructor, the bounding sphere, the reference count,
// the vertex arrays and counts CreatePrimData reads; the last reference deletes it through the vtable once the
// count drops below one (SlResPtr<SeDecalGeometry>::~SlResPtr), unlike the resources SlResPtr frees by default.
// SeDecalPrimData: the three streams a primitive is made from, a local of
// SeInstanceDecalNode::CreatePrimitiveTask and a field of SeDecalManager.
// SeDecalWordArray: a member of SeDefinitionDecalNode, created and destroyed only (bit 0x4000 of the flags:
// the storage is not its own).
// Guessed: the member names; what the array holds. Not verified against the running game.
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SeInstanceDecalNode;
class SlRenderContext;

class SeDecalPrimData
{
public:
	SlResPtr<SlVertexDeclaration> m_declaration;   // +0x0
	SlResPtr<SlVertexStream> m_vertices;           // +0x4
	SlResPtr<SlIndexStream> m_indices;             // +0x8
};

struct SeDecalUv
{
	float u;
	float v;
};

class SeDecalGeometry
{
public:
	virtual ~SeDecalGeometry();

	// the streams of a new primitive filled from the arrays
	void CreatePrimData(SeDecalPrimData& data, const SeInstanceDecalNode* node, SlRenderContext& context);    // 0x0053A610

	SlSimdMath::SlVector4 m_boundingSphere;   // +0x10
	volatile long m_refCount;                   // +0x20
	SlSimdMath::SlVector4* m_pPositions;      // +0x24
	SlSimdMath::SlVector4* m_pNormals;        // +0x28
	SeDecalUv* m_pUvs;                        // +0x2C
	unsigned int* m_pColours;                   // +0x30
	unsigned int m_vertexCount;                 // +0x34
	unsigned short* m_pIndices;                 // +0x38
	unsigned int m_indexCount;                  // +0x3C three per triangle
};

// the last reference deletes the geometry through its virtual destructor (a count below one)
template <>
inline void SlResPtr<SeDecalGeometry>::Release(SeDecalGeometry* resource)
{
	if (resource != 0 && InterlockedDecrement(&resource->m_refCount) < 1 && resource != 0)
	{
		delete resource;
	}
}

class SeDecalWordArray
{
public:
	SeDecalWordArray()
	{
		m_count = 0;
		m_capacity = 0;
		m_pData = 0;
		m_allocTag = 0;
		m_flags = 0;
		m_growStep = 1;
	}

	~SeDecalWordArray()
	{
		if (m_pData != 0 && (m_flags & 0x4000) == 0)
		{
			delete[] m_pData;
		}
		if (m_pData != 0)
		{
			m_pData = 0;
		}
		m_count = 0;
		m_capacity = 0;
	}

	unsigned int m_count;       // +0x0
	unsigned int m_capacity;    // +0x4
	union
	{
		unsigned int m_flags;   // +0x8
		struct
		{
			unsigned short m_lowFlags;
			unsigned short m_growStep;  // +0xA
		};
	};
	unsigned int m_unknownC;    // +0xC
	unsigned int* m_pData;      // +0x10
	unsigned int m_allocTag;   // +0x14
};
