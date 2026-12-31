// The layouts of the other resources: skeletons, animations, models, their streams, visibility data, collision shapes and water
// surfaces. Vertices, indices, matrices and an animation's or skeleton's tables have no pointers and are copied as they are.
#include "ResourceLayouts.h"
#include "Libraries/Water/Common/Water13Quad.h"
#include "Libraries/Water/Common/Water13Renderable.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "Libraries/Water/Common/Water13SimulationProperties.h"
#include "Libraries/Water/Common/Water13SimulationQuad.h"
#include "Libraries/Water/Common/WaterSimulationBatch.h"
#include "SlAnimation/Common/SlAnimation.h"
#include "SlModel/Common/SlModel.h"
#include "SlModel/Common/SlModelResource.h"
#include "SlModel/Common/SlPvsData.h"
#include "SlModel/Common/SlPvsTypes.h"
#include "SlPhysics/Common/Shared/SlResourceMesh.h"
#include "SlPhysics/Common/SlResourceCollision.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlDdsFile.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlSkeleton/Common/SlSkeleton.h"

// no pointers: the same in both builds
DC_PLAIN_CLASS(Water13GridCell)
DC_PLAIN_CLASS(Water13QuadPatch)
DC_PLAIN_CLASS(Water13SimulationQuad)
DC_PLAIN_CLASS(SlAnimDataSumo)
DC_PLAIN_CLASS(SlMeshCullNode)
DC_PLAIN_CLASS(SlMorphData)
DC_PLAIN_CLASS(SlModelCullSphere)
DC_PLAIN_CLASS(SlResourceMeshCell)
DC_PLAIN_CLASS(SlResourceMeshCompactNode)
DC_PLAIN_CLASS(SlResourceMeshNode)
DC_PLAIN_CLASS(SlResourceMeshDataSingleTriangleFloat)
DC_PLAIN_CLASS(SlResourceMeshWord)
DC_PLAIN_CLASS(SlConstantRegisterRange)
DC_PLAIN_CLASS(SlConstantRegisterTable)
DC_PLAIN_CLASS(SlRenderState)
DC_PLAIN_CLASS(SlVertexAttribute)
DC_PLAIN_CLASS(SlDdsFile)
DC_PLAIN_CLASS(SlSkeletonData)

// Libraries/Water/Common/WaterSimulationBatch.h
DC_BEGIN(WaterSimulationBatch)
	DC_FIELD(m_pData, 0x0)
	DC_FIELD(m_vertexCount, 0x4)
	DC_FIELD(m_indexCount, 0x8)
	DC_FIELD(m_firstIndex, 0xC)
	DC_FIELD(m_firstVertex, 0x10)
DC_END(0x14)

// Libraries/Water/Common/Water13Renderable.h
DC_BEGIN(Water13Renderable)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_version, 0xC)
	DC_FIELD(m_bounds, 0x10)
	DC_FIELD(m_fillTop, 0x30)
	DC_FIELD(m_fillInvSlope, 0x40)
	DC_FIELD(m_cellCount, 0x50)
	DC_FIELD(m_quadCount, 0x54)
	DC_FIELD(m_pCells, 0x58)
	DC_FIELD(m_pPatches, 0x5C)
	DC_FIELD(m_debugFlags, 0x60)
	DC_FIELD(m_pSplash, 0x64)
	DC_FIELD(m_shader, 0x68)
	DC_FIELD(m_batch, 0x70)
	DC_FIELD(m_sortDepth, 0x84)
DC_END(0x88)

// Libraries/Water/Common/Water13SimulationQuad.h
namespace
{
	// a node's children have the layout that is not complete before it
	const DataConvert::SetupPointerTable* SelectQuadNode(unsigned int quad);
}

DC_BEGIN(Water13SimulationQuadNode)
	DC_FIELD(m_min, 0x0)
	DC_FIELD(m_max, 0x10)
	DC_FIELD(m_quad, 0x20)
	DC_ONE_BY_TYPE(m_children, 0x24, SelectQuadNode, m_quad)
DC_END(0x30)

namespace
{
	const DataConvert::SetupPointerTable* SelectQuadNode(unsigned int)
	{
		return &DataConvert::LayoutOf<Water13SimulationQuadNode>::kLayout;
	}
}

// Libraries/Water/Common/Water13Simulation.h
DC_BEGIN(Water13Simulation)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_version, 0xC)
	DC_FIELD(m_matrix, 0x10)
	DC_FIELD(m_inverseMatrix, 0x50)
	DC_FIELD(m_cellCount, 0x90)
	DC_FIELD(m_quadCount, 0x94)
	DC_FIELD(m_pCells, 0x98)
	DC_FIELD(m_pQuads, 0x9C)
	DC_ONE(m_pQuadTree, 0xA0, Water13SimulationQuadNode)
	DC_ONE(m_pProperties, 0xA4, Water13SimulationProperties)
	DC_FIELD(m_pSplashes, 0xA8)
	DC_FIELD(m_maxFillValue, 0xAC)
