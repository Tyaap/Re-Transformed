// A model instance: its model resource (counted; the resource's own animation resource is
// dropped with it), its materials (an array from the render allocator) and its work
// area. The resource's render commands (up to the end command 2) say where the work area keeps
// counted vertex streams (command 0xD, the dynamic vertex buffers: columns x rows of them).
#include "SlMemory/Common/SlMemory.h"
#include <malloc.h>
#include <string.h>
#include "SlModel.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlThreadScratch.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SlMaths/Common/SlSoftwareHalf.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlCore/Common/SlDebug.h"
#include "SlModelLibrary.h"
#include "SlSceneManager/Common/SlMotionVectors.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include "SlRender/PcDx9/SlRenderState_Platform.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <d3d9.h>
#include <new>
#include <string.h>

extern const SlSimdMath::SlVector4 g_SlVector4_WAxis(0.0f, 0.0f, 0.0f, 1.0f);  // 0x00AA3510
extern const SlSimdMath::SlVector4 g_SlVector4_Zero2(0.0f, 0.0f, 0.0f, 0.0f);  // 0x00AA33F0

namespace
{
	const unsigned int kWorkInstanceSize = sizeof(SlModelInstanceData);

	// the morph vertex elements' SlVertexAttribute types (Guessed: the names)
	enum
	{
		kMorphType_Half = 4,
		kMorphType_Float = 5,
		kMorphType_Packed = 6
	};
	const float kMorphMinWeight = 1e-20f;

	// the nearest depth a size is taken at (a float limit compared as a double)
	const double kSelectLodMinDepth = 0.0001f;
}

const unsigned int uiAttribList[4] = { 0, 1, 4, 5 };  // 0x00AA8408

// The w lane mask (all ones in the w lane): the frame's own w is kept.
__m128i g_SlModel_WLaneMask = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1 };  // 0x00BC1350

// the render commands by command type (a command block runs them in turn until the end command)
SlModel::CommandFunc SlModel::ms_pRenderCommands[17] =
{
	&SlModel::CmdTestVisibility,
	&SlModel::CmdRenderSegment,
	0,
	0,
	0,
	&SlModel::CmdSelectLod,
	&SlModel::CmdSetupInstances,
	&SlModel::CmdAllocWorkInstances,
	0,
	&SlModel::CmdTestVisibilityPvs,
	&SlModel::CmdTestVisibilityNoSphere,
	&SlModel::CmdCalcBindMatrices,
	&SlModel::CmdTestVisibilityNoSpherePvs,
	&SlModel::CmdSetDynamicVertexBuffers,
	&SlModel::CmdTestVisibilityPvsSector,
	&SlModel::CmdTestVisibilityNoSpherePvsSector,
	&SlModel::CmdSetupInstancesPvs
};  // 0x00BC1360

// the materials' references dropped, then the array given back to the allocator
void SlModel_FreeMaterials(SlRenderAllocator* allocator, SlResPtr<SlMaterial2>* materials, unsigned int count)
{
	if (materials == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		SlResPtr<SlMaterial2>::Release(materials[i].Get());
	}
	allocator->Free(materials);
}

// the dynamic vertex streams the work area holds, by the resource's render commands
void SlModel::ReleaseWorkArea()
{
	if (m_pResource->m_pCommands == 0)
	{
		return;
	}
	unsigned int offset = 0;
	const SlModelCommand* command = reinterpret_cast<const SlModelCommand*>(m_pResource->m_pCommands);
	while (command->m_type != SlModelCommandType_End)
	{
		if (command->m_type == SlModelCommandType_DynamicVertexBuffers)
		{
			const SlModelCmdSetDynamicVertexBuffers* const buffers = static_cast<const SlModelCmdSetDynamicVertexBuffers*>(command);
			SlResPtr<SlVertexStream>* const streams =
				reinterpret_cast<SlResPtr<SlVertexStream>*>(WorkAreaStreams(*buffers));
			// the count read again each pass
			for (unsigned short i = 0; i < buffers->m_columns * buffers->m_rows; ++i)
			{
				streams[i].Reset();
			}
		}
		offset += command->m_size;
		command = reinterpret_cast<const SlModelCommand*>(m_pResource->m_pCommands + offset);
	}
}

// the dynamic vertex buffers of the work area made, each row of buffers with the same sizes
void SlModel::InitWorkArea(SlRenderContext& context)
{
	if (m_pResource->m_pCommands == 0)
	{
		return;
	}
	unsigned int offset = 0;
	const SlModelCommand* command = reinterpret_cast<const SlModelCommand*>(m_pResource->m_pCommands);
	while (command->m_type != SlModelCommandType_End)
	{
		if (command->m_type == SlModelCommandType_DynamicVertexBuffers)
		{
			const SlModelCmdSetDynamicVertexBuffers* const buffers = static_cast<const SlModelCmdSetDynamicVertexBuffers*>(command);
			SlResPtr<SlVertexStream>* streams = reinterpret_cast<SlResPtr<SlVertexStream>*>(WorkAreaStreams(*buffers));
			const SlModelStreamSize* const sizes = reinterpret_cast<const SlModelStreamSize*>(m_pResource->m_pCommands + buffers->m_sizesOffset);
			for (unsigned short row = 0; row < buffers->m_rows; ++row)
			{
				for (unsigned short column = 0; column < buffers->m_columns; ++column)
				{
					SlVertexStreamCreationParams params;
					params.vertexCount = sizes[column].m_vertexCount;
					params.stride = sizes[column].m_stride;
					if (params.vertexCount != 0 && params.stride != 0)
					{
						streams[column] = SlVertexStream_Create();
						streams[column]->Create(context, &params);
					}
				}
				streams += buffers->m_columns;
			}
		}
		offset += command->m_size;
		command = reinterpret_cast<const SlModelCommand*>(m_pResource->m_pCommands + offset);
	}
}

SlModel::~SlModel()
{
	ReleaseWorkArea();
	m_pResource.Reset();
	SlModel_FreeMaterials(&g_SlRenderAllocator, m_pMaterials, m_materialCount);
	if (m_pWorkArea != 0)
	{
		g_SlRenderAllocator.Free(static_cast<void*>(m_pWorkArea));
	}
}

// a new model, counted
SlResPtr<SlModel> SlModel::Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlModel), 16);
	SlModel* const model = new (memory) SlModel();
	return SlResPtr<SlModel>(model);
}

SlModel::SlModel()
{
	m_centre = g_SlVector4_Zero;
	m_boxCentre = g_SlVector4_WAxis;
	m_boxExtent = g_SlVector4_Zero2;
	m_materialCount = 0;
	m_pMaterials = 0;
	m_pBones = 0;
	m_pBoneFloats = 0;
	m_workAreaSize = 0;
	m_pWorkArea = 0;
	m_frame = 1;
	m_platform.m_pModel = this;
}

void SlModel::CmdAllocWorkInstances(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdAllocWorkInstances* const command = static_cast<const SlModelCmdAllocWorkInstances*>(work.m_pCommand);
	char*& top = g_tlsThreadLocalStorage.m_tops[g_tlsThreadLocalStorage.m_current];
	char* const instances = reinterpret_cast<char*>((reinterpret_cast<size_t>(top) + 0xF) & ~static_cast<size_t>(0xF));
	top = instances + ((command->m_count * kWorkInstanceSize + 0xF) & ~0xFu);
	work.m_pInstances = reinterpret_cast<SlModelInstanceData*>(instances);
	work.m_next += work.m_pCommand->m_size;
}

void SlModel::CmdCalcBindMatrices(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdCalcBindMatrices* const command = static_cast<const SlModelCmdCalcBindMatrices*>(work.m_pCommand);
	const char* const data = work.m_pData;
	unsigned int* const stamp = reinterpret_cast<unsigned int*>(m_pWorkArea + command->m_stampOffset);
	SlSimdMath::SlMatrix4* const out = reinterpret_cast<SlSimdMath::SlMatrix4*>(m_pWorkArea + command->m_matricesOffset);
	if (*stamp != m_frame)
	{
		const unsigned short* const bones = reinterpret_cast<const unsigned short*>(data + command->m_bonesOffset);
		const SlSimdMath::SlMatrix4* const inverseBind = reinterpret_cast<const SlSimdMath::SlMatrix4*>(data + command->m_inverseBindOffset);
		for (unsigned int i = 0; i < command->m_count; ++i)
		{
			SlSimdMath::Multiply(inverseBind[i], SlSimdMath::SlMat(m_pBones[bones[i]])).Store(out[i]);
		}
		*stamp = m_frame;
	}
	work.m_state.m_pBindMatrices = out;
	work.m_state.m_bindCount = command->m_count;
	work.m_next += work.m_pCommand->m_size;
}

// Behind the columns x rows of buffers the work area keeps the frame they moved on and the row written. The
// first time in a frame the rows move on; the work is told the row to write and the one written before.
void SlModel::CmdSetDynamicVertexBuffers(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdSetDynamicVertexBuffers* const command = static_cast<const SlModelCmdSetDynamicVertexBuffers*>(work.m_pCommand);
	SlVertexStream** const buffers = reinterpret_cast<SlVertexStream**>(WorkAreaStreams(*command));
	unsigned int* const state = reinterpret_cast<unsigned int*>(buffers + command->m_rows * command->m_columns);
	unsigned int previous;
	bool stale = false;  // not from the original game
	if (state[0] == SlDisplay::ms_uDisplayFrameID)
	{
		work.m_state.m_firstThisFrame = 0;
		if (command->m_rows <= 1)
		{
			previous = 0;
		}
		else
		{
			unsigned int row = state[1];
			if (row == 0)
			{
				row = command->m_rows;
			}
			previous = row - 1;
		}
	}
	else
	{
		stale = state[0] + 1 != SlDisplay::ms_uDisplayFrameID;
		state[0] = SlDisplay::ms_uDisplayFrameID;
		work.m_state.m_firstThisFrame = 1;
		previous = state[1];
		state[1] = previous + 1;
		if (state[1] >= command->m_rows)
		{
			state[1] = 0;
		}
	}
	work.m_state.m_pDynamicBuffers = buffers + command->m_columns * state[1];
	work.m_state.m_pPreviousDynamicBuffers = buffers + command->m_columns * previous;
	SlMotionVectors::NoteVertices(work.m_state.m_pDynamicBuffers, !stale);  // not from the original game
	work.m_next += work.m_pCommand->m_size;
}

// A vertex's skinning matrix: up to four bones of the palette added by weight, stopping at the first
// negative index.
SlSimdMath::SlMatrix4 SlModel_BlendBones(const SlSimdMath::SlMatrix4* bones, const SlSimdMath::SlVector4& weights, const int* indices)
{
	const __m128 packed = _mm_loadu_ps(&weights.X());
	__m128 splat[4];
	splat[0] = _mm_shuffle_ps(packed, packed, 0x00);
	splat[1] = _mm_shuffle_ps(packed, packed, 0x55);
	splat[2] = _mm_shuffle_ps(packed, packed, 0xAA);
	splat[3] = _mm_shuffle_ps(packed, packed, 0xFF);
	__m128 row0 = SlSimdMath::SlVec(g_SlVector4_Zero).m;
	__m128 row1 = row0;
	__m128 row2 = row0;
	__m128 row3 = row0;
	for (int i = 0; i < 4; ++i)
	{
		const int index = indices[i];
		if (index < 0)
		{
			break;
		}
		const __m128 weight = splat[i];
		const SlSimdMath::SlMatrix4& bone = bones[index];
		row0 = _mm_add_ps(row0, _mm_mul_ps(SlSimdMath::SlVec(bone.row[0]).m, weight));
		row1 = _mm_add_ps(row1, _mm_mul_ps(SlSimdMath::SlVec(bone.row[1]).m, weight));
		row2 = _mm_add_ps(row2, _mm_mul_ps(SlSimdMath::SlVec(bone.row[2]).m, weight));
		row3 = _mm_add_ps(row3, _mm_mul_ps(SlSimdMath::SlVec(bone.row[3]).m, weight));
	}
	SlSimdMath::SlMatrix4 result;
	SlSimdMath::SlVec(row0).Store(result.row[0]);
	SlSimdMath::SlVec(row1).Store(result.row[1]);
	SlSimdMath::SlVec(row2).Store(result.row[2]);
	SlSimdMath::SlVec(row3).Store(result.row[3]);
	return result;
}

