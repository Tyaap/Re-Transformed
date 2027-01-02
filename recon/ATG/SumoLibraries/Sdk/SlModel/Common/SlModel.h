#pragma once
// SlModel, a model instance (no RTTI): the model resource it draws, its bounds, materials, pose and work area. 0x60
// bytes from the render allocator (SlModel::Create), counted (SlResPtr<SlModel>). The platform part keeps only the
// model it belongs to; its RenderInstances draws the model's instances with it. Guessed: the names of the field
// Instance copies, the two bounds fields (the box SetPose sets from m_boundsBone: a centre and an absolute extent)
// and one more.
#include "SlRender/Common/SlMaterial2.h"                  // SetMaterial (inline) assigns a material reference
#include "SlModelResource.h"
#include "SlSceneManager/Common/SlModelInstanceData.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"

struct SlModelInstanceData;
namespace SlSimdMath { class SlVector4; }

class SlModel;
class SlRenderContext;

// The type of a command in a model resource's command stream: the index of its handler in SlModel::ms_pRenderCommands (the
// names after the handlers); MaterialTexTransform / MaterialConstant are the material-anim commands (null slots of
// the table), 8 has no handler.
enum SlModelCommandType
{
	SlModelCommandType_InstanceNodesSphereSelect = 0,
	SlModelCommandType_RenderSegment = 1,
	SlModelCommandType_End = 2,
	SlModelCommandType_MaterialTexTransform = 3,
	SlModelCommandType_MaterialConstant = 4,
	SlModelCommandType_SelectLod = 5,
	SlModelCommandType_ExpandInstances = 6,
	SlModelCommandType_AllocWorkInstances = 7,
	SlModelCommandType_InstanceNodesSphere = 9,
	SlModelCommandType_InstanceNodesSelect = 10,
	SlModelCommandType_CalcBindMatrices = 11,
	SlModelCommandType_InstanceNodes = 12,
	SlModelCommandType_DynamicVertexBuffers = 13,
	SlModelCommandType_RootNodeSphere = 14,
	SlModelCommandType_RootNode = 15,
	SlModelCommandType_ExpandRoot = 16,
};

// a model resource's render command: its kind and size (up to the end command)
struct SlModelCommand
{
	short m_type; // +0x00 an SlModelCommandType
	unsigned short m_size; // +0x02 to the next command
};

// a dynamic vertex buffer's vertex count and stride (a zero in either: no buffer)
struct SlModelStreamSize
{
	unsigned short m_vertexCount; // +0x00
	unsigned short m_stride; // +0x02
};

// command 0xD: the dynamic vertex buffers the work area keeps (columns x rows counted streams)
struct SlModelCmdSetDynamicVertexBuffers : public SlModelCommand
{
	unsigned short m_columns; // +0x04
	unsigned short m_rows; // +0x06
	unsigned int m_sizesOffset; // +0x08 of the columns' SlModelStreamSize, in the command data
	int m_workAreaOffset; // +0x0C
};

// the work instances drawn: their count
struct SlModelCmdAllocWorkInstances : public SlModelCommand
{
	unsigned int m_count; // +0x04
};

// the bind matrices: the count, where the work area keeps their frame stamp and the matrices, and
// where the command data keeps the bone of each and its inverse bind matrix
struct SlModelCmdCalcBindMatrices : public SlModelCommand
{
	unsigned int m_count; // +0x04
	unsigned int m_stampOffset; // +0x08 in the work area
	unsigned int m_matricesOffset; // +0x0C in the work area
	unsigned int m_bonesOffset; // +0x10 in the command data
	unsigned int m_inverseBindOffset; // +0x14 in the command data
};

// a mesh drawn with a material: the material's animation run first (once a frame)
struct SlModelCmdRenderSegment : public SlModelCommand
{
	unsigned short m_mesh; // +0x04 of the resource's meshes
	unsigned short m_pad06; // +0x06
	unsigned int m_material; // +0x08 of the model's materials
	unsigned int m_stampOffset; // +0x0C in the work area: the frame the animation ran on
	unsigned int m_materialAnim; // +0x10 in the command data (0: none)
};

struct SlModelCmdTestVisibilityNoSpherePvsSector : public SlModelCommand
{
	short m_bone; // +0x04 -1: none
	short m_buildFrustum; // +0x06
	unsigned int m_mask; // +0x08
	unsigned int m_skip; // +0x0C
	char m_unknown10[0x4];
	unsigned int m_volumeTableOffset; // +0x14 in the command data, per visibility volume (0: not drawn)
};

struct SlModelCmdTestVisibilityPvsSector : public SlModelCommand
{
	unsigned short m_sphere; // +0x04
	short m_bone; // +0x06 -1: none
	short m_buildFrustum; // +0x08
	short m_padA;
	unsigned int m_mask; // +0x0C
	unsigned int m_skip; // +0x10
	unsigned int m_volumeTableOffset; // +0x14 in the command data, per visibility volume (0: not drawn)
};