DC_END(0xB0)

// SlAnimation/Common/SlAnimation.h
DC_BEGIN(SlAnimation)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_pHeader, 0xC)
	DC_FIELD(m_pSkeleton, 0x10)
	DC_FIELD(m_unknown14, 0x14)
DC_END(0x20)

// SlRender/PcDx9/SlIndexStream_Platform.h
DC_BEGIN(SlIndexStream_Platform)
	DC_FIELD(m_pOwner, 0x0)
	DC_FIELD(m_pIndexBuffer, 0x4)
	DC_FIELD(m_lockFlags, 0x8)
	DC_FIELD(m_pInitialData, 0xC)
	DC_FIELD(m_usage, 0x10)
	DC_FIELD(m_pool, 0x14)
DC_END(0x18)

// SlRender/Common/SlIndexStream.h
DC_BEGIN(SlIndexStream)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_indexCount, 0xC)
	DC_FIELD(m_indexSize, 0x10)
	DC_FIELD(m_platform, 0x14)
DC_END(0x2C)

// SlRender/PcDx9/SlVertexDeclaration_Platform.h
DC_BEGIN(SlVertexDeclaration_Platform)
	DC_FIELD(m_pOwner, 0x0)
	DC_FIELD(m_pDeclaration, 0x4)
DC_END(0x8)

// SlRender/Common/SlVertexDeclaration.h
DC_BEGIN(SlVertexDeclaration)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_numElements, 0xC)
	DC_FIELD(m_pElements, 0x10)
	DC_FIELD(m_platform, 0x14)
DC_END(0x1C)

// SlRender/PcDx9/SlVertexStream_Platform.h
DC_BEGIN(SlVertexStream_Platform)
	DC_FIELD(m_pOwner, 0x0)
	DC_FIELD(m_pVertexBuffer, 0x4)
	DC_FIELD(m_lockFlags, 0x8)
	DC_FIELD(m_pInitialData, 0xC)
	DC_FIELD(m_usage, 0x10)
	DC_FIELD(m_pool, 0x14)
DC_END(0x18)

// SlRender/Common/SlVertexStream.h
DC_BEGIN(SlVertexStream)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_vertexCount, 0xC)
	DC_FIELD(m_stride, 0x10)
	DC_FIELD(m_platform, 0x14)
DC_END(0x2C)

// SlModel/Common/SlModel.h
DC_BEGIN(SlMeshCullTree)
	DC_FIELD(m_unknown0, 0x0)
	DC_FIELD(m_instanced, 0x2)
	DC_FIELD(m_unknown4, 0x4)
	DC_FIELD(m_firstVertex, 0x8)
	DC_FIELD(m_baseIndex, 0xC)
	DC_FIELD(m_drawWhole, 0x10)
	DC_FIELD(m_pNodes, 0x14)
	DC_FIELD(m_pDeclaration, 0x18)
	DC_FIELD(m_pStream0, 0x1C)
	DC_FIELD(m_pFrameStream, 0x20)
	DC_FIELD(m_pStream2, 0x24)
	DC_FIELD(m_pIndexStream, 0x28)
	DC_FIELD(m_pSkinWeights, 0x2C)
	DC_FIELD(m_pSkinIndices, 0x30)
	DC_FIELD(m_pMorphData, 0x34)
DC_END(0x38)

// SlModel/Common/SlModelResource.h
DC_BEGIN(SlModelResource_Platform)
	DC_FIELD(m_pResource, 0x0)
	DC_FIELD(m_numVertexStreams, 0x4)
	DC_ITEMS(m_pVertexStreams, 0x8, SlVertexStream, m_numVertexStreams)
	DC_FIELD(m_numDeclarations, 0xC)
	DC_ITEMS(m_pDeclarations, 0x10, SlVertexDeclaration, m_numDeclarations)
	DC_ONE(m_pIndexStream, 0x14, SlIndexStream)
	DC_ONE(m_pIndexStream2, 0x18, SlIndexStream)
DC_END(0x1C)

DC_BEGIN(SlModelResource)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_pSkeleton, 0xC)
	DC_FIELD(m_passFlags, 0x10)
	DC_FIELD(m_boneCount, 0x14)
	DC_FIELD(m_pBindMatrices, 0x18)
	DC_FIELD(m_userFloatCount, 0x1C)
	DC_FIELD(m_pBindFloats, 0x20)
	DC_FIELD(m_meshCount, 0x24)
	DC_ITEMS_TO_NEXT(m_pMeshes, 0x28, SlMeshCullTree)
	DC_FIELD(m_pCommands, 0x2C)
	DC_FIELD(m_cullSphereCount, 0x30)
	DC_FIELD(m_pCullSpheres, 0x34)
	DC_FIELD(m_centreBone, 0x38)
	DC_FIELD(m_boundsBone, 0x3C)
	DC_FIELD(m_rootBone, 0x40)
	DC_FIELD(m_platform, 0x44)