// A model-space bounding sphere (xyz, radius w) against the frustum planes a view-projection's
// columns hold: 1 outside, 2 crossing, 3 inside. The radius scales with the unit diagonal's length.
int SlModel_ClassifySphere(const SlSimdMath::SlMatrix4& world, const SlSimdMath::SlVector4& sphere, const SlSimdMath::SlMatrix4& viewProjection)
{
	using namespace SlSimdMath;
	const float kOneOverRoot3 = 0.57735f;
	const SlVec centre(sphere);
	const SlVec worldCentre = TransformPoint(centre, world);
	const SlVec radius = SplatX(Sqrt(LengthSq3(TransformNormal(SlVec(kOneOverRoot3, kOneOverRoot3, kOneOverRoot3, 0.0f), world)))) * SplatW(centre);
	const SlVec clipCentre = TransformPoint(worldCentre, viewProjection);
	if (_mm_movemask_ps(CmpLe(SlVec(g_SlVector4_Zero), radius + clipCentre).m) != 0xF)
	{
		return SlModelVisibility_Outside;
	}
	return _mm_movemask_ps(CmpLe(SlVec(g_SlVector4_Zero), clipCentre - radius).m) == 0xF ? SlModelVisibility_Inside : SlModelVisibility_Crossing;
}

// Walks a mesh's box tree against the frustum planes in the matrix's columns: a box fully inside
// is drawn whole, a box fully outside is skipped, and a crossing one goes on to its children
// (a crossing leaf is drawn).
void __stdcall SlModel_DrawCullTree(const SlMeshCullTree& tree, SlRenderContext& context, const SlSimdMath::SlMatrix4& viewProjection)
{
	using namespace SlSimdMath;
	const SlVec absRow0 = Abs(SlVec(viewProjection.row[0]));
	const SlVec absRow1 = Abs(SlVec(viewProjection.row[1]));
	const SlVec absRow2 = Abs(SlVec(viewProjection.row[2]));
	const SlVec zero = SlVec(g_SlVector4_Zero);
	const SlMeshCullNode* stack[64];
	stack[0] = tree.m_pNodes;
	int top = 0;
	do
	{
		const SlMeshCullNode* const node = stack[top];
		const SlVec radius = SlVec::Splat(node->m_extent[1]) * absRow1 + SlVec::Splat(node->m_extent[0]) * absRow0 + SlVec::Splat(node->m_extent[2]) * absRow2;
		const SlVec centre = SlVec::Splat(node->m_centre[0]) * SlVec(viewProjection.row[0]) + SlVec::Splat(node->m_centre[1]) *
			SlVec(viewProjection.row[1]) + SlVec::Splat(node->m_centre[2]) * SlVec(viewProjection.row[2]) + SlVec(viewProjection.row[3]);
		int next = top - 1;
		bool draw = _mm_movemask_ps(CmpLe(radius, centre).m) == 0xF;
		if (!draw && _mm_movemask_ps(CmpLe(zero, centre + radius).m) == 0xF)
		{
			if (node->m_left == -1 && node->m_right == -1)
			{
				draw = true;
			}
			else
			{
				if (node->m_right != -1)
				{
					stack[top] = &tree.m_pNodes[node->m_right];
					next = top;
				}
				if (node->m_left != -1)
				{
					++next;
					stack[next] = &tree.m_pNodes[node->m_left];
				}
			}
		}
		if (draw)
		{
			context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, node->m_minVertex, node->m_numVertices, node->m_startIndex + tree.m_baseIndex, node->m_indexCount / 3);
		}
		top = next;
	} while (top >= 0);
}

// The same walk from each node of a list that 0xFFFF ends, not from the root.
void __fastcall SlModel_DrawCullTreeList(SlRenderContext& context, const unsigned short* roots, const SlMeshCullTree& tree, const SlSimdMath::SlMatrix4& viewProjection)
{
	using namespace SlSimdMath;
	const SlVec absRow0 = Abs(SlVec(viewProjection.row[0]));
	const SlVec absRow1 = Abs(SlVec(viewProjection.row[1]));
	const SlVec absRow2 = Abs(SlVec(viewProjection.row[2]));
	const SlVec zero = SlVec(g_SlVector4_Zero);
	const unsigned short kNone = 0xFFFF;
	unsigned short root = *roots++;
	while (root != kNone)
	{
		unsigned short stack[64];
		stack[0] = root;
		int top = 0;
		do
		{
			const SlMeshCullNode* const node = &tree.m_pNodes[stack[top]];
			const SlVec radius = SlVec::Splat(node->m_extent[1]) * absRow1 + SlVec::Splat(node->m_extent[0]) * absRow0 + SlVec::Splat(node->m_extent[2]) * absRow2;
			const SlVec centre = SlVec::Splat(node->m_centre[0]) * SlVec(viewProjection.row[0]) + SlVec::Splat(node->m_centre[1]) *
				SlVec(viewProjection.row[1]) + SlVec::Splat(node->m_centre[2]) * SlVec(viewProjection.row[2]) +
				SlVec(viewProjection.row[3]);
			int next = top - 1;
			bool draw = _mm_movemask_ps(CmpLe(radius, centre).m) == 0xF;
			if (!draw && _mm_movemask_ps(CmpLe(zero, centre + radius).m) == 0xF)
			{
				const unsigned short left = static_cast<unsigned short>(node->m_left);
				const unsigned short right = static_cast<unsigned short>(node->m_right);
				if (left == kNone && right == kNone)
				{
					draw = true;
				}
				else
				{
					if (right != kNone)
					{
						stack[top] = right;
						next = top;
					}
					if (left != kNone)
					{
						++next;
						stack[next] = left;
					}
				}
			}
			if (draw)
			{
				context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, node->m_minVertex, node->m_numVertices,
					tree.m_baseIndex + node->m_startIndex, node->m_indexCount / 3);
			}
			top = next;
		} while (top >= 0);
		root = *roots++;
	}
}

// The commands that cull. A root node command looks at the first instance and a level of detail's
// table, the expand commands make work instances, one per instance and matrix of the command, and
// the instance node commands walk those; each jumps to its m_skip when nothing is left to draw.

static_assert(sizeof(SlModelInstanceData) == kWorkInstanceSize, "layout of SlModelInstanceData");

void SlModel::CmdTestVisibilityNoSpherePvsSector(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdTestVisibilityNoSpherePvsSector* const command = static_cast<const SlModelCmdTestVisibilityNoSpherePvsSector*>(work.m_pCommand);
	SlModelInstanceData& instance = *work.m_state.m_pCurrent;
	instance.m_visibility = SlModelVisibility_Unknown;
	if ((command->m_mask & instance.m_mask) != 0)
	{
		if (work.m_pvsVolume != -1)
		{
			const unsigned int entry = reinterpret_cast<const unsigned int*>(work.m_pData + command->m_volumeTableOffset)[work.m_pvsVolume];
			if (entry == 0)
			{
				instance.m_visibility = SlModelVisibility_Outside;
			}
			else
			{
				work.m_state.m_pVolumeRoots = reinterpret_cast<const unsigned short*>(work.m_pData + entry);
			}
		}
		if (instance.m_visibility == SlModelVisibility_Unknown)
		{
			if (command->m_bone == -1)
			{
				instance.m_nodeMatrix = instance.m_matrix;
			}
			else
			{
				SlSimdMath::Multiply(GetBone(command->m_bone), SlSimdMath::SlMat(instance.m_poseBase)).Store(instance.m_nodeMatrix);
			}
			instance.m_visibility = SlModelVisibility_Crossing;
			if (command->m_buildFrustum != 0)
			{
				SlSimdMath::SlMatrix4 clip;
				SlSimdMath::Multiply(instance.m_nodeMatrix, SlSimdMath::SlMat(work.m_viewProjection)).Store(clip);
				SlFrustum_FromMatrix(clip, instance.m_planes);
			}
			work.m_next += work.m_pCommand->m_size;
			return;
		}
	}
	work.m_next = command->m_skip;
}

void SlModel::CmdTestVisibilityPvsSector(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdTestVisibilityPvsSector* const command = static_cast<const SlModelCmdTestVisibilityPvsSector*>(work.m_pCommand);
	SlModelInstanceData& instance = *work.m_state.m_pCurrent;
	instance.m_visibility = SlModelVisibility_Unknown;
	if ((command->m_mask & instance.m_mask) != 0)
	{
		if (work.m_pvsVolume != -1)
		{
			const unsigned int entry = reinterpret_cast<const unsigned int*>(work.m_pData + command->m_volumeTableOffset)[work.m_pvsVolume];
			if (entry == 0)
			{
				instance.m_visibility = SlModelVisibility_Outside;
			}
			else
			{
				work.m_state.m_pVolumeRoots = reinterpret_cast<const unsigned short*>(work.m_pData + entry);
			}
		}
		if (instance.m_visibility == SlModelVisibility_Unknown)
		{
			if (command->m_bone == -1)
			{
				instance.m_nodeMatrix = instance.m_matrix;
			}
			else
			{
				SlSimdMath::Multiply(GetBone(command->m_bone), SlSimdMath::SlMat(instance.m_poseBase)).Store(instance.m_nodeMatrix);
			}
			const unsigned short visibility = static_cast<unsigned short>(SlModel_ClassifySphere(instance.m_nodeMatrix,
				m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere, work.m_frustum));
			instance.m_visibility = visibility;
			if (visibility >= SlModelVisibility_Crossing)
			{
				if (visibility == SlModelVisibility_Crossing && command->m_buildFrustum != 0)
				{
					SlSimdMath::SlMatrix4 clip;
					SlSimdMath::Multiply(instance.m_nodeMatrix, SlSimdMath::SlMat(work.m_viewProjection)).Store(clip);
					SlFrustum_FromMatrix(clip, instance.m_planes);
				}
				work.m_next += work.m_pCommand->m_size;
				return;
			}
			instance.m_visibility = SlModelVisibility_Outside;
			work.m_state.m_pVolumeRoots = 0;
		}
	}
	work.m_next = command->m_skip;
}