// Each instance times each of the command's matrices.
struct SlModelCmdSetupInstances : public SlModelCommand
{
	unsigned short m_count; // +0x04
	unsigned short m_sphere; // +0x06
	unsigned int m_mask; // +0x08
	unsigned int m_matricesOffset; // +0x0C in the command data
	unsigned int m_skip; // +0x10
	unsigned int m_visibleBitsOffset; // +0x14 of the root form: count bits per visibility volume (0: none)
};

struct SlModelCmdTestVisibilityNoSphere : public SlModelCommand
{
	short m_bone; // +0x04 -1: none
	short m_floatGate; // +0x06 (Select) a user float that must be over a half, -1: none
	short m_selector; // +0x08 (Select) an instance byte, -1: none
	unsigned short m_selectorValue; // +0x0A (Select) what it must be
	unsigned int m_mask; // +0x0C
	int m_buildFrustum; // +0x10 (a short in CmdTestVisibilityNoSpherePvs)
	unsigned int m_skip; // +0x14
};

struct SlModelCmdTestVisibilityPvs : public SlModelCommand
{
	unsigned short m_sphere; // +0x04
	short m_bone; // +0x06 -1: none
	short m_unknown8;
	unsigned short m_visibleStride; // +0x0A the bits a visibility volume has
	char m_unknownC[0x4];
	unsigned int m_mask; // +0x10
	int m_buildFrustum; // +0x14
	unsigned int m_skip; // +0x18
	unsigned int m_visibleBitsOffset; // +0x1C in the command data (0: none)
};

// The selecting form of the sphere command: a user float and an instance byte gate it as in CmdTestVisibilityNoSphere.
struct SlModelCmdTestVisibility : public SlModelCommand
{
	unsigned short m_sphere; // +0x04
	short m_bone; // +0x06 -1: none
	int m_floatGate; // +0x08 a user float that must be over a half, -1: none
	short m_selector; // +0x0C an instance byte, -1: none
	unsigned short m_selectorValue; // +0x0E what it must be
	unsigned int m_mask; // +0x10
	int m_buildFrustum; // +0x14
	unsigned int m_skip; // +0x18
};

// one size range of the level of detail command (command 5): the size it covers and the selector value it gives
struct SlModelLodRange
{
	float m_min; // +0x00 the smallest size of the range
	float m_max; // +0x04 the size it ends before
	int m_value; // +0x08 the selector value it gives (its low byte)
};

// command 5: the level of detail an instance draws, chosen by the size its cull sphere has on screen
struct SlModelCmdSelectLod : public SlModelCommand
{
	unsigned short m_selector; // +0x04 the instance byte set
	unsigned short m_rangeCount; // +0x06
	unsigned short m_sphere; // +0x08
	short m_bone; // +0x0A -1: none
	SlModelLodRange m_ranges[1]; // +0x0C m_rangeCount of them
};

// A node of a mesh's bounding box tree: the index range it draws when it is drawn whole.
struct SlMeshCullNode
{
	float m_centre[3]; // +0x00
	float m_extent[3]; // +0x0C
	unsigned int m_startIndex; // +0x18
	unsigned int m_indexCount; // +0x1C
	unsigned int m_minVertex; // +0x20
	unsigned int m_numVertices; // +0x24
	short m_left; // +0x28 -1: none
	short m_right; // +0x2A -1: none
};

class SlVertexStream;
class SlVertexDeclaration;
class SlIndexStream;

// one record of a morph target: the vertex, then one bit per component of the four morphed
// attributes (in order), each set bit taking the next delta
struct SlMorphRecord
{
	unsigned short m_vertex; // +0x0
	unsigned short m_mask; // +0x2
};

// a mesh's morph targets: the target count, the component count of each of the four attributes
// (one byte each), then three tables of m_numTargets words (the user float that weights the target,
// its record count, its delta count), the records of every target and the deltas (half floats)
struct SlMorphData
{
	unsigned int m_numTargets; // +0x0
	unsigned int m_componentCounts; // +0x4
	unsigned int m_tables[1]; // +0x8
};

