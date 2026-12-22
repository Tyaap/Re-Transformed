#pragma once
// SlModelResource, the loaded data a model instance (SlModel's member) draws from, and the counted skeleton
// it holds. Both are counted like every resource (SlResPtr); the model resource's release drops its skeleton
// (freed with the animation library's hook) before it is given back (SlModel::~SlModel,
// SlResPtr<SlModelResource>::operator=). Guessed:
// the names.

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }
struct SlMeshCullTree;
#include "SlRender/Common/SlInterlocked.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlMaths/Common/SlVector4.h"

class SlRenderContext;
class SlVertexStream;
class SlVertexDeclaration;
class SlIndexStream;
class SlModelResource;

// The bounds a render command culls with.
struct SlModelCullSphere
{
	SlSimdMath::SlVector4 m_sphere; // +0x00 the centre, the radius in w
	SlSimdMath::SlVector4 m_boxCentre; // +0x10 the box of the same mesh
	SlSimdMath::SlVector4 m_boxExtent; // +0x20
};

// the Direct3D side of a model resource: its streams and declarations, loaded with the data in the
// buffer pointers, get their Direct3D objects made from it (SlRenderContext work) when registered
class SlModelResource_Platform
{
public:
	void Register(SlRenderContext& context);  // 0x00428B30
	void UnRegister();  // 0x00428D70

	SlModelResource* m_pResource; // +0x00 the resource it is part of
	unsigned int m_numVertexStreams; // +0x04
	SlVertexStream* m_pVertexStreams; // +0x08
	unsigned int m_numDeclarations; // +0x0C
	SlVertexDeclaration* m_pDeclarations; // +0x10
	SlIndexStream* m_pIndexStream; // +0x14
	SlIndexStream* m_pIndexStream2; // +0x18
};

class SlModelResource : public SlResourceHeader
{
public:
	// the skeleton's reference dropped (the last frees it)
	~SlModelResource()
	{
	}

	// the bind pose taken from the skeleton, then the Direct3D objects made
	void Register(SlRenderContext& context)
	{
		if (m_pSkeleton.IsValid())
		{
			m_pBindMatrices = m_pSkeleton->m_pBindMatrices;
			m_pBindFloats = m_pSkeleton->m_pBindFloats;
		}
		m_platform.Register(context);
	}

	SlResPtr<SlSkeleton> m_pSkeleton; // +0x0C
	unsigned int m_passFlags; // +0x10 the passes its models take part in
	unsigned int m_boneCount; // +0x14 the bones a pose has
	SlSimdMath::SlMatrix4* m_pBindMatrices; // +0x18 the bone matrices of the bind pose
	unsigned int m_userFloatCount; // +0x1C the user floats a pose has
	float* m_pBindFloats; // +0x20 the user floats of the bind pose
	unsigned int m_meshCount; // +0x24
	const SlMeshCullTree* m_pMeshes; // +0x28 the meshes the render segment commands draw
	const char* m_pCommands; // +0x2C the render commands (up to the end command 2)
	unsigned int m_cullSphereCount; // +0x30
	const SlModelCullSphere* m_pCullSpheres; // +0x34 what the commands cull with
	int m_centreBone; // +0x38 the bone the bounds centre follows (-1: none)
	int m_boundsBone; // +0x3C the bone the bounding box follows (-1: none)
	int m_rootBone; // +0x40 the bone the instances' pose base follows (-1: none)
	SlModelResource_Platform m_platform; // +0x44
};