void SlModel::CmdSetupInstances(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdSetupInstances* const command = static_cast<const SlModelCmdSetupInstances*>(work.m_pCommand);
	if (command->m_count == 0)
	{
		work.m_state.m_pCurrent = work.m_pRoots;
		work.m_state.m_currentCount = work.m_rootCount;
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	const SlSimdMath::SlMatrix4* const matrices = reinterpret_cast<const SlSimdMath::SlMatrix4*>(work.m_pData + command->m_matricesOffset);
	const SlSimdMath::SlVector4& sphere = m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere;
	SlModelInstanceData* to = work.m_pInstances;
	unsigned int total = 0;
	int anyIn = 0;
	for (unsigned int i = 0; i < work.m_rootCount; ++i)
	{
		const SlModelInstanceData& root = work.m_pRoots[i];
		if ((command->m_mask & root.m_mask) == 0)
		{
			continue;
		}
		for (unsigned int j = 0; j < command->m_count; ++j, ++to)
		{
			to->m_mask = root.m_mask;
			SlSimdMath::Multiply(matrices[j], SlSimdMath::SlMat(root.m_matrix)).Store(to->m_matrix);
			const unsigned short cull = static_cast<unsigned short>(SlModel_ClassifySphere(to->m_matrix, sphere, work.m_frustum));
			anyIn += cull > 1;
			to->m_cull = cull;
		}
		total += command->m_count;
	}
	if (anyIn != 0)
	{
		work.m_state.m_currentCount = total;
		work.m_state.m_pCurrent = work.m_pInstances;
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	work.m_state.m_pCurrent = work.m_pRoots;
	work.m_state.m_currentCount = work.m_rootCount;
	work.m_next = command->m_skip;
}

void SlModel::CmdSetupInstancesPvs(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdSetupInstances* const command = static_cast<const SlModelCmdSetupInstances*>(work.m_pCommand);
	const SlSimdMath::SlMatrix4* const matrices = reinterpret_cast<const SlSimdMath::SlMatrix4*>(work.m_pData + command->m_matricesOffset);
	int anyIn = 0;
	if ((command->m_mask & work.m_pRoots->m_mask) != 0)
	{
		SlModelInstanceData* to = work.m_pInstances;
		if (command->m_visibleBitsOffset != 0 && work.m_pvsVolume != -1)
		{
			// only the instances this level of detail shows
			const unsigned int* const bits = reinterpret_cast<const unsigned int*>(work.m_pData + command->m_visibleBitsOffset);
			for (unsigned int i = 0; i < command->m_count; ++i, ++to)
			{
				const unsigned int bit = command->m_count * work.m_pvsVolume + i;
				unsigned short cull = SlModelVisibility_Outside;
				if ((bits[bit >> 5] & (1 << (bit & 0x1F))) != 0)
				{
					to->m_mask = work.m_pRoots->m_mask;
					SlSimdMath::Multiply(matrices[i], SlSimdMath::SlMat(work.m_pRoots->m_matrix)).Store(to->m_matrix);
					cull = static_cast<unsigned short>(SlModel_ClassifySphere(to->m_matrix, m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere, work.m_frustum));
					anyIn += cull > 1;
				}
				to->m_cull = cull;
			}
		}
		else
		{
			for (unsigned int i = 0; i < command->m_count; ++i, ++to)
			{
				to->m_mask = work.m_pRoots->m_mask;
				SlSimdMath::Multiply(matrices[i], SlSimdMath::SlMat(work.m_pRoots->m_matrix)).Store(to->m_matrix);
				const unsigned short cull = static_cast<unsigned short>(SlModel_ClassifySphere(to->m_matrix,
					m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere, work.m_frustum));
				anyIn += cull > 1;
				to->m_cull = cull;
			}
		}
	}
	if (anyIn != 0)
	{
		work.m_state.m_currentCount = command->m_count;
		work.m_state.m_pCurrent = work.m_pInstances;
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	work.m_state.m_pCurrent = work.m_pRoots;
	work.m_state.m_currentCount = work.m_rootCount;
	work.m_next = command->m_skip;
}

void SlModel::CmdTestVisibilityNoSpherePvs(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdTestVisibilityNoSphere* const command = static_cast<const SlModelCmdTestVisibilityNoSphere*>(work.m_pCommand);
	bool anyIn = false;
	for (unsigned int i = 0; i < work.m_state.m_currentCount; ++i)
	{
		SlModelInstanceData& instance = work.m_state.m_pCurrent[i];
		if (instance.m_cull == SlModelVisibility_Outside || (command->m_mask & instance.m_mask) == 0)
		{
			instance.m_visibility = SlModelVisibility_Outside;
			continue;
		}
		if (command->m_bone == -1)
		{
			instance.m_nodeMatrix = instance.m_matrix;
		}
		else
		{
			SlSimdMath::Multiply(GetBone(command->m_bone), SlSimdMath::SlMat(instance.m_poseBase)).Store(instance.m_nodeMatrix);
		}
		if (instance.m_cull == SlModelVisibility_Crossing)
		{
			instance.m_visibility = SlModelVisibility_Crossing;
			if (static_cast<short>(command->m_buildFrustum) != 0)
			{
				SlSimdMath::SlMatrix4 clip;
				SlSimdMath::Multiply(instance.m_nodeMatrix, SlSimdMath::SlMat(work.m_viewProjection)).Store(clip);
				SlFrustum_FromMatrix(clip, instance.m_planes);
			}
		}
		else
		{
			instance.m_visibility = SlModelVisibility_Inside;
		}
		anyIn = true;
	}
	if (anyIn)
	{
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	work.m_next = command->m_skip;
}

void SlModel::CmdTestVisibilityNoSphere(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdTestVisibilityNoSphere* const command = static_cast<const SlModelCmdTestVisibilityNoSphere*>(work.m_pCommand);
	if (command->m_floatGate != -1 && !(m_pBoneFloats[command->m_floatGate] > 0.5))
	{
		work.m_next = command->m_skip;
		return;
	}
	bool anyIn = false;
	for (unsigned int i = 0; i < work.m_state.m_currentCount; ++i)
	{
		SlModelInstanceData& instance = work.m_state.m_pCurrent[i];
		if (instance.m_cull == SlModelVisibility_Outside)
		{
			instance.m_visibility = SlModelVisibility_Outside;
			continue;
		}
		instance.m_visibility = SlModelVisibility_Unknown;
		if (command->m_selector != -1 && instance.m_selectors[command->m_selector] != command->m_selectorValue)
		{
			instance.m_visibility = SlModelVisibility_Outside;
		}
		if ((command->m_mask & instance.m_mask) == 0)
		{
			instance.m_visibility = SlModelVisibility_Outside;
		}
		if (instance.m_visibility == SlModelVisibility_Unknown)
		{
			if (command->m_bone == -1)
			{
				instance.m_nodeMatrix = instance.m_matrix;
			}
			else
			{
				SlSimdMath::Multiply(GetBone(command->m_bone), SlSimdMath::SlMat(instance.m_poseBase)).Store(instance.m_nodeMatrix);
			}
			if (instance.m_cull == SlModelVisibility_Crossing)
			{
				instance.m_visibility = SlModelVisibility_Crossing;
				if (command->m_buildFrustum != 0)
				{
					SlSimdMath::SlMatrix4 clip;
					SlSimdMath::Multiply(instance.m_nodeMatrix, SlSimdMath::SlMat(work.m_viewProjection)).Store(clip);
					SlFrustum_FromMatrix(clip, instance.m_planes);
				}
			}
			else
			{
				instance.m_visibility = SlModelVisibility_Inside;
			}
			anyIn = true;
		}
	}
	if (anyIn)
	{
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	work.m_next = command->m_skip;
}

void SlModel::CmdTestVisibilityPvs(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdTestVisibilityPvs* const command = static_cast<const SlModelCmdTestVisibilityPvs*>(work.m_pCommand);
	bool anyIn = false;
	for (unsigned int i = 0; i < work.m_state.m_currentCount; ++i)
	{
		SlModelInstanceData& instance = work.m_state.m_pCurrent[i];
		if (instance.m_cull == SlModelVisibility_Outside)
		{
			instance.m_visibility = SlModelVisibility_Outside;
			continue;
		}
		instance.m_visibility = SlModelVisibility_Unknown;
		if ((command->m_mask & instance.m_mask) == 0)
		{
			instance.m_visibility = SlModelVisibility_Outside;
		}
		if (command->m_visibleBitsOffset != 0 && work.m_pvsVolume != -1)
		{
			const unsigned int bit = command->m_visibleStride * work.m_pvsVolume + i;
			const unsigned int* const bits = reinterpret_cast<const unsigned int*>(work.m_pData + command->m_visibleBitsOffset);
			if ((bits[bit >> 5] & (1 << (bit & 0x1F))) == 0)
			{
				instance.m_visibility = SlModelVisibility_Outside;
			}
		}
		if (instance.m_visibility != 0)
		{
			continue;
		}
		if (command->m_bone == -1)
		{
			instance.m_nodeMatrix = instance.m_matrix;
		}
		else
		{
			SlSimdMath::Multiply(GetBone(command->m_bone), SlSimdMath::SlMat(instance.m_poseBase)).Store(instance.m_nodeMatrix);
		}
		if (instance.m_cull == SlModelVisibility_Crossing)
		{
			const unsigned short visibility = static_cast<unsigned short>(SlModel_ClassifySphere(instance.m_nodeMatrix,
				m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere, work.m_frustum));
			instance.m_visibility = visibility;
			if (visibility < SlModelVisibility_Crossing)
			{
				instance.m_visibility = SlModelVisibility_Outside;
				continue;
			}
			if (visibility == SlModelVisibility_Crossing && command->m_buildFrustum != 0)
			{
				SlSimdMath::SlMatrix4 clip;
				SlSimdMath::Multiply(instance.m_nodeMatrix, SlSimdMath::SlMat(work.m_viewProjection)).Store(clip);
				SlFrustum_FromMatrix(clip, instance.m_planes);
			}
		}
		else
		{
			instance.m_visibility = SlModelVisibility_Inside;
		}
		anyIn = true;
	}
	if (anyIn)
	{
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	work.m_next = command->m_skip;
}

// Not in the original game: a vertex's blended bone rows are kept in registers, where the original made each one a
// matrix in memory (SlModel_BlendBones) and read it back for every vector, which made the skinning more than twice as
// slow. The multiplies and adds are the same ones in the same order, so the results are the same bits: each row
// starts at zero and adds bone row * weight for each bone until the first negative index.
namespace
{
	__forceinline void SlModel_BlendRows(const SlSimdMath::SlMatrix4* bones, const SlSimdMath::SlVector4& weights, const int* indices,
		__m128& r0, __m128& r1, __m128& r2, __m128& r3)
	{
		r0 = r1 = r2 = r3 = _mm_setzero_ps();
		const __m128 packed = _mm_loadu_ps(&weights.X());
		for (int i = 0; i < 4; ++i)
		{
			if (indices[i] < 0)
			{
				return;
			}
			const SlSimdMath::SlMatrix4* const bone = bones + indices[i];
			const __m128 w = i == 0 ? _mm_shuffle_ps(packed, packed, 0x00) : i == 1 ? _mm_shuffle_ps(packed, packed, 0x55)
				: i == 2 ? _mm_shuffle_ps(packed, packed, 0xAA) : _mm_shuffle_ps(packed, packed, 0xFF);
			r0 = _mm_add_ps(r0, _mm_mul_ps(_mm_load_ps(&bone->row[0].X()), w));
			r1 = _mm_add_ps(r1, _mm_mul_ps(_mm_load_ps(&bone->row[1].X()), w));
			r2 = _mm_add_ps(r2, _mm_mul_ps(_mm_load_ps(&bone->row[2].X()), w));
			r3 = _mm_add_ps(r3, _mm_mul_ps(_mm_load_ps(&bone->row[3].X()), w));
		}
	}

	// SlSimdMath::TransformPoint: (y + x) + (z + origin)
	__forceinline void SlModel_SkinPoint(const SlSimdMath::SlVector4& in, SlSimdMath::SlVector4& out, __m128 r0, __m128 r1, __m128 r2, __m128 r3)
	{
		const __m128 p = _mm_loadu_ps(&in.X());
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(p, p, 0x55), r1);
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(p, p, 0x00), r0);
		const __m128 z = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(p, p, 0xAA), r2), r3);
		_mm_storeu_ps(&out.X(), _mm_add_ps(_mm_add_ps(y, x), z));
	}

	// SlSimdMath::TransformNormal, (x + y) + z, with the original's w kept
	__forceinline void SlModel_SkinFrame(const SlSimdMath::SlVector4& in, SlSimdMath::SlVector4& out, __m128 r0, __m128 r1, __m128 r2)
	{
		const __m128 o = _mm_loadu_ps(&in.X());
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(o, o, 0x00), r0);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(o, o, 0x55), r1);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(o, o, 0xAA), r2);
		const __m128 mask = _mm_castsi128_ps(g_SlModel_WLaneMask);
		_mm_storeu_ps(&out.X(), _mm_or_ps(_mm_andnot_ps(mask, _mm_add_ps(_mm_add_ps(x, y), z)), _mm_and_ps(mask, o)));
	}
}

