#pragma once
// Hand-written: SlModelResource, the loaded data a model instance (SlModel's member) draws from, and the
// animation library's counted resource it holds. Both are counted like every resource (SlResPtr); the
// model resource's release drops its animation resource (freed with the animation library's hook) before
// it is given back (SlModel::~SlModel, SlResPtr<SlModelResource>::operator=).
// Known: the fields models and entities read: the pass flags a scene model takes (bit 4 left out:
// SlSceneModel::SetModel), the bind pose a pose falls back to (SlModel::SetPose), the render commands
// (SlModel::ReleaseWorkArea) and the bones the bounds follow (-1: none). The size is unknown (a file
// resource; nothing here allocates one).
// Guessed: the names. Not verified against the running game.

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }
struct SlMeshCullTree;
#include "SlRender/Common/SlInterlocked.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

class SlRenderContext;
class SlVertexStream;
class SlVertexDeclaration;
class SlIndexStream;

#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include "SlSceneManager/Common/SlResPtr.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

// The bounds a render command culls with.
struct SlModelCullSphere
{
	SlSimdMath::SlVector4 m_sphere;       // +0x00 the centre, the radius in w
	char m_unknown10[0x20];
};

// the animation library's resource a model resource keeps (only its count is known)
class SlAnimResource
{
public:
	char m_unknown0[0x8];
	long m_refCount;                        // +0x08
	char m_unknownC[0x14];
	SlSimdMath::SlMatrix4* m_pBindMatrices; // +0x20 the bone matrices of the bind pose
	float* m_pBindFloats;                   // +0x24 the user floats of the bind pose
};

// an animation resource is freed through the animation library's hook (no destructor runs)
template <>
struct SlResPtrFree<SlAnimResource>
{
	static void Free(SlAnimResource* resource)
	{
		g_SlSkeletonAllocator.m_pFree(resource);
	}
};

// the Direct3D side of a model resource: its streams and declarations, loaded with the data in the
// buffer pointers, get their Direct3D objects made from it (SlRenderContext work) when registered
class SlModelResource_Platform
{
public:
	void Register(SlRenderContext& context);                              // 0x00428B30
	void UnRegister();                                                      // 0x00428D70

	char m_unknown0[0x4];
	unsigned int m_numVertexStreams;        // +0x04
	SlVertexStream* m_pVertexStreams;     // +0x08
	unsigned int m_numDeclarations;         // +0x0C
	SlVertexDeclaration* m_pDeclarations; // +0x10
	SlIndexStream* m_pIndexStream;        // +0x14
	SlIndexStream* m_pIndexStream2;       // +0x18
};

class SlModelResource : public SlResourceHeader
{
public:
	// the animation resource's reference dropped (the last frees it)
	~SlModelResource()
	{
	}

	// the bind pose taken from the animation resource, then the Direct3D objects made
	void Register(SlRenderContext& context)
	{
		if (m_pAnimResource.IsValid())
		{
			m_pBindMatrices = m_pAnimResource->m_pBindMatrices;
			m_pBindFloats = m_pAnimResource->m_pBindFloats;
		}
		m_platform.Register(context);
	}

	SlResPtr<SlAnimResource> m_pAnimResource; // +0x0C
	unsigned int m_passFlags;               // +0x10 the passes its models take part in
	unsigned int m_boneCount;               // +0x14 the bones a pose has
	SlSimdMath::SlMatrix4* m_pBindMatrices; // +0x18 the bone matrices of the bind pose
	unsigned int m_userFloatCount;          // +0x1C the user floats a pose has
	float* m_pBindFloats;                   // +0x20 the user floats of the bind pose
	char m_unknown24[0x4];
	const SlMeshCullTree* m_pMeshes;     // +0x28 the meshes the render segment commands draw
	const char* m_pCommands;                // +0x2C the render commands (up to the end command 2)
	char m_unknown30[0x4];
	const SlModelCullSphere* m_pCullSpheres;  // +0x34 what the commands cull with
	int m_centreBone;                       // +0x38 the bone the bounds centre follows (-1: none)
	int m_boundsBone;                       // +0x3C the bone the bounding box follows (-1: none)
	int m_rootBone;                         // +0x40 the bone the instances' pose base follows (-1: none)
	SlModelResource_Platform m_platform;  // +0x44
};