struct SlMeshCullTree
{
	unsigned short m_unknown0; // +0x00
	unsigned short m_instanced; // +0x02 non-zero: drawn once for all instances (the instance stream)
	unsigned int m_unknown4; // +0x04
	unsigned int m_firstVertex; // +0x08 the mesh's first vertex in its streams
	unsigned int m_baseIndex; // +0x0C added to each node's first index
	unsigned int m_drawWhole; // +0x10 1: an instance partly in view is drawn whole (no cull tree walk)
	const SlMeshCullNode* m_pNodes; // +0x14 the root comes first
	SlVertexDeclaration* m_pDeclaration; // +0x18
	SlVertexStream* m_pStream0; // +0x1C the first vertex stream
	SlVertexStream* m_pFrameStream; // +0x20 its stride gives the frame vectors per vertex
	SlVertexStream* m_pStream2; // +0x24 the third vertex stream (0: none)
	SlIndexStream* m_pIndexStream; // +0x28
	const SlSimdMath::SlVector4* m_pSkinWeights; // +0x2C one per vertex
	const int* m_pSkinIndices; // +0x30 four per vertex
	const SlMorphData* m_pMorphData; // +0x34 0: none
};

// the part of the command block the instance commands pass on (the work's)
struct SlModelDrawState
{
	unsigned int m_currentCount; // +0x00 the instances the commands now run over
	SlModelInstanceData* m_pCurrent; // +0x04
	unsigned int m_pass; // +0x08 the pass drawn
	SlMaterial2* m_pNextMaterial; // +0x0C the material to draw with (written by the command 1, RenderSegment)
	SlMaterial2* m_pMaterial; // +0x10 the material the commands set (unset at the end)
	SlSimdMath::SlMatrix4* m_pBindMatrices; // +0x14
	unsigned int m_bindCount; // +0x18
	float* m_pUserFloats; // +0x1C the model's user floats (also the morph weights)
	unsigned int m_firstThisFrame; // +0x20 the dynamic vertex buffers moved on this frame
	SlVertexStream** m_pDynamicBuffers; // +0x24 written this frame (two: positions, frames)
	SlVertexStream** m_pPreviousDynamicBuffers; // +0x28 written the frame before
	const unsigned short* m_pVolumeRoots; // +0x2C the visibility volume's root nodes (0xFFFF ends), from the root node commands
	unsigned int m_drawnCount; // +0x30 (0 at the start)
};

// the block the render commands run over (on the stack of the instance drawing)
struct SlRenderCommandWork
{
	SlSimdMath::SlMatrix4 m_viewProjection; // +0x00 the context's
	SlSimdMath::SlMatrix4 m_view; // +0x40
	SlSimdMath::SlMatrix4 m_frustum; // +0x80 the context's view-projection planes
	float m_projectionScaleY; // +0xC0 the context's projection [1][1]
	unsigned int m_rootCount; // +0xC4
	SlModelInstanceData* m_pRoots; // +0xC8 the instances drawn
	const char* m_pData; // +0xCC the command data base
	const SlModelCommand* m_pCommand; // +0xD0 the command running
	unsigned int m_next; // +0xD4 the offset of the next one
	SlModelInstanceData* m_pInstances; // +0xD8 the work instances
	int m_pvsVolume; // +0xDC the visibility volume the camera is in (the context's), -1: none
	int m_unknownE0; // +0xE0 (-1 at the start)
	SlModelDrawState m_state; // +0xE4
};

// the model's platform part: draws the model's instances
class SlModel_Platform
{
public:
	void RenderInstances(SlRenderContext& context, unsigned int count, SlModelInstanceData* instances, unsigned int mode);  // 0x00426840

	SlModel* m_pModel; // +0x00 the model it is part of
};

// A material animation: commands (up to the end command 2) that write a model's user floats into its material's
// constant buffers (SlModel::SetMaterialAnim).
struct SlMaterialAnimCommand
{
	short m_type; // +0x00 an SlModelCommandType (End, MaterialTexTransform, MaterialConstant)
	unsigned short m_size; // +0x02 to the next command
};

// the texture transform (two rows): user floats (-1: none) for the scroll, the scale and the
// rotation (degrees, about the centre)
struct SlMaterialAnimTexTransform : public SlMaterialAnimCommand
{
	short m_scrollU; // +0x04
	short m_scrollV; // +0x06 (negated)
	short m_scaleU; // +0x08
	short m_scaleV; // +0x0A
	short m_rotation; // +0x0C
	short m_buffer; // +0x0E the material's constant buffer written
};

// one user float into a constant buffer
struct SlMaterialAnimConstant : public SlMaterialAnimCommand
{
	unsigned short m_offset; // +0x04 in the buffer's data, in bytes
	short m_buffer; // +0x06 the material's constant buffer written
	short m_value; // +0x08 the user float
	unsigned short m_component; // +0x0A the vector component (its low two bits) and the kind (the rest: 0..3)
};

class SlModel : public SlResourceHeader
{
public:
	SlModel();  // 0x00421940
	~SlModel();  // 0x004219A0

	// a new, empty instance (from the render allocator), referenced
	static SlResPtr<SlModel> Create();  // 0x00537C20