// Vertex positions through their blended bones, four at a time, while more than four are left: the streams move past
// what was done and the number done is returned, the rest going one by one.
int SlModel_SkinPositions4(const SlSimdMath::SlVector4** positions, int count, const SlSimdMath::SlMatrix4* bones, const SlSimdMath::SlVector4** weights, const int** indices, SlSimdMath::SlVector4** output, int fixedBatches)
{
	const int kBatch = 4;
	const int kIndicesPerVertex = 4;
	int done = 0;
	if (fixedBatches >= 0 || count - kBatch > 0)
	{
		const int batches = fixedBatches >= 0 ? fixedBatches : ((count - kBatch - 1) >> 2) + 1;
		done = batches * kBatch;
		const SlSimdMath::SlVector4* const position = *positions;
		const SlSimdMath::SlVector4* const weight = *weights;
		const int* const index = *indices;
		SlSimdMath::SlVector4* const out = *output;
		for (int vertex = 0; vertex < done; ++vertex)
		{
			__m128 r0, r1, r2, r3;
			SlModel_BlendRows(bones, weight[vertex], index + vertex * kIndicesPerVertex, r0, r1, r2, r3);
			SlModel_SkinPoint(position[vertex], out[vertex], r0, r1, r2, r3);
		}
		*positions += done;
		*weights += done;
		*indices += done * kIndicesPerVertex;
		*output += done;
	}
	return done;
}

int SlModel_SkinOneFrame4(const SlSimdMath::SlVector4** positions, SlSimdMath::SlVector4** outPositions, int count, const SlSimdMath::SlMatrix4* bones, const SlSimdMath::SlVector4** weights, const SlSimdMath::SlVector4** frames, SlSimdMath::SlVector4** outFrames, const int** indices, int fixedBatches)
{
	const int kBatch = 4;
	const int kIndicesPerVertex = 4;
	int done = 0;
	if (fixedBatches >= 0 || count - kBatch > 0)
	{
		const int batches = fixedBatches >= 0 ? fixedBatches : ((count - kBatch - 1) >> 2) + 1;
		done = batches * kBatch;
		const SlSimdMath::SlVector4* const position = *positions;
		const SlSimdMath::SlVector4* const frame = *frames;
		const SlSimdMath::SlVector4* const weight = *weights;
		const int* const index = *indices;
		SlSimdMath::SlVector4* const outPosition = *outPositions;
		SlSimdMath::SlVector4* const outFrame = *outFrames;
		for (int vertex = 0; vertex < done; ++vertex)
		{
			__m128 r0, r1, r2, r3;
			SlModel_BlendRows(bones, weight[vertex], index + vertex * kIndicesPerVertex, r0, r1, r2, r3);
			SlModel_SkinPoint(position[vertex], outPosition[vertex], r0, r1, r2, r3);
			SlModel_SkinFrame(frame[vertex], outFrame[vertex], r0, r1, r2);
		}
		*positions += done;
		*frames += done;
		*weights += done;
		*indices += done * kIndicesPerVertex;
		*outPositions += done;
		*outFrames += done;
	}
	return done;
}

int SlModel_SkinTwoFrames2(const SlSimdMath::SlVector4** positions, const SlSimdMath::SlVector4** frames, int count, const SlSimdMath::SlMatrix4* bones, const int** indices, const SlSimdMath::SlVector4** weights, SlSimdMath::SlVector4** outPositions, SlSimdMath::SlVector4** outFrames, int fixedBatches)
{
	const int kBatch = 2;
	const int kFrames = 2;
	const int kIndicesPerVertex = 4;
	int done = 0;
	if (fixedBatches >= 0 || count - kBatch > 0)
	{
		const int batches = fixedBatches >= 0 ? fixedBatches : ((count - kBatch - 1) >> 1) + 1;
		done = batches * kBatch;
		const SlSimdMath::SlVector4* const position = *positions;
		const SlSimdMath::SlVector4* const frame = *frames;
		const SlSimdMath::SlVector4* const weight = *weights;
		const int* const index = *indices;
		SlSimdMath::SlVector4* const outPosition = *outPositions;
		SlSimdMath::SlVector4* const outFrame = *outFrames;
		for (int vertex = 0; vertex < done; ++vertex)
		{
			__m128 r0, r1, r2, r3;
			SlModel_BlendRows(bones, weight[vertex], index + vertex * kIndicesPerVertex, r0, r1, r2, r3);
			SlModel_SkinPoint(position[vertex], outPosition[vertex], r0, r1, r2, r3);
			SlModel_SkinFrame(frame[vertex * kFrames], outFrame[vertex * kFrames], r0, r1, r2);
			SlModel_SkinFrame(frame[vertex * kFrames + 1], outFrame[vertex * kFrames + 1], r0, r1, r2);
		}
		*positions += done;
		*frames += done * kFrames;
		*weights += done;
		*indices += done * kIndicesPerVertex;
		*outPositions += done;
		*outFrames += done * kFrames;
	}
	return done;
}

// Not in the original game: the batches of a big mesh are shared out among worker threads (SART_SKINTHREADS, 3 by
// default, 0: none), the render thread taking its share and waiting for the rest; the remainder after the batches
// is done as before. A vertex goes through the same code either way, so what is made is the same.
namespace
{
	struct SlModel_SkinJob
	{
		const SlSimdMath::SlMatrix4* m_pBones;
		const SlSimdMath::SlVector4* m_pPositions;
		const SlSimdMath::SlVector4* m_pFrames;
		const SlSimdMath::SlVector4* m_pWeights;
		const int* m_pIndices;
		SlSimdMath::SlVector4* m_pOutPositions;
		SlSimdMath::SlVector4* m_pOutFrames;
		unsigned int m_frameCount;
		unsigned int m_batchSize;
		unsigned int m_batches;
		unsigned int m_chunkBatches;
		LONG m_chunks;
		volatile LONG m_done;
	};

	// the job in m_jobs[generation & 1]; m_claim is the generation (high 16 bits) and the next chunk (low 16 bits)
	struct SlModel_SkinPool
	{
		SlModel_SkinJob m_jobs[2];
		volatile LONG m_claim;
		volatile LONG m_sleepers;
		HANDLE m_wake;
		int m_threads;  // -1: not started
	};
	SlModel_SkinPool g_SlModel_skinPool = { {}, 0, 0, 0, -1 };
	// Small chunks, and sharing out any mesh of 256 vertices or more, measured fastest in four-player races (8.2 ns a vertex,
	// against 9.5 with 512 / 1024): most skinned meshes are a few hundred vertices
	const unsigned int kSkinChunkVertices = 128;
	const unsigned int kSkinMinVertices = 256;

	void SlModel_SkinChunk(const SlModel_SkinJob& job, unsigned int chunk)
	{
		const unsigned int first = chunk * job.m_chunkBatches;
		const unsigned int last = first + job.m_chunkBatches < job.m_batches ? first + job.m_chunkBatches : job.m_batches;
		const unsigned int vertex = first * job.m_batchSize;
		const SlSimdMath::SlVector4* positions = job.m_pPositions + vertex;
		const SlSimdMath::SlVector4* frames = job.m_pFrames + vertex * job.m_frameCount;
		const SlSimdMath::SlVector4* weights = job.m_pWeights + vertex;
		const int* indices = job.m_pIndices + vertex * 4;
		SlSimdMath::SlVector4* outPositions = job.m_pOutPositions + vertex;
		SlSimdMath::SlVector4* outFrames = job.m_pOutFrames + vertex * job.m_frameCount;
		const int batches = static_cast<int>(last - first);
		switch (job.m_frameCount)
		{
		case 0:
			SlModel_SkinPositions4(&positions, 0, job.m_pBones, &weights, &indices, &outPositions, batches);
			break;
		case 1:
			SlModel_SkinOneFrame4(&positions, &outPositions, 0, job.m_pBones, &weights, &frames, &outFrames, &indices, batches);
			break;
		default:
			SlModel_SkinTwoFrames2(&positions, &frames, 0, job.m_pBones, &indices, &weights, &outPositions, &outFrames, batches);
			break;
		}
	}

	// claims and does chunks of the current job until none are left; false when there was none to claim
	bool SlModel_SkinClaimAndRun()
	{
		SlModel_SkinPool& pool = g_SlModel_skinPool;
		bool ran = false;
		for (;;)
		{
			const LONG claim = pool.m_claim;
			SlModel_SkinJob& job = pool.m_jobs[(static_cast<unsigned int>(claim) >> 16) & 1];
			const LONG chunk = claim & 0xFFFF;
			if (chunk >= job.m_chunks)
			{
				return ran;
			}
			// the claim fails if the job changed meanwhile (what was read of it is then not used)
			if (InterlockedCompareExchange(&pool.m_claim, claim + 1, claim) == claim)
			{
				SlModel_SkinChunk(job, static_cast<unsigned int>(chunk));
				InterlockedIncrement(&job.m_done);
				ran = true;
			}
		}
	}

	DWORD WINAPI SlModel_SkinWorker(void*)
	{
		SlModel_SkinPool& pool = g_SlModel_skinPool;
		for (;;)
		{
			if (SlModel_SkinClaimAndRun())
			{
				continue;
			}
			// spin a while for the next mesh, then sleep until woken
			const LONG seen = pool.m_claim;
			int spins = 0;
			while (pool.m_claim == seen && ++spins < 20000)
			{
				_mm_pause();
			}
			if (pool.m_claim == seen)
			{
				InterlockedIncrement(&pool.m_sleepers);
				if (pool.m_claim == seen)
				{
					WaitForSingleObject(pool.m_wake, INFINITE);
				}
				InterlockedDecrement(&pool.m_sleepers);
			}
		}
	}

	int SlModel_SkinThreads()
	{
		SlModel_SkinPool& pool = g_SlModel_skinPool;
		if (pool.m_threads < 0)
		{
			char text[16];
			const DWORD length = GetEnvironmentVariableA("SART_SKINTHREADS", text, sizeof(text));
			int threads = length != 0 && length < sizeof(text) ? atoi(text) : 3;
			threads = threads < 0 ? 0 : (threads > 8 ? 8 : threads);
			pool.m_wake = threads != 0 ? CreateSemaphoreA(0, 0, 64, 0) : 0;
			int started = 0;
			for (int i = 0; i < threads && pool.m_wake != 0; ++i)
			{
				HANDLE const thread = CreateThread(0, 64 * 1024, &SlModel_SkinWorker, 0, 0, 0);
				if (thread != 0)
				{
					SetThreadPriority(thread, THREAD_PRIORITY_ABOVE_NORMAL);
					CloseHandle(thread);
					++started;
				}
			}
			pool.m_threads = started;
		}
		return pool.m_threads;
	}