DC_END(0x60)

// SlModel/Common/SlModel.h
DC_BEGIN(SlModel_Platform)
	DC_FIELD(m_pModel, 0x0)
DC_END(0x4)

// a byte of a model's work area, which is all 0 in the files and larger in a 64-bit build (SlModel::WorkAreaStreams)
namespace
{
	struct ModelWorkAreaByte;
}
template <> struct DataConvert::LayoutOf<ModelWorkAreaByte>
{
	static constexpr DataConvert::Member kMembers[] = { DataConvert::MakePlain<char, 0x0, 0>() };
	static constexpr DataConvert::SetupPointerTable kLayout = { "ModelWorkAreaByte", 1, SlModel::kWorkAreaScale, 1, kMembers, 1 };
};

DC_BEGIN(SlModel)
	DC_IN(SlResourceHeader)
	DC_ONE(m_pResource, 0xC, SlModelResource)
	DC_FIELD(m_centre, 0x10)
	DC_FIELD(m_boxCentre, 0x20)
	DC_FIELD(m_boxExtent, 0x30)
	DC_FIELD(m_materialCount, 0x40)
	DC_POINTERS(m_pMaterials, 0x44, m_materialCount)
	DC_FIELD(m_pBones, 0x48)
	DC_FIELD(m_pBoneFloats, 0x4C)
	DC_FIELD(m_frame, 0x50)
	DC_FIELD(m_workAreaSize, 0x54)
	DC_ITEMS(m_pWorkArea, 0x58, ModelWorkAreaByte, m_workAreaSize)
	DC_FIELD(m_platform, 0x5C)
DC_END(0x60)

// SlModel/Common/SlPvsTypes.h
DC_BEGIN(SlPvsTreeNode)
	DC_FIELD(m_split, 0x0)
	DC_FIELD(m_low, 0x4)
	DC_FIELD(m_high, 0x6)
	DC_FIELD(m_pVolumes, 0x8)
DC_END(0xC)

// SlModel/Common/SlPvsData.h
DC_BEGIN(SlPvsData)
	DC_FIELD(m_nameHash, 0x0)
	DC_FIELD(m_pName, 0x4)
	DC_FIELD(m_refCount, 0x8)
	DC_ITEMS_TO_NEXT(m_pTree, 0xC, SlPvsTreeNode)
	DC_FIELD(m_volumeCount, 0x10)
	DC_FIELD(m_pVolumeTransforms, 0x14)
	DC_FIELD(m_visibilityOff, 0x18)
	DC_FIELD(m_objectCount, 0x1C)
	DC_FIELD(m_pObjectTransforms, 0x20)
	DC_FIELD(m_wordsPerVolume, 0x24)
	DC_FIELD(m_pVisibilityBits, 0x28)
DC_END(0x2C)

// SlPhysics/Common/Shared/SlResourceMesh.h
DC_BEGIN(SlResourceMeshStrips)
	DC_FIELD(m_pCells, 0x0)
	DC_FIELD(m_pMaterials, 0x4)
DC_END(0x8)

DC_BEGIN(SlCollisionResourceLeafNode)
	DC_FIELD(m_triangleCount, 0x0)
	DC_ONE(m_pStrips, 0x4, SlResourceMeshStrips)
	DC_FIELD(m_leafData, 0x8)
DC_END(0xC)

// a leaf of the kinds with a single triangle
namespace
{
	struct SlResourceMeshTriangleLeaf : SlCollisionResourceLeafNode {};
}

DC_BEGIN(SlResourceMeshTriangleLeaf)
	DC_FIELD(m_triangleCount, 0x0)
	DC_FIELD(m_pTriangle, 0x4)
	DC_FIELD(m_leafData, 0x8)
DC_END(0xC)

namespace
{
	const DataConvert::SetupPointerTable* SelectMeshLeaf(unsigned int kind)
	{
		return kind == SlResourceMeshSection::kStrippedFloats || kind == SlResourceMeshSection::kStrippedVectors
			? &DataConvert::LayoutOf<SlCollisionResourceLeafNode>::kLayout : &DataConvert::LayoutOf<SlResourceMeshTriangleLeaf>::kLayout;
	}
}