	// The work area's streams and what follows them. The command's offset is for pointers of 4 bytes; larger ones have a room of
	// their own behind the work area, which is as much larger.
	char* WorkAreaStreams(const SlModelCmdSetDynamicVertexBuffers& command) const
	{
		return m_pWorkArea + (sizeof(void*) == 4 ? command.m_workAreaOffset : (m_workAreaSize + 7 & ~7) + command.m_workAreaOffset * (sizeof(void*) / 4));
	}
	// (a model in a file has its work area with it: DataConvert makes that room too)
	enum { kWorkAreaScale = sizeof(void*) == 4 ? 1 : 1 + sizeof(void*) / 4 };
	static unsigned int WorkAreaAllocSize(unsigned int size)
	{
		return size * kWorkAreaScale;
	}
	void InitWorkArea(SlRenderContext& context);  // 0x00421A80
	void SetMaterialAnim(SlRenderContext& context, SlResPtr<SlMaterial2> material, unsigned char* anim);  // 0x00424C80
	void ReleaseWorkArea();  // 0x00421CC0
	void Render(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix, unsigned int pass, unsigned int mask, unsigned int selectors);  // 0x00421E10
	void CmdAllocWorkInstances(SlRenderContext& context, SlRenderCommandWork& work); // 0x00422DB0
	void CmdTestVisibilityNoSphere(SlRenderContext& context, SlRenderCommandWork& work);  // 0x004222C0
	void CmdTestVisibilityNoSpherePvs(SlRenderContext& context, SlRenderCommandWork& work);  // 0x004226D0
	void CmdTestVisibilityNoSpherePvsSector(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00422A50
	void CmdSetupInstances(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00422E10
	void CmdSetupInstancesPvs(SlRenderContext& context, SlRenderCommandWork& work);  // 0x004230D0
	void CmdTestVisibilityPvs(SlRenderContext& context, SlRenderCommandWork& work);  // 0x004239B0
	void CmdTestVisibility(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00421EA0
	void CmdTestVisibilityPvsSector(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00423F40
	static bool s_fullDetail;  // not in the original: settings.xml's modellevel 3, always the most detailed version (CmdSelectLod)
	void CmdSelectLod(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00423500
	const SlSimdMath::SlMatrix4& GetBone(int bone) const
	{
		return m_pBones[bone];
	}
	void CmdSetDynamicVertexBuffers(SlRenderContext& context, SlRenderCommandWork& work);  // 0x004242C0
	void CmdCalcBindMatrices(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00424370
	void CmdRenderSegment(SlRenderContext& context, SlRenderCommandWork& work);  // 0x00424550
	// the instances drawn: classified, given their pose base, then the commands run over them
	void RenderInstancesCommon(SlRenderContext& context, unsigned int count, SlModelInstanceData* instances, unsigned int pass);  // 0x00424620
	typedef void (SlModel::* CommandFunc)(SlRenderContext&, SlRenderCommandWork&);
	static CommandFunc ms_pRenderCommands[17];  // 0x00BC1360 by command type
	// this instance made from another: its resource, bounds and materials (by the flags)
	void Instance(SlRenderContext& context, SlResPtr<SlModel> source, unsigned int flags);  // 0x00425350
	// the materials made the instance's own
	void InstanceMaterials(SlRenderContext& context);  // 0x004255E0
	// one of the materials replaced; an index past them is ignored.
	void SetMaterial(SlRenderContext&, unsigned int index, SlResPtr<SlMaterial2> material)
	{
		if (index < m_materialCount)
		{
			m_pMaterials[index] = material;
		}
	}
	SlResPtr<SlMaterial2> GetMaterial(unsigned int index) const;  // 0x007B7080
	// one of the materials, referenced (none past them)
	SlResPtr<SlMaterial2> GetMaterial(SlRenderContext& context, unsigned int index) const;  // 0x00542BD0
	// the pose drawn with (the bind pose's for none), the bounds following it
	void SetPose(SlRenderContext& context, SlSimdMath::SlMatrix4* matrices, float* floats);  // 0x00542260

	// the name hash (copied by Instance), the name and the count: SlResourceHeader
	SlResPtr<SlModelResource> m_pResource; // +0x0C what it draws
	SlSimdMath::SlVector4 m_centre; // +0x10 the bounds centre
	SlSimdMath::SlVector4 m_boxCentre; // +0x20 (w 1)
	SlSimdMath::SlVector4 m_boxExtent; // +0x30
	unsigned int m_materialCount; // +0x40
	SlResPtr<SlMaterial2>* m_pMaterials; // +0x44 from the render allocator
	SlSimdMath::SlMatrix4* m_pBones; // +0x48 the bone matrices drawn with
	float* m_pBoneFloats; // +0x4C the user floats drawn with (written: EntityVisibilityInfo)
	unsigned int m_frame; // +0x50 bumped with every pose (1 at first)
	unsigned int m_workAreaSize; // +0x54
	char* m_pWorkArea; // +0x58
	SlModel_Platform m_platform; // +0x5C
};