	// render thread: the batches of a mesh shared out; false when they are done the usual way
	bool SlModel_SkinBatchesInParallel(const SlSimdMath::SlMatrix4* bones, unsigned int frameCount, unsigned int batchSize, unsigned int batches,
		const SlSimdMath::SlVector4* positions, const SlSimdMath::SlVector4* frames, const SlSimdMath::SlVector4* weights, const int* indices,
		SlSimdMath::SlVector4* outPositions, SlSimdMath::SlVector4* outFrames)
	{
		if (batches * batchSize < kSkinMinVertices || SlModel_SkinThreads() == 0)
		{
			return false;
		}
		SlModel_SkinPool& pool = g_SlModel_skinPool;
		const LONG generation = ((static_cast<unsigned int>(pool.m_claim) >> 16) + 1) & 0xFFFF;
		SlModel_SkinJob& job = pool.m_jobs[generation & 1];
		job.m_pBones = bones;
		job.m_pPositions = positions;
		job.m_pFrames = frames;
		job.m_pWeights = weights;
		job.m_pIndices = indices;
		job.m_pOutPositions = outPositions;
		job.m_pOutFrames = outFrames;
		job.m_frameCount = frameCount;
		job.m_batchSize = batchSize;
		job.m_batches = batches;
		job.m_chunkBatches = kSkinChunkVertices / batchSize;
		job.m_chunks = static_cast<LONG>((batches + job.m_chunkBatches - 1) / job.m_chunkBatches);
		job.m_done = 0;
		InterlockedExchange(&pool.m_claim, generation << 16);
		const LONG sleepers = pool.m_sleepers;
		if (sleepers > 0)
		{
			ReleaseSemaphore(pool.m_wake, sleepers, 0);
		}
		SlModel_SkinClaimAndRun();
		while (job.m_done != job.m_chunks)
		{
			_mm_pause();
		}
		return true;
	}
}

unsigned int g_SlModel_skinChecked = 0;
unsigned int g_SlModel_skinMismatched = 0;

// Vertices with their frame vectors (normal and so on) through their blended bones: four at a time with one frame
// vector, two at a time with two, whatever remains one by one. A frame vector's w is kept in the batches.
void SlModel_SkinVertices(const SlSimdMath::SlMatrix4* bones, const SlSimdMath::SlVector4* frames, const SlMeshCullTree* mesh, const SlSimdMath::SlVector4* positions, SlSimdMath::SlVector4* outPositions, SlSimdMath::SlVector4* outFrames)
{
	const int kMaxFrames = 8;
	const int kIndicesPerVertex = 4;
	const unsigned int count = mesh->m_pNodes->m_numVertices;
	const unsigned int stride = mesh->m_pFrameStream != 0 ? mesh->m_pFrameStream->m_stride : 0;
	const unsigned int frameCount = stride >> 4;
	const SlSimdMath::SlVector4* weights = mesh->m_pSkinWeights;
	const int* indices = mesh->m_pSkinIndices;
	int done = 0;
	// the batches the code below would do (four vertices, or two with two frame vectors)
	const unsigned int batchSize = frameCount == 2 ? 2u : 4u;
	const unsigned int batches = frameCount <= 2 && count > batchSize ? (count - batchSize - 1) / batchSize + 1 : 0u;
	if (SlModel_SkinBatchesInParallel(bones, frameCount, batchSize, batches, positions, frames, weights, indices, outPositions, outFrames))
	{
		done = static_cast<int>(batches * batchSize);
		// SART_SKINCHECK: the batches made again on this thread, compared
		static int s_check = -1;
		if (s_check < 0)
		{
			char text[8];
			s_check = GetEnvironmentVariableA("SART_SKINCHECK", text, sizeof(text)) != 0 ? 1 : 0;
		}
		if (s_check != 0)
		{
			const unsigned int vectors = static_cast<unsigned int>(done) * (1 + frameCount);
			SlSimdMath::SlVector4* const scratch = static_cast<SlSimdMath::SlVector4*>(_aligned_malloc(vectors * 16, 16));
			const SlSimdMath::SlVector4* p = positions;
			const SlSimdMath::SlVector4* fr = frames;
			const SlSimdMath::SlVector4* w = weights;
			const int* ix = indices;
			SlSimdMath::SlVector4* op = scratch;
			SlSimdMath::SlVector4* of = scratch + done;
			switch (frameCount)
			{
			case 0: SlModel_SkinPositions4(&p, 0, bones, &w, &ix, &op, static_cast<int>(batches)); break;
			case 1: SlModel_SkinOneFrame4(&p, &op, 0, bones, &w, &fr, &of, &ix, static_cast<int>(batches)); break;
			default: SlModel_SkinTwoFrames2(&p, &fr, 0, bones, &ix, &w, &op, &of, static_cast<int>(batches)); break;
			}
			++g_SlModel_skinChecked;
			if (memcmp(scratch, outPositions, done * 16) != 0 || (frameCount != 0 && memcmp(scratch + done, outFrames, done * frameCount * 16) != 0))
			{
				++g_SlModel_skinMismatched;
			}
			_aligned_free(scratch);
		}
		positions += done;
		frames += done * frameCount;
		weights += done;
		indices += done * kIndicesPerVertex;
		outPositions += done;
		outFrames += done * frameCount;
	}
	else
	{
		switch (frameCount)
		{
		case 0:
			done = SlModel_SkinPositions4(&positions, count, bones, &weights, &indices, &outPositions, -1);
			break;
		case 1:
			done = SlModel_SkinOneFrame4(&positions, &outPositions, count, bones, &weights, &frames, &outFrames, &indices, -1);
			break;
		case 2:
			done = SlModel_SkinTwoFrames2(&positions, &frames, count, bones, &indices, &weights, &outPositions, &outFrames, -1);
			break;
		}
	}
	for (unsigned int vertex = done; vertex < count; ++vertex)
	{
		SlSimdMath::SlVector4 skinned[kMaxFrames];
		for (unsigned int f = 0; f < frameCount; ++f)
		{
			SlSimdMath::SlVec::LoadUnaligned(*frames).Store(skinned[f]);
			++frames;
		}
		const SlSimdMath::SlMatrix4 blended = SlModel_BlendBones(bones, *weights, indices);
		for (unsigned int f = 0; f < frameCount; ++f)
		{
			SlSimdMath::TransformNormal(SlSimdMath::SlVec(skinned[f]), blended).Store(skinned[f]);
		}
		SlSimdMath::TransformPoint(SlSimdMath::SlVec::LoadUnaligned(*positions), blended).StoreUnaligned(*outPositions);
		for (unsigned int f = 0; f < frameCount; ++f)
		{
			SlSimdMath::SlVec(skinned[f]).StoreUnaligned(*outFrames);
		}
		outFrames += frameCount;
		++positions;
		++outPositions;
		++weights;
		indices += kIndicesPerVertex;
	}
}

// CmdTestVisibilityNoSphere with the part's cull sphere tested: an instance only partly in tests the sphere through the
// part's matrix and keeps what the test says (out or in part, or in), building the part's frustum when asked.
void SlModel::CmdTestVisibility(SlRenderContext&, SlRenderCommandWork& work)
{
	const SlModelCmdTestVisibility* const command = static_cast<const SlModelCmdTestVisibility*>(work.m_pCommand);
	if (command->m_floatGate != -1 && !(m_pBoneFloats[command->m_floatGate] > 0.5))
	{
		work.m_next = command->m_skip;
		return;
	}
	bool anyIn = false;
	for (unsigned int i = 0; i < work.m_state.m_currentCount; ++i)
	{
		SlModelInstanceData& instance = work.m_state.m_pCurrent[i];
		if (instance.m_cull == SlModelVisibility_Outside)
		{
			instance.m_visibility = SlModelVisibility_Outside;
			continue;
		}
		instance.m_visibility = SlModelVisibility_Unknown;
		if (command->m_selector != -1 && instance.m_selectors[command->m_selector] != command->m_selectorValue)
		{
			instance.m_visibility = SlModelVisibility_Outside;
		}
		if ((command->m_mask & instance.m_mask) == 0)
		{
			instance.m_visibility = SlModelVisibility_Outside;
		}
		if (instance.m_visibility != 0)
		{
			continue;
		}
		if (command->m_bone == -1)
		{
			instance.m_nodeMatrix = instance.m_matrix;
		}
		else
		{
			SlSimdMath::Multiply(GetBone(command->m_bone), SlSimdMath::SlMat(instance.m_poseBase)).Store(instance.m_nodeMatrix);
		}
		if (instance.m_cull == SlModelVisibility_Crossing)
		{
			const unsigned short visibility = static_cast<unsigned short>(SlModel_ClassifySphere(instance.m_nodeMatrix,
				m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere, work.m_frustum));
			instance.m_visibility = visibility;
			if (visibility >= SlModelVisibility_Crossing)
			{
				if (visibility == SlModelVisibility_Crossing && command->m_buildFrustum != 0)
				{
					SlSimdMath::SlMatrix4 clip;
					SlSimdMath::Multiply(instance.m_nodeMatrix, SlSimdMath::SlMat(work.m_viewProjection)).Store(clip);
					SlFrustum_FromMatrix(clip, instance.m_planes);
				}
				anyIn = true;
			}
		}
		else
		{
			instance.m_visibility = SlModelVisibility_Inside;
			anyIn = true;
		}
	}
	if (anyIn)
	{
		work.m_next += work.m_pCommand->m_size;
		return;
	}
	work.m_next = command->m_skip;
}

// Nothing without the pose the resource needs (bones or user floats). The command block starts
// from the context (its view-projection, view, frustum planes, projection scale and viewport) and
// the instances. Each instance not yet classified is classified against the frustum by the
// model's bounds centre; its pose base is its matrix, or with a root bone the inverse of that
// bone times its matrix. Then the commands run until the end command; a material they left set
// is unset.
void SlModel::RenderInstancesCommon(SlRenderContext& context, unsigned int count, SlModelInstanceData* instances, unsigned int pass)
{
	using namespace SlSimdMath;
	const SlModelResource* const resource = m_pResource.Get();
	if (resource->m_boneCount != 0 && m_pBones == 0)
	{
		return;
	}
	if (resource->m_userFloatCount != 0 && m_pBoneFloats == 0)
	{
		return;
	}
	SlRenderCommandWork work;
	SlMat(context.m_viewProjection).Store(work.m_viewProjection);
	work.m_projectionScaleY = context.m_projection.row[1].Y();
	SlMat(context.m_view).Store(work.m_view);
	SlMat(context.m_vpFrustum).Store(work.m_frustum);
	work.m_rootCount = count;
	work.m_pRoots = instances;
	work.m_pData = resource->m_pCommands;
	work.m_pCommand = reinterpret_cast<const SlModelCommand*>(resource->m_pCommands);
	work.m_next = 0;
	work.m_pInstances = 0;
	work.m_pvsVolume = context.m_pvsVolume;
	work.m_unknownE0 = -1;
	work.m_state.m_currentCount = count;
	work.m_state.m_pCurrent = instances;
	work.m_state.m_pass = pass;
	work.m_state.m_pMaterial = 0;
	work.m_state.m_pBindMatrices = 0;
	work.m_state.m_pUserFloats = m_pBoneFloats;
	work.m_state.m_firstThisFrame = 0;
	work.m_state.m_pDynamicBuffers = 0;
	work.m_state.m_pPreviousDynamicBuffers = 0;
	work.m_state.m_pVolumeRoots = 0;
	work.m_state.m_drawnCount = 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlModelInstanceData& instance = instances[i];
		if (instance.m_cull == SlModelVisibility_Unknown)
		{
			instance.m_cull = static_cast<unsigned short>(SlModel_ClassifySphere(instance.m_matrix, m_centre, work.m_frustum));
		}
		const int root = m_pResource->m_rootBone;
		if (root == -1)
		{
			SlMat(instance.m_matrix).Store(instance.m_poseBase);
		}
		else
		{
			Multiply(Inverse(SlMat(GetBone(root))), instance.m_matrix).Store(instance.m_poseBase);
		}
	}
	const SlModelCommand* command = reinterpret_cast<const SlModelCommand*>(work.m_pData);
	if (command->m_type == SlModelCommandType_End)
	{
		return;
	}
	do
	{
		(this->*ms_pRenderCommands[command->m_type])(context, work);
		command = reinterpret_cast<const SlModelCommand*>(work.m_pData + work.m_next);
		work.m_pCommand = command;
	} while (command->m_type != SlModelCommandType_End);
	if (work.m_state.m_pMaterial != 0)
	{
		work.m_state.m_pMaterial->Unset(context);
	}
}