DC_BEGIN(SlResourceMeshSection)
	DC_FIELD(m_kind, 0x0)
	DC_FIELD(_unknown4, 0x4)
	DC_FIELD(m_nodeCount, 0x8)
	DC_FIELD(m_pNodes, 0xC)
	DC_FIELD(_unknown10, 0x10)
	DC_TO_NEXT_BY_TYPE(m_pLeaves, 0x14, SelectMeshLeaf, m_kind)
DC_END(0x18)

DC_BEGIN(SlCollisionMaterial)
	DC_FIELD(m_collisionMaterial, 0x0)
	DC_FIELD(m_surfaceType, 0x4)
	DC_FIELD(m_unknown8, 0x8)
	DC_FIELD(m_pName, 0xC)
DC_END(0x10)

DC_BEGIN(SlResourceMesh)
	DC_FIELD(m_materialCount, 0x0)
	DC_POINTERS_TO(m_ppMaterials, 0x4, SlCollisionMaterial, m_materialCount)
	DC_FIELD(m_sectionCount, 0x8)
	DC_POINTERS_TO(m_ppSections, 0xC, SlResourceMeshSection, m_sectionCount)
DC_END(0x10)

// SlPhysics/Common/SlResourceCollision.h
DC_BEGIN(SlCollisionBoxDesc)
	DC_FIELD(m_halfExtents, 0x0)
DC_END(0xC)

DC_BEGIN(SlCollisionSphereDesc)
	DC_FIELD(m_radius, 0x0)
DC_END(0x4)

DC_BEGIN(SlCollisionCylinderDesc)
	DC_FIELD(m_halfHeight, 0x0)
	DC_FIELD(m_radius, 0x4)
DC_END(0x8)

DC_BEGIN(SlCollisionGroupDesc)
	DC_FIELD(m_count, 0x0)
	DC_FIELD(m_pTransforms, 0x4)
	DC_FIELD(m_pTypes, 0x8)
	DC_POINTERS(m_pShapes, 0xC, m_count)
DC_END(0x10)

namespace
{
	const DataConvert::SetupPointerTable* SelectShape(unsigned int type)
	{
		switch (type)
		{
		case SlResourceCollision::kShape_Mesh: return &DataConvert::LayoutOf<SlResourceMesh>::kLayout;
		case SlResourceCollision::kShape_Box: return &DataConvert::LayoutOf<SlCollisionBoxDesc>::kLayout;
		case SlResourceCollision::kShape_Sphere: return &DataConvert::LayoutOf<SlCollisionSphereDesc>::kLayout;
		case SlResourceCollision::kShape_Cylinder: return &DataConvert::LayoutOf<SlCollisionCylinderDesc>::kLayout;
		case SlResourceCollision::kShape_Group: return &DataConvert::LayoutOf<SlCollisionGroupDesc>::kLayout;
		}
		return 0;
	}
}

DC_BEGIN(SlResourceCollision)
	DC_FIELD(m_header, 0x0)
	DC_FIELD(m_pName, 0x14)
	DC_FIELD(m_shapeType, 0x18)
	DC_ONE_BY_TYPE(m_pShapeData, 0x1C, SelectShape, m_shapeType)
DC_END(0x20)

// SlSkeleton/Common/SlSkeleton.h
DC_BEGIN(SlSkeleton)
	DC_IN(SlResourceHeader)
	DC_FIELD(m_pHeader, 0xC)
	DC_POINTERS_RELOCATED(m_pJointNames, 0x10)
	DC_FIELD(m_pJointNameHashes, 0x14)
	DC_POINTERS_RELOCATED(m_pChannelNodeNames, 0x18)
	DC_POINTERS_RELOCATED(m_pChannelAttributeNames, 0x1C)
	DC_FIELD(m_pBindMatrices, 0x20)
	DC_FIELD(m_pBindFloats, 0x24)
	DC_FIELD(m_unknown28, 0x28)
DC_END(0x30)

namespace
{
	const DataConvert::ResourceType kTypes[] =
	{
		{ "SlAnim", &DataConvert::LayoutOf<SlAnimation>::kLayout },
		{ "SlModel", &DataConvert::LayoutOf<SlModel>::kLayout },
		{ "SlSkeleton", &DataConvert::LayoutOf<SlSkeleton>::kLayout },
		{ "SlResourceCollision", &DataConvert::LayoutOf<SlResourceCollision>::kLayout },
		{ "Water13Simulation", &DataConvert::LayoutOf<Water13Simulation>::kLayout },
		{ "Water13Renderable", &DataConvert::LayoutOf<Water13Renderable>::kLayout },
		{ "SlPvsData", &DataConvert::LayoutOf<SlPvsData>::kLayout },
	};
}

const DataConvert::ResourceType* DataConvert::GetModelTypes(unsigned int* count)
{
	*count = sizeof(kTypes) / sizeof(kTypes[0]);
	return kTypes;
}