// One instance drawn: the matrix, not yet classified, with the mask and the selector bytes.
void SlModel::Render(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix, unsigned int pass, unsigned int mask,
	unsigned int selectors)
{
	using namespace SlSimdMath;
	SlModelInstanceData instance;
	SlMat(matrix).Store(instance.m_matrix);
	instance.m_cull = SlModelVisibility_Unknown;
	instance.m_mask = mask;
	instance.m_selectorWord = selectors;
	m_platform.m_pModel->RenderInstancesCommon(context, 1, &instance, pass);
}

// The caller's work instances drawn with the model.
void SlModel_Platform::RenderInstances(SlRenderContext& context, unsigned int count, SlModelInstanceData* instances, unsigned int mode)
{
	m_pModel->RenderInstancesCommon(context, count, instances, mode);
}

// both vertex streams are copied from the sources, then every morph target with a weight (its user float) of at least
// 1e-20 adds its deltas, times the weight, to the components its records mark. The four morphed attributes are found
// in the declaration by usage (0, 1, 4 and 5) with enough components (or the packed type); floats (type 5) get the
// delta added, half floats (type 4) are converted, added and converted back, and the packed type (6, three signed
// 10-bit values in a word) is unpacked to -1..1, added, clamped and packed again. Records of vertices past the mesh's
// and components of attributes it lacks only skip their deltas.
void SlModelSegment_SetMorphStreams(const SlMeshCullTree& mesh, const SlModelDrawState& state, const void* source0, const void* source1,
	void* dest0, void* dest1)
{
	const unsigned int numVertices = mesh.m_pNodes->m_numVertices;
	unsigned int streamStrides[2];
	streamStrides[0] = mesh.m_pStream0 != 0 ? mesh.m_pStream0->m_stride : 0;
	streamStrides[1] = mesh.m_pFrameStream != 0 ? mesh.m_pFrameStream->m_stride : 0;
	unsigned char* streams[2];
	streams[0] = static_cast<unsigned char*>(dest0);
	streams[1] = static_cast<unsigned char*>(dest1);
	memcpy(dest0, source0, streamStrides[0] * numVertices);
	if (streamStrides[1] != 0)
	{
		memcpy(dest1, source1, streamStrides[1] * numVertices);
	}

	const SlMorphData* const morph = mesh.m_pMorphData;
	const unsigned int numTargets = morph->m_numTargets;
	const unsigned int packedCounts = morph->m_componentCounts;
	const unsigned int* const weightIndices = morph->m_tables;
	const unsigned int* const recordCounts = weightIndices + numTargets;
	const unsigned int* const deltaCounts = recordCounts + numTargets;
	const SlMorphRecord* records = reinterpret_cast<const SlMorphRecord*>(deltaCounts + numTargets);
	const SlMorphRecord* lastRecord = records;
	for (unsigned int i = 0; i < numTargets; ++i)
	{
		lastRecord += recordCounts[i];
	}
	const unsigned short* deltas = reinterpret_cast<const unsigned short*>(lastRecord);

	const SlVertexDeclaration* const declaration = mesh.m_pDeclaration;
	const SlVertexAttribute* const elements = declaration->m_pElements;
	const unsigned int numElements = declaration->m_numElements;
	unsigned char counts[4];
	counts[0] = static_cast<unsigned char>(packedCounts);
	counts[1] = static_cast<unsigned char>(packedCounts >> 8);
	counts[2] = static_cast<unsigned char>(packedCounts >> 16);
	counts[3] = static_cast<unsigned char>(packedCounts >> 24);
	unsigned char types[4];
	unsigned int strides[4];
	unsigned char* bases[4];
	for (unsigned int a = 0; a < 4; ++a)
	{
		types[a] = kMorphType_Float;
		strides[a] = 0;
		bases[a] = 0;
		for (unsigned int e = 0; e < numElements; ++e)
		{
			const SlVertexAttribute& element = elements[e];
			if (element.m_usage == uiAttribList[a] && (element.m_type == kMorphType_Packed || element.m_count >= counts[a]))
			{
				types[a] = element.m_type;
				strides[a] = streamStrides[element.m_stream];
				bases[a] = streams[element.m_stream] + element.m_offset;
				break;
			}
		}
	}

	for (unsigned int t = 0; t < numTargets; ++t)
	{
		const float weight = state.m_pUserFloats[weightIndices[t]];
		const SlMorphRecord* const recordsEnd = records + recordCounts[t];
		const unsigned short* const deltasEnd = deltas + deltaCounts[t];
		if (weight >= kMorphMinWeight)
		{
			while (records != recordsEnd)
			{
				const unsigned int vertex = records->m_vertex;
				unsigned short mask = records->m_mask;
				++records;
				unsigned char* components[4];
				components[0] = bases[0] + strides[0] * vertex;
				components[1] = bases[1] + strides[1] * vertex;
				components[2] = bases[2] + strides[2] * vertex;
				components[3] = bases[3] + strides[3] * vertex;
				if (vertex < numVertices)
				{
					for (unsigned int a = 0; a < 4 && mask != 0; ++a)
					{
						unsigned char* const component = components[a];
						const unsigned int count = counts[a];
						if (component != 0 && types[a] == kMorphType_Float)
						{
							float* values = reinterpret_cast<float*>(component);
							for (unsigned int j = 0; j < count && mask != 0; ++j)
							{
								if ((mask & 1) != 0)
								{
									*values = ::half::_toFloat[*deltas++].f * weight + *values;
								}
								mask >>= 1;
								++values;
							}
						}
						else if (component != 0 && types[a] == kMorphType_Half)
						{
							unsigned short* values = reinterpret_cast<unsigned short*>(component);
							for (unsigned int j = 0; j < count && mask != 0; ++j)
							{
								if ((mask & 1) != 0)
								{
									const float value = half::_toFloat[*deltas++].f * weight + half::_toFloat[*values].f;
									*values = ::half(value).m_bits;
								}
								mask >>= 1;
								++values;
							}
						}
						else if (component != 0 && types[a] == kMorphType_Packed)
						{
							unsigned int* const value = reinterpret_cast<unsigned int*>(component);
							unsigned int position = 0;
							int shift = 22;
							unsigned int bits = 0x3FF;
							for (unsigned int j = 0; j < count && mask != 0; ++j)
							{
								if ((mask & 1) != 0)
								{
									const unsigned int packed = *value;
									float unpacked = static_cast<float>((static_cast<int>(packed << shift) >> 22) / 511.0);
									unpacked = half::_toFloat[*deltas++].f * weight + unpacked;
									if (unpacked >= 1.0f)
									{
										unpacked = 1.0f;
									}
									else if (unpacked <= -1.0f)
									{
										unpacked = -1.0f;
									}
									const float scaled = static_cast<float>(unpacked * 511.0);
									*value = (static_cast<unsigned int>(scaled) << position) & bits | ~bits & packed;
								}
								position += 10;
								mask >>= 1;
								shift -= 10;
								bits <<= 10;
							}
						}
						else
						{
							for (unsigned int j = 0; j < count && mask != 0; ++j)
							{
								if ((mask & 1) != 0)
								{
									++deltas;
								}
								mask >>= 1;
							}
						}
					}
				}
				else
				{
					while (mask != 0)
					{
						if ((mask & 1) != 0)
						{
							++deltas;
						}
						mask >>= 1;
					}
				}
			}
		}
		records = recordsEnd;
		deltas = deltasEnd;
	}
}

// The model's own materials: each replaced by a new material made from it.
void SlModel::InstanceMaterials(SlRenderContext& context)
{
	for (unsigned int i = 0; i < m_materialCount; ++i)
	{
		const SlResPtr<SlMaterial2> source = m_pMaterials[i];
		m_pMaterials[i] = SlMaterial2_Allocate();
		m_pMaterials[i]->Instance(context, source);
	}
}

// This instance made from another: its centre, resource, materials count, name, bones and work area
// size (a zeroed work area of its own); its own material array holding the source's materials
// (flags 0) or new materials instanced from them; then the work area set up.
void SlModel::Instance(SlRenderContext& context, SlResPtr<SlModel> source, unsigned int flags)
{
	m_centre = source->m_centre;
	m_pResource = source->m_pResource;
	m_materialCount = source->m_materialCount;
	m_pName = source->m_pName;
	m_nameHash = source->m_nameHash;
	m_pBones = source->m_pBones;
	m_pBoneFloats = source->m_pBoneFloats;
	m_workAreaSize = source->m_workAreaSize;
	if (m_workAreaSize != 0)
	{
		m_pWorkArea = static_cast<char*>(g_SlRenderAllocator.Alloc(WorkAreaAllocSize(m_workAreaSize), 16));
		memset(m_pWorkArea, 0, WorkAreaAllocSize(m_workAreaSize));
	}
	unsigned int count = m_materialCount;
	SlResPtr<SlMaterial2>* const materials =
		static_cast<SlResPtr<SlMaterial2>*>(g_SlRenderAllocator.Alloc(count * sizeof(SlResPtr<SlMaterial2>), 16));
	if (materials != 0)
	{
		for (SlResPtr<SlMaterial2>* material = materials; count != 0; --count, ++material)
		{
			new (material) SlResPtr<SlMaterial2>();
		}
	}
	m_pMaterials = materials;
	if (flags != 0)
	{
		for (unsigned int i = 0; i < m_materialCount; ++i)
		{
			m_pMaterials[i] = SlMaterial2_Allocate();
			m_pMaterials[i]->Instance(context, source->m_pMaterials[i]);
		}
	}
	else
	{
		for (unsigned int i = 0; i < m_materialCount; ++i)
		{
			m_pMaterials[i] = source->m_pMaterials[i];
		}
	}
	InitWorkArea(context);
}

// One mesh drawn for the instances the commands run over. A new material is set (the old one unset;
// the depth-only pass writes no colour and culls clockwise, the pass 0xB writes the second target's
// colour). A morphed or skinned mesh is written into this frame's dynamic buffers the first time in
// a frame (from its streams' initial data, the root node's vertices); its streams are those buffers,
// otherwise the mesh's own from its first vertex. Then the third stream and the indices. Without
// instancing each instance in view gets its world matrix and is drawn whole, or, when partly in view,
// through its cull tree (or the level of detail's root nodes). Instanced, the matrices of all go into
// the shared instance stream and one draw does them, and an instance partly in view is drawn again on
// its own through the cull tree. The level of detail's roots are used up.
namespace
{
	// Not in the original game: the morphed vertices are made in system memory, not in the locked vertex buffer.
	// The original copies the mesh into the locked buffer and then reads it back (the morph's adds, then the
	// skinning's source), and a locked dynamic buffer is write-combined memory, where reads are very slow; the
	// buffer is now only written. Draw calls are made on the render thread alone.
	struct SlModel_MorphScratch
	{
		void* m_pData;
		unsigned int m_size;
	};
	SlModel_MorphScratch g_SlModel_morphScratch[2];

	void* SlModel_MorphScratchFor(int stream, unsigned int size)
	{
		SlModel_MorphScratch& scratch = g_SlModel_morphScratch[stream];
		if (scratch.m_size < size)
		{
			_aligned_free(scratch.m_pData);
			scratch.m_size = (size + 0xFFFF) & ~0xFFFFu;
			scratch.m_pData = _aligned_malloc(scratch.m_size, 16);
		}
		return scratch.m_pData;
	}

}

void __fastcall SlModel_DrawMesh(SlRenderContext& context, SlModelDrawState& state, const SlMeshCullTree& mesh)
{
	const bool gathering = SlRayTracedLighting::s_gathering;  // not in the original: only the mesh is wanted, nothing drawn
	if (!gathering && state.m_pMaterial != state.m_pNextMaterial)
	{
		if (state.m_pMaterial != 0)
		{
			state.m_pMaterial->Unset(context);
		}
		SlMaterial2* const material = state.m_pNextMaterial;
		if (material != 0)
		{
			SlMaterial2_Platform::Set(context, &material->m_platform, state.m_pass, 0, true);
		}
		if (state.m_pass == 10)
		{
			if (context.m_renderStates[D3DRS_COLORWRITEENABLE] != 0)
			{
				context.m_renderStates[D3DRS_COLORWRITEENABLE] = 0;
				context.m_pDevice->SetRenderState(D3DRS_COLORWRITEENABLE, 0);
			}
			if (context.m_renderStates[D3DRS_COLORWRITEENABLE1] != 0)
			{
				context.m_renderStates[D3DRS_COLORWRITEENABLE1] = 0;
				context.m_pDevice->SetRenderState(D3DRS_COLORWRITEENABLE1, 0);
			}
			if (context.m_renderStates[D3DRS_COLORWRITEENABLE2] != 0)
			{
				context.m_renderStates[D3DRS_COLORWRITEENABLE2] = 0;
				context.m_pDevice->SetRenderState(D3DRS_COLORWRITEENABLE2, 0);
			}
			if (context.m_renderStates[D3DRS_COLORWRITEENABLE3] != 0)
			{
				context.m_renderStates[D3DRS_COLORWRITEENABLE3] = 0;
				context.m_pDevice->SetRenderState(D3DRS_COLORWRITEENABLE3, 0);
			}
			if (context.m_renderStates[D3DRS_CULLMODE] != D3DCULL_CW)
			{
				context.m_renderStates[D3DRS_CULLMODE] = D3DCULL_CW;
				context.m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
			}
		}
		else if (state.m_pass != 12 && state.m_pass == 11)
		{
			SlRenderContext_SetRenderState(0xF, D3DRS_COLORWRITEENABLE3, context);
		}
		state.m_pMaterial = material;
	}
	if (!gathering)
	{
		context.m_pDevice->SetVertexDeclaration(mesh.m_pDeclaration->m_platform.m_pDeclaration);
	}

	if (mesh.m_pMorphData == 0 && mesh.m_pSkinWeights == 0)
	{
		if (mesh.m_pStream0 != 0 && !gathering)
		{
			mesh.m_pStream0->m_platform.Set(context, 0, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), mesh.m_firstVertex);
		}
		if (mesh.m_pFrameStream != 0 && !gathering)
		{
			mesh.m_pFrameStream->m_platform.Set(context, 1, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), mesh.m_firstVertex);
		}
	}
	else
	{
		if (state.m_firstThisFrame != 0)
		{
			const SlMeshCullNode& root = mesh.m_pNodes[0];
			const unsigned int first = mesh.m_firstVertex + root.m_minVertex;
			const void* source0 = static_cast<const char*>(mesh.m_pStream0->m_platform.m_pInitialData) + mesh.m_pStream0->m_stride * first;
			const void* source1 = 0;
			if (mesh.m_pFrameStream != 0)
			{
				source1 = static_cast<const char*>(mesh.m_pFrameStream->m_platform.m_pInitialData) + mesh.m_pFrameStream->m_stride * first;
			}
			SlVertexLock lock0;
			state.m_pDynamicBuffers[0]->m_platform.Lock(context, 0, root.m_numVertices * state.m_pDynamicBuffers[0]->m_stride, &lock0);
			if (lock0.data == 0)
			{
				return;
			}
			void* out1 = 0;
			if (state.m_pDynamicBuffers[1] != 0)
			{
				SlVertexLock lock1;
				state.m_pDynamicBuffers[1]->m_platform.Lock(context, 0, root.m_numVertices * state.m_pDynamicBuffers[1]->m_stride, &lock1);
				out1 = lock1.data;
			}
			if (mesh.m_pMorphData != 0)
			{
				const unsigned int size0 = mesh.m_pStream0->m_stride * root.m_numVertices;
				const unsigned int size1 = mesh.m_pFrameStream != 0 ? mesh.m_pFrameStream->m_stride * root.m_numVertices : 0;
				void* const morphed0 = SlModel_MorphScratchFor(0, size0);
				void* const morphed1 = size1 != 0 ? SlModel_MorphScratchFor(1, size1) : 0;
				SlModelSegment_SetMorphStreams(mesh, state, source0, source1, morphed0, morphed1);
				source0 = morphed0;
				source1 = morphed1;
				if (mesh.m_pSkinWeights == 0)
				{
					memcpy(lock0.data, morphed0, size0);
					if (out1 != 0 && size1 != 0)
					{
						memcpy(out1, morphed1, size1);
					}
				}
			}
			if (mesh.m_pSkinWeights != 0)
			{
				SlModel_SkinVertices(state.m_pBindMatrices, static_cast<const SlSimdMath::SlVector4*>(source1), &mesh,
					static_cast<const SlSimdMath::SlVector4*>(source0), static_cast<SlSimdMath::SlVector4*>(lock0.data),
					static_cast<SlSimdMath::SlVector4*>(out1));
			}
			state.m_pDynamicBuffers[0]->Unlock(context);
			if (state.m_pDynamicBuffers[1] != 0)
			{
				state.m_pDynamicBuffers[1]->Unlock(context);
			}
		}
		state.m_pDynamicBuffers[0]->m_platform.Set(context, 0, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), 0);
		if (state.m_pDynamicBuffers[1] != 0)
		{
			state.m_pDynamicBuffers[1]->m_platform.Set(context, 1, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), 0);
		}
	}
	if (gathering)
	{
		SlRayTracedLighting::AddMesh(context, state, mesh);
		state.m_pVolumeRoots = 0;
		return;
	}
	if (mesh.m_pStream2 != 0)
	{
		mesh.m_pStream2->m_platform.Set(context, 2, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), mesh.m_firstVertex);
	}
	if (mesh.m_pIndexStream->m_platform.m_pIndexBuffer != 0)
	{
		context.m_pDevice->SetIndices(mesh.m_pIndexStream->m_platform.m_pIndexBuffer);
	}

	// not in the original: the models drawn again for their motion
	if (SlMotionVectors::s_drawing && !SlMotionVectors::SetMesh(context, state, mesh))
	{
		state.m_pVolumeRoots = 0;
		return;
	}

	if (mesh.m_instanced != 0)
	{
		if (mesh.m_drawWhole == 1)
		{
			{
				unsigned int count = 0;
				for (unsigned int i = 0; i < state.m_currentCount; ++i)
				{
					if (state.m_pCurrent[i].m_visibility > 1)
					{
						++count;
					}
				}
				if (count != 0)
				{
					SlVertexLock lock;
					g_SlModelLibrary_instanceStream->m_platform.Lock(context, 0, count * 24, &lock);
					SlSimdMath::SlVector4* out = static_cast<SlSimdMath::SlVector4*>(lock.data);
					for (unsigned int i = 0; i < state.m_currentCount; ++i)
					{
						if (state.m_pCurrent[i].m_visibility > 1)
						{
							const SlSimdMath::SlMat transposed = SlSimdMath::Transpose(SlSimdMath::SlMat(state.m_pCurrent[i].m_nodeMatrix));
							transposed.r[0].Store(out[0]);
							transposed.r[1].Store(out[1]);
							transposed.r[2].Store(out[2]);
							out += 3;
						}
					}
					g_SlModelLibrary_instanceStream->Unlock(context);
					g_SlModelLibrary_instanceStream.Get()->m_platform.Set(context, 3, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), 0);
					const unsigned int frequency = count | D3DSTREAMSOURCE_INDEXEDDATA;
					context.m_pDevice->SetStreamSourceFreq(0, frequency);
					context.m_pDevice->SetStreamSourceFreq(1, frequency);
					context.m_pDevice->SetStreamSourceFreq(2, frequency);
					context.m_pDevice->SetStreamSourceFreq(3, D3DSTREAMSOURCE_INSTANCEDATA | 1);
					context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, mesh.m_pNodes[0].m_minVertex,
						mesh.m_pNodes[0].m_numVertices, mesh.m_baseIndex + mesh.m_pNodes[0].m_startIndex,
						mesh.m_pNodes[0].m_indexCount / 3);
				}
			}
		}
		else
		{
			{
				unsigned int count = 0;
				for (unsigned int i = 0; i < state.m_currentCount; ++i)
				{
					if (state.m_pCurrent[i].m_visibility > 2)
					{
						++count;
					}
				}
				if (count != 0)
				{
					SlVertexLock lock;
					g_SlModelLibrary_instanceStream->m_platform.Lock(context, 0, count * 24, &lock);
					SlSimdMath::SlVector4* out = static_cast<SlSimdMath::SlVector4*>(lock.data);
					for (unsigned int i = 0; i < state.m_currentCount; ++i)
					{
						if (state.m_pCurrent[i].m_visibility > 2)
						{
							const SlSimdMath::SlMat transposed = SlSimdMath::Transpose(SlSimdMath::SlMat(state.m_pCurrent[i].m_nodeMatrix));
							transposed.r[0].Store(out[0]);
							transposed.r[1].Store(out[1]);
							transposed.r[2].Store(out[2]);
							out += 3;
						}
					}
					g_SlModelLibrary_instanceStream->Unlock(context);
					g_SlModelLibrary_instanceStream.Get()->m_platform.Set(context, 3, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), 0);
					const unsigned int frequency = count | D3DSTREAMSOURCE_INDEXEDDATA;
					context.m_pDevice->SetStreamSourceFreq(0, frequency);
					context.m_pDevice->SetStreamSourceFreq(1, frequency);
					context.m_pDevice->SetStreamSourceFreq(2, frequency);
					context.m_pDevice->SetStreamSourceFreq(3, D3DSTREAMSOURCE_INSTANCEDATA | 1);
					context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, mesh.m_pNodes[0].m_minVertex,
						mesh.m_pNodes[0].m_numVertices, mesh.m_baseIndex + mesh.m_pNodes[0].m_startIndex,
						mesh.m_pNodes[0].m_indexCount / 3);
				}
			}
			for (unsigned int i = 0; i < state.m_currentCount; ++i)
			{
				if (state.m_pCurrent[i].m_visibility == SlModelVisibility_Crossing)
				{
					SlVertexLock lock;
					g_SlModelLibrary_instanceStream->m_platform.Lock(context, 0, 24, &lock);
					SlSimdMath::SlVector4* const out = static_cast<SlSimdMath::SlVector4*>(lock.data);
					{
						const SlSimdMath::SlMat transposed = SlSimdMath::Transpose(SlSimdMath::SlMat(state.m_pCurrent[i].m_nodeMatrix));
						transposed.r[0].Store(out[0]);
						transposed.r[1].Store(out[1]);
						transposed.r[2].Store(out[2]);
					}
					g_SlModelLibrary_instanceStream.Get()->Unlock(context);
					g_SlModelLibrary_instanceStream.Get()->m_platform.Set(context, 3, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), 0);
					context.m_pDevice->SetStreamSourceFreq(0, D3DSTREAMSOURCE_INDEXEDDATA | 1);
					context.m_pDevice->SetStreamSourceFreq(1, D3DSTREAMSOURCE_INDEXEDDATA | 1);
					context.m_pDevice->SetStreamSourceFreq(2, D3DSTREAMSOURCE_INDEXEDDATA | 1);
					context.m_pDevice->SetStreamSourceFreq(3, D3DSTREAMSOURCE_INSTANCEDATA | 1);
					SlModel_DrawCullTree(mesh, context, state.m_pCurrent[i].m_planes);
				}
			}
		}
		context.m_pDevice->SetStreamSourceFreq(0, 1);
		context.m_pDevice->SetStreamSourceFreq(1, 1);
		context.m_pDevice->SetStreamSourceFreq(2, 1);
		context.m_pDevice->SetStreamSourceFreq(3, 1);
	}
	else
	{
		if (mesh.m_drawWhole == 1)
		{
			for (unsigned int i = 0; i < state.m_currentCount; ++i)
			{
				if (state.m_pCurrent[i].m_visibility > 1 &&
					(!SlMotionVectors::s_drawing || SlMotionVectors::SetInstance(context, i, state.m_pCurrent[i].m_nodeMatrix)))
				{
					float* const data = context.m_boundBuffers[SlModelLibrary::kSlot_World]->Lock(context);
					SlMatrix4_StoreTransposed3x4(data, state.m_pCurrent[i].m_nodeMatrix);
					context.m_boundBuffers[SlModelLibrary::kSlot_World]->Unlock();
					SlRenderer::SetConstantBuffer(context, SlModelLibrary::kSlot_World, context.m_boundBuffers[SlModelLibrary::kSlot_World]);
					context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, mesh.m_pNodes[0].m_minVertex,
						mesh.m_pNodes[0].m_numVertices, mesh.m_baseIndex + mesh.m_pNodes[0].m_startIndex,
						mesh.m_pNodes[0].m_indexCount / 3);
				}
			}
		}
		else
		{
			for (unsigned int i = 0; i < state.m_currentCount; ++i)
			{
				if (state.m_pCurrent[i].m_visibility > 1 &&
					(!SlMotionVectors::s_drawing || SlMotionVectors::SetInstance(context, i, state.m_pCurrent[i].m_nodeMatrix)))
				{
					float* const data = context.m_boundBuffers[SlModelLibrary::kSlot_World]->Lock(context);
					SlMatrix4_StoreTransposed3x4(data, state.m_pCurrent[i].m_nodeMatrix);
					context.m_boundBuffers[SlModelLibrary::kSlot_World]->Unlock();
					SlRenderer::SetConstantBuffer(context, SlModelLibrary::kSlot_World, context.m_boundBuffers[SlModelLibrary::kSlot_World]);
					if (state.m_pCurrent[i].m_visibility == SlModelVisibility_Inside)
					{
						context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, mesh.m_pNodes[0].m_minVertex,
							mesh.m_pNodes[0].m_numVertices, mesh.m_baseIndex + mesh.m_pNodes[0].m_startIndex,
							mesh.m_pNodes[0].m_indexCount / 3);
					}
					else if (state.m_pVolumeRoots != 0)
					{
						SlModel_DrawCullTreeList(context, state.m_pVolumeRoots, mesh, state.m_pCurrent[i].m_planes);
					}
					else
					{
						SlModel_DrawCullTree(mesh, context, state.m_pCurrent[i].m_planes);
					}
				}
			}
		}
	}
	state.m_pVolumeRoots = 0;
}

bool SlModel::s_fullDetail = false;

// The level of detail of each instance in view whose selector byte is still unset (0xFF): the
// command's cull sphere, on the part's matrix (its bone's, or the instance's own) and seen from
// the camera, has a size on screen of radius x the projection's y scale / depth (the depth at
// least 0.0001); the selector becomes the value of the first range [min, max) that holds it, or
// stays 0xFF when none does. Not in the original: with s_fullDetail any size under the end of the largest range gets that
// range's value, the most detailed version, so nothing changes shape or vanishes for being small.
void SlModel::CmdSelectLod(SlRenderContext&, SlRenderCommandWork& work)
{
	using namespace SlSimdMath;
	const SlModelCmdSelectLod* const command = static_cast<const SlModelCmdSelectLod*>(work.m_pCommand);
	const SlModelLodRange* largest = 0;
	for (unsigned short r = 0; s_fullDetail && r < command->m_rangeCount; ++r)
	{
		const SlModelLodRange& range = command->m_ranges[r];
		if (largest == 0 || range.m_max > largest->m_max || (range.m_max == largest->m_max && range.m_min > largest->m_min))
		{
			largest = &range;
		}
	}
	for (unsigned int i = 0; i < work.m_state.m_currentCount; ++i)
	{
		SlModelInstanceData& instance = work.m_state.m_pCurrent[i];
		if (instance.m_cull == SlModelVisibility_Outside)
		{
			continue;
		}
		unsigned char& selector = instance.m_selectors[command->m_selector];
		if (selector != 0xFF)
		{
			continue;
		}
		const SlMat nodeView = command->m_bone == -1 ? Multiply(instance.m_matrix, SlMat(work.m_view))
			: Multiply(Multiply(GetBone(command->m_bone), SlMat(instance.m_poseBase)), SlMat(work.m_view));
		const SlVector4& sphere = m_pResource.Get()->m_pCullSpheres[command->m_sphere].m_sphere;
		SlVector4 centre;
		TransformPoint(SlVec(sphere), nodeView).Store(centre);
		float depth = -centre.Z();
		if (depth < kSelectLodMinDepth)
		{
			depth = 0.0001f;
		}
		const float size = work.m_projectionScaleY * sphere.W() / depth;
		int value = largest != 0 && size < largest->m_max ? largest->m_value : -1;
		for (unsigned short r = 0; largest == 0 && r < command->m_rangeCount; ++r)
		{
			if (command->m_ranges[r].m_min <= size && size < command->m_ranges[r].m_max)
			{
				value = command->m_ranges[r].m_value;
				break;
			}
		}
		selector = static_cast<unsigned char>(value);
	}
	work.m_next += work.m_pCommand->m_size;
}

// each command of the material animation (run over the model's user floats) writes into one of the material's
// constant buffers. A constant takes a user float (into a component); a texture transform builds rows from the
// scroll, the scale (1 by default) and the rotation about the centre (0.5, -0.5), turned clockwise by the angle in
// degrees.
void SlModel::SetMaterialAnim(SlRenderContext& context, SlResPtr<SlMaterial2> material, unsigned char* anim)
{
	using namespace SlSimdMath;
	const char* const commands = reinterpret_cast<const char*>(anim);
	unsigned int offset = 0;
	const SlMaterialAnimCommand* command = reinterpret_cast<const SlMaterialAnimCommand*>(anim);
	while (command->m_type != SlModelCommandType_End)
	{
		switch (command->m_type)
		{
		case SlModelCommandType_MaterialTexTransform:
		{
			const SlMaterialAnimTexTransform* const transform = static_cast<const SlMaterialAnimTexTransform*>(command);
			float scaleU = 1.0f;
			float scaleV = 1.0f;
			float scrollU = 0.0f;
			float scrollV = 0.0f;
			SlMat centre = SlMat::IdentityRows();
			SlMat turned = SlMat::IdentityRows();
			if (transform->m_scrollU != -1)
			{
				scrollU = m_pBoneFloats[transform->m_scrollU];
			}
			if (transform->m_scrollV != -1)
			{
				scrollV = -m_pBoneFloats[transform->m_scrollV];
			}
			if (transform->m_scaleU != -1)
			{
				scaleU = m_pBoneFloats[transform->m_scaleU];
			}
			if (transform->m_scaleV != -1)
			{
				scaleV = m_pBoneFloats[transform->m_scaleV];
			}
			if (transform->m_rotation != -1)
			{
				const float angle = m_pBoneFloats[transform->m_rotation];
				SlMatrixStack::PushMatrix();
				SlMatrixStack::UnitMatrix();
				SlMatrixStack::RotateZ(static_cast<float>(-angle * static_cast<double>(kDegreesToRadians)));
				SlMatrix4 rotation;
				SlMatrixStack::GetMatrix(&rotation);
				SlMatrixStack::PopMatrix();
				const SlMat around(SlVec(rotation.row[0]) + SlVec(0.0f, 0.0f, 0.0f, static_cast<float>(0.5 - scrollU)),
					SlVec(rotation.row[1]) + SlVec(0.0f, 0.0f, 0.0f, static_cast<float>(-scrollV - 0.5)),
					SlVec(rotation.row[2]),
					SlVec(rotation.row[3]));
				centre.r[0] = centre.r[0] + SlVec(0.0f, 0.0f, 0.0f, static_cast<float>(scrollU - 0.5));
				centre.r[1] = centre.r[1] + SlVec(0.0f, 0.0f, 0.0f, static_cast<float>(scrollV + 0.5));
				turned = Multiply(around, centre);
			}
			const SlMat scale(SlVec(scaleU, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scaleV, 0.0f, 0.0f), SlVec(cZAxis), SlVec(cWAxis));
			SlMat result = Multiply(turned, scale);
			result.r[0] = result.r[0] + SlVec(0.0f, 0.0f, 0.0f, scrollU);
			result.r[1] = result.r[1] + SlVec(0.0f, 0.0f, 0.0f, scrollV);
			SlMatrix4 rows;
			result.Store(rows);
			SlResPtr<SlConstantBuffer> buffer = material->GetConstantBuffer(transform->m_buffer);
			if (buffer.Get() != 0)
			{
				float* const data = buffer->Lock(context);
				data[0] = rows.row[0].X();
				data[1] = rows.row[0].Y();
				data[2] = rows.row[0].Z();
				data[3] = rows.row[0].W();
				data[4] = rows.row[1].X();
				data[5] = rows.row[1].Y();
				data[6] = rows.row[1].Z();
				data[7] = rows.row[1].W();
				buffer->Unlock();
			}
			offset += command->m_size;
			break;
		}
		case SlModelCommandType_MaterialConstant:
		{
			const SlMaterialAnimConstant* const constant = static_cast<const SlMaterialAnimConstant*>(command);
			SlResPtr<SlConstantBuffer> buffer = material->GetConstantBuffer(constant->m_buffer);
			if (buffer.Get() != 0)
			{
				float* const target = reinterpret_cast<float*>(reinterpret_cast<char*>(buffer->Lock(context)) + constant->m_offset);
				const float* const value = &m_pBoneFloats[constant->m_value];
				switch (constant->m_component >> 2)
				{
				case 0:
					*target = *value;
					break;
				case 1:
					*target = *value;
					break;
				case 2:
				case 3:
					target[constant->m_component & 3] = *value;
					break;
				}
				buffer->Unlock();
			}
			offset += command->m_size;
			break;
		}
		default:
			offset += command->m_size;
			break;
		}
		command = reinterpret_cast<const SlMaterialAnimCommand*>(commands + offset);
	}
}

// a mesh drawn with one of the model's materials. The material's
// animation (if the command has one) runs once a frame first.
void SlModel::CmdRenderSegment(SlRenderContext& context, SlRenderCommandWork& work)
{
	const SlModelCmdRenderSegment* const command = static_cast<const SlModelCmdRenderSegment*>(work.m_pCommand);
	const SlMeshCullTree& mesh = m_pResource->m_pMeshes[command->m_mesh];
	if (command->m_materialAnim != 0)
	{
		unsigned int* const stamp = reinterpret_cast<unsigned int*>(m_pWorkArea + command->m_stampOffset);
		if (*stamp != m_frame)
		{
			SetMaterialAnim(context, m_pMaterials[command->m_material],
				reinterpret_cast<unsigned char*>(const_cast<char*>(work.m_pData)) + command->m_materialAnim);
			*stamp = m_frame;
		}
	}
	SlMaterial2* const material = m_pMaterials[command->m_material].Get();
	work.m_state.m_pNextMaterial = material;
	SlMotionVectors::s_pCommand = command;  // not from the original game
	SlModel_DrawMesh(context, work.m_state, mesh);
	work.m_next += work.m_pCommand->m_size;
}

// Unlocks the stream's buffer after writing; a failure is only logged.
void SlVertexStream::Unlock(SlRenderContext&)
{
	if (m_platform.m_pVertexBuffer != 0 && m_platform.m_pVertexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Vertex Stream %08x Failed To Unlock", m_platform.m_pVertexBuffer);
	}
}
