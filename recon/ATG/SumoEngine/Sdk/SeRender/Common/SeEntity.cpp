#include "SeEntity.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeEntityManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeSceneModel.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SePtr.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeAnimation/Common/SeAnimationSample.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlRenderCommand.h"
#include "SeAnimation/Common/SeGraphNodeFlagForUpdate.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeWindow.h"
#include "SeEntitySceneSetup.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlDebug.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeInterpolation.h"
#include <new>
#include <stdlib.h>
#include <malloc.h>
#include <math.h>
#include <unordered_map>
#include <vector>
#include <string.h>
#include <windows.h>

namespace
{
	// a colour change for the render thread: the colour, multiply (0) or add (1), and the mask
	struct ColourChange
	{
		float colour[4];
		unsigned int add;
		unsigned int mask;
	};
}

// what the update thread sends the render thread's OnUpdateWorldMatrixTask
struct __declspec(align(16)) SeEntityWorldMatrixPayload
{
	SlSimdMath::SlMatrix4 m_world;
	SlSimdMath::SlMatrix4* m_pBoneMatrices;
	float* m_pUserFloats;
	unsigned int m_reserved[2];
};

SeManagerBase* SeEntityManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A390

SeEntityManager::SeEntityManager()
{
}

SE_RTTI* SeEntityManager::GetSE_RTTI() const  // 0x005421A0
{
	return &SeEntityManager::m_SE_RTTI;
}

SE_RTTI* SeEntityManager::GetSE_RTTIPtr() const
{
	return &SeEntityManager::m_SE_RTTI;
}

SeManagerBase* SeEntityManager::GetManager() const  // 0x005421B0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeEntityManager::GetManagerListVisible()  // 0x005421D0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeEntityManager::GetMetaFileSerialise() const  // 0x005421E0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeEntityManager::SetMetaFileSerialise(unsigned int serialise)  // 0x005421F0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the pose drawn with: the given bone matrices and user floats, or the bind pose's. With user
// floats, the bounds centre and box follow the resource's bones (an absolute extent).
void SlModel::SetPose(SlRenderContext&, SlSimdMath::SlMatrix4* matrices, float* floats)
{
	m_pBones = matrices != 0 ? matrices : m_pResource->m_pBindMatrices;
	m_pBoneFloats = floats != 0 ? floats : m_pResource->m_pBindFloats;
	const int centreBone = m_pResource->m_centreBone;
	if (centreBone != -1 && floats != 0)
	{
		SlSimdMath::SlVec(_mm_loadu_ps(floats + centreBone)).Store(m_centre);
	}
	const int boundsBone = m_pResource->m_boundsBone;
	if (boundsBone != -1 && floats != 0)
	{
		const __m128 extent = _mm_loadu_ps(floats + boundsBone + 4);
		SlSimdMath::SlVec(_mm_loadu_ps(floats + boundsBone)).Store(m_boxCentre);
		SlSimdMath::SlVec(_mm_andnot_ps(SlSimdMath::SignMask().m, extent)).Store(m_boxExtent);
	}
	++m_frame;
}

SeInstanceEntityNode::SeInstanceEntityNode()
{
	m_unknown168 = 0;
	m_unknown16C = 0;
	m_sortLayer = 0;
	m_entityFlags.m_SeInstanceEntityNodeFlagsStorage = 2;
	m_drawMask = ~(kOwnModel_Instance | kOwnModel_Materials);
	m_pad17C = 0xBADF00D;
}

SE_RTTI* SeInstanceEntityNode::GetSE_RTTI() const  // 0x00542320
{
	return &SeInstanceEntityNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceEntityNode::GetSE_RTTIPtr() const
{
	return &SeInstanceEntityNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceEntityNode::GetManager() const  // 0x00542330
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceEntityNode::GetManagerListVisible()  // 0x00542350
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceEntityNode::GetMetaFileSerialise() const  // 0x00542360
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceEntityNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00542370
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// on the render thread: the scene model's level of detail is set from the queued byte (every byte
// of it: 0 fixes the first level, 0xFF gives -1, the dynamic choice)
void SeInstanceEntityNode::OnSetDebugDynamicLodTask(SlRenderContext&, void* data)
{
	// the byte given, in every byte of the lod (shl 8 / or three times)
	const unsigned int value = *static_cast<const unsigned char*>(data);
	unsigned int lod = value;
	lod = lod << 8 | value;
	lod = lod << 8 | value;
	lod = lod << 8 | value;
	m_pSceneEntity->m_lod = lod;
}

// on the render thread: the entity is drawn in the forward pass (data non-zero) or back in its
// own passes; the scene model's pass flags follow (forward only: 0x10 without the first two)
void SeInstanceEntityNode::SetForceForwardRenderTask(SlRenderContext&, void* data)
{
	m_entityFlags.m_forceForwardRender = data != 0;
	SlSceneModel* const scene = m_pSceneEntity.Get();
	if (scene != 0)
	{
		if (m_entityFlags.m_forceForwardRender)
		{
			scene->m_passFlags = (scene->m_passFlags & 0xFFFFFFFC) | SlScenePass_ForceForward;
			return;
		}
		scene->m_passFlags &= ~SlScenePass_ForceForward;
	}
}

// the model released (by the member's destructor), then the transform node
SeDefinitionEntityNode::~SeDefinitionEntityNode()
{
}

// a node that was unresolved before and is resolved now joins the graph again.
int SeInstanceEntityNode::OnPostLoadResolve()
{
	const unsigned int wasUnresolved = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0;
	const int result = SeInstanceTransformNode::OnPostLoadResolve();
	if (wasUnresolved != 0 && (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		OnAddedToGraph();
		SeGraphNode_FlagForUpdate(this);
	}
	return result;
}

// render thread: the entity's scene object released
void SeInstanceEntityNode::OnCleanupTask(SlRenderContext&, void*)
{
	m_pSceneEntity = SlSceneRef<SlSceneModel>();
}

// The graph search the entity code uses (the original's VisitDecendantsThatDeriveFrom with a
// FindVisitor): every node from the given one (the root's first child by default), its following
// siblings and children that derives from the class is added to the visitor's array. False when
// there is nothing to start from.
bool SeGraphNode::VisitDecendantsThatDeriveFrom(const SE_RTTI& type, SeGraphNodeFindVisitor& visitor, SeGraphNode* node)
{
	if (node == 0)
	{
		node = m_pFirstChild;
		if (node == 0)
		{
			return false;
		}
	}
	if (node->DerivesFrom(type) != 0)
	{
		visitor.m_pArray->Add(node);
	}
	if (node->m_pNextSibling != 0 && !VisitDecendantsThatDeriveFrom(type, visitor, node->m_pNextSibling))
	{
		return false;
	}
	if (node->m_pFirstChild != 0 && !VisitDecendantsThatDeriveFrom(type, visitor, node->m_pFirstChild))
	{
		return false;
	}
	return true;
}

SeDefinitionEntityNode::SeDefinitionEntityNode()
{
}

SE_RTTI* SeDefinitionEntityNode::GetSE_RTTI() const  // 0x00542850
{
	return &SeDefinitionEntityNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionEntityNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionEntityNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionEntityNode::GetManager() const  // 0x00542860
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionEntityNode::GetManagerListVisible()  // 0x00542880
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionEntityNode::GetMetaFileSerialise() const  // 0x00542890
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionEntityNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005428A0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// render thread: the model released
void SeDefinitionEntityNode::Cleanup(SlRenderContext&, void*)
{
	m_model.Reset();
}

int SeDefinitionEntityNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SeDefinitionEntityNode::Cleanup, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

// the model set (passed by value: the definition takes its own reference)
void SeDefinitionEntityNode::BindSlModel(SlResPtr<SlModel> model)
{
	m_model = model;
}

// an instance of the entity: named after the definition with its timestamp when no name is given,
// then its data and children instanced and the transform data copied
SePtr<SeInstanceNode> SeDefinitionEntityNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceEntityNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceEntityNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceEntityNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode>(instance.Get());
}

int SeInstanceEntityNode::OnScheduledForDeletion()
{
	ForgetInterpolation(this);
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnCleanupTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

void SeInstanceEntityNode::DebugDisableDynamicLods()
{
	const int enable = 0;
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnSetDebugDynamicLodTask, &enable, sizeof(enable));
}

// one of the model's materials, referenced (none past them)
SlResPtr<SlMaterial2> SlModel::GetMaterial(SlRenderContext&, unsigned int index) const
{
	if (index < m_materialCount)
	{
		return m_pMaterials[index];
	}
	return SlResPtr<SlMaterial2>();
}

// an entity's scene object: a scene model with no model, no render callbacks and no level of
// detail chosen
SeSceneModel::SeSceneModel()
	: m_pPreRender(0), m_pPostRender(0), m_pPreRenderData(0), m_pPostRenderData(0), m_needsProcess(0)
{
}

int SeSceneModel::Id() const
{
	return static_cast<int>(ClassId());
}

// its own class, then the scene model's
int SeSceneModel::Is(unsigned int id)
{
	return id == ClassId() || SlSceneModel::Is(id) != 0;
}

int SeSceneModel::NeedsProcess() const
{
	return m_needsProcess;
}

// drawn between its optional callbacks, each given its own data
void SeSceneModel::Process(SlRenderContext& context, unsigned int pass, unsigned int unused, unsigned int flags)
{
	if (m_pPreRender != 0)
	{
		m_pPreRender(context, m_pPreRenderData);
	}
	SlSceneModel::Process(context, pass, unused, flags);
	if (m_pPostRender != 0)
	{
		m_pPostRender(context, m_pPostRenderData);
	}
}

// render thread: the scene object takes the node's world matrix; an animated model on a shown node
// with a definition also has its pose set and its bounds centre taken from the model
void SeInstanceEntityNode::OnUpdateWorldMatrixTask(SlRenderContext& context, void* data)
{
	SlSceneModel* const scene = m_pSceneEntity.Get();
	if (scene == 0)
	{
		return;
	}
	const SeEntityWorldMatrixPayload* const payload = static_cast<const SeEntityWorldMatrixPayload*>(data);
	SlSimdMath::CopyMatrix(scene->m_matrix, payload->m_world);
	scene->UpdateCullSphere();
	if ((payload->m_pBoneMatrices == 0 && payload->m_pUserFloats == 0) || GetDefinitionPtr() == 0)
	{
		return;
	}
	SlResPtr<SlModel> model = m_pSceneEntity->GetModel();
	if (model.Get() == 0)
	{
		return;
	}
	model->SetPose(context, payload->m_pBoneMatrices, payload->m_pUserFloats);
	scene->m_boundingSphere = model->m_centre;
	scene->UpdateCullSphere();
}

namespace
{
	// the uncapped loop's moved entities (InterpolateRenderFrame)
	SeInterpolation::Set g_SeEntity_Interpolation;

	// Not in the original: pose blending for the uncapped loop (docs/UncappedFrameRatePlanA.docx 5.4). A skinned model's
	// pose changes at its animator's updates (every tick, or the 60 Hz tick); each display frame is sent the pose
	// blended between the last two (a plain lerp: the bone matrices are model space and a 60 Hz step turns them
	// little). The pose is shown one such update behind. Each pose has three display buffers,
	// used in turn: the render thread keeps drawing with the last one sent (SlModel::SetPose keeps the pointer) and at
	// most one more frame is in flight.
	struct PoseTrack
	{
		unsigned int m_joints;
		unsigned int m_floats;   // rounded up to 4
		unsigned int m_tick;     // g_simTick when the current pose came
		unsigned int m_span;     // the ticks from the pose before it (a 60 Hz tick's at most): the blend's length
		unsigned int m_slot;     // the display buffer last sent
		unsigned int m_done;     // the last send was the current pose itself: nothing more to send until it changes
		unsigned int m_send;     // the current pose to be sent as it is (a new track, or a pose that jumped to rest)
		unsigned int m_newest;   // which of the two tick poses is the current one
		unsigned int m_jumps;    // the joints that jumped into the current pose are still to be looked for
		float* m_pMemory;        // the two ticks' poses, 3 display matrix sets, then the same of the floats, then the turns

		float* Matrices(unsigned int which) const { return m_pMemory + which * m_joints * 16; }
		float* Floats(unsigned int which) const { return m_pMemory + 5 * m_joints * 16 + which * m_floats; }
		float* Turns() const { return m_pMemory + 5 * m_joints * 16 + 5 * m_floats; }   // each joint's last turn (a quaternion)
	};

	struct PosePayload
	{
		PosePayload() : m_pBoneMatrices(0), m_pUserFloats(0) {}

		SlSimdMath::SlMatrix4* m_pBoneMatrices;
		float* m_pUserFloats;
	};

	std::unordered_map<SeInstanceEntityNode*, PoseTrack> g_SeEntity_Poses;

	// Not in the original: colour fades at the frame's time. A colour change (SetColourMul / SetColourAdd) made in
	// a 60 Hz update under a ColourMotion is kept with its target and rate; each display frame of the tick after it
	// sends the colour moved on toward the target by the frame's time past the tick, so the fade is where it would
	// be then (no lag, never past the target). A fade the next update does not carry on is sent once more as the
	// update left it. Other changes are drawn as the original does.
	struct ColourTrack
	{
		float m_colour[4];
		float m_target[4];
		float m_rate[4];
		unsigned int m_mask;
		unsigned int m_tick;   // SeTickRate::g_slowUpdates once the update that made the change has ended
		unsigned int m_moved;  // a colour moved on was sent last
	};
	const SeInstanceEntityNode::ColourMotion* g_SeEntity_ColourMotion = 0;
	std::unordered_map<SeInstanceEntityNode*, ColourTrack> g_SeEntity_Colours[2];  // multiply, add

	void SeEntity_TrackColour(SeInstanceEntityNode* node, const float* colour, unsigned int mask, unsigned int add)
	{
		const SeInterpolation::TableGuard guard;
		std::unordered_map<SeInstanceEntityNode*, ColourTrack>& colours = g_SeEntity_Colours[add != 0 ? 1 : 0];
		const SeInstanceEntityNode::ColourMotion* const motion = g_SeEntity_ColourMotion;
		if (SeTickRate::g_inSlowUpdate == 0 || motion == 0)
		{
			colours.erase(node);
			return;
		}
		ColourTrack& track = colours[node];
		for (int c = 0; c < 4; ++c)
		{
			track.m_colour[c] = colour[c];
			track.m_target[c] = motion->m_target[c];
			track.m_rate[c] = motion->m_rate[c] < 0.0f ? -motion->m_rate[c] : motion->m_rate[c];
		}
		track.m_mask = mask;
		track.m_tick = SeTickRate::g_slowUpdates + 1;
		track.m_moved = 0;
	}

	// display buffers given up, freed once the render thread can no longer draw with them (frames later)
	struct PoseGrave
	{
		float* m_pMemory;
		unsigned int m_frame;
	};
	std::vector<PoseGrave> g_SeEntity_PoseGraves;
	unsigned int g_SeEntity_PoseFrame;

	void SeEntity_BuryPose(float* memory)
	{
		if (memory != 0)
		{
			PoseGrave grave = { memory, g_SeEntity_PoseFrame };
			g_SeEntity_PoseGraves.push_back(grave);
		}
	}

	void SeEntity_ForgetPose(SeInstanceEntityNode* node)
	{
		const SeInterpolation::TableGuard guard;
		std::unordered_map<SeInstanceEntityNode*, PoseTrack>::iterator found = g_SeEntity_Poses.find(node);
		if (found != g_SeEntity_Poses.end())
		{
			SeEntity_BuryPose(found->second.m_pMemory);
			g_SeEntity_Poses.erase(found);
		}
	}

	// a bone matrix's rotation as a unit quaternion: 0 when an axis is degenerate or the matrix is mirrored
	int SeEntity_JointQuat(const float* m, float q[4])
	{
		float r[9];
		for (int row = 0; row < 3; ++row)
		{
			const float length = sqrtf(m[row * 4] * m[row * 4] + m[row * 4 + 1] * m[row * 4 + 1] + m[row * 4 + 2] * m[row * 4 + 2]);
			if (length < 1e-6f)
			{
				return 0;
			}
			for (int c = 0; c < 3; ++c)
			{
				r[row * 3 + c] = m[row * 4 + c] / length;
			}
		}
		if (r[0] * (r[4] * r[8] - r[5] * r[7]) - r[1] * (r[3] * r[8] - r[5] * r[6]) + r[2] * (r[3] * r[7] - r[4] * r[6]) < 0.5f)
		{
			return 0;
		}
		SeAnimationSample::ToQuat(r, q);
		return 1;
	}

	// the turn from rotation a to rotation b
	void SeEntity_QuatDelta(const float a[4], const float b[4], float d[4])
	{
		// b * conjugate(a)
		const float ax = -a[0], ay = -a[1], az = -a[2], aw = a[3];
		d[0] = b[3] * ax + b[0] * aw + b[1] * az - b[2] * ay;
		d[1] = b[3] * ay - b[0] * az + b[1] * aw + b[2] * ax;
		d[2] = b[3] * az + b[0] * ay - b[1] * ax + b[2] * aw;
		d[3] = b[3] * aw - b[0] * ax - b[1] * ay - b[2] * az;
	}

	// A joint that turns over 90 degrees in one pose, out of step with its last turn, jumped: an animation
	// looping back to a start that looks the same (a medal spinning half a turn), or a cut. Blending it would show
	// the turn halfway for a frame (the medal edge-on and off its path: a flicker), so it shows the new pose at
	// once, as the original did. A turn in step with the last (a fast spinning wheel) still blends. lastTurn
	// (the joint's last turn over 10 degrees) becomes this one if it is over 10 degrees: the small turns a wheel
	// makes on the ticks between its 60 Hz spins (steering, suspension) leave it.
	int SeEntity_JointJumped(float lastTurn[4], const float* prev, const float* next)
	{
		if (memcmp(prev, next, 16 * sizeof(float)) == 0)
		{
			return 0;
		}
		float q1[4], q2[4], turn[4];
		if (SeEntity_JointQuat(prev, q1) == 0 || SeEntity_JointQuat(next, q2) == 0)
		{
			lastTurn[0] = lastTurn[1] = lastTurn[2] = 0.0f;
			lastTurn[3] = 1.0f;
			return 0;
		}
		const float kCosHalf90 = 0.70710678f;   // cos(90/2)
		const float kCosHalf45 = 0.92387953f;   // cos(45/2)
		const float kCosHalf10 = 0.99619470f;   // cos(10/2)
		SeEntity_QuatDelta(q1, q2, turn);
		const int jumped = fabsf(turn[3]) < kCosHalf90 &&
			fabsf(lastTurn[0] * turn[0] + lastTurn[1] * turn[1] + lastTurn[2] * turn[2] + lastTurn[3] * turn[3]) < kCosHalf45 ? 1 : 0;
		if (fabsf(turn[3]) < kCosHalf10)
		{
			for (int i = 0; i < 4; ++i)
			{
				lastTurn[i] = turn[i];
			}
		}
		return jumped;
	}

	// The pose the tick left (OnUpdatedWorldMatrix); a pose that differs from the last becomes the one blended to.
	// Only kept here: what the drawing makes of it waits for the display frame (SeEntity_SettleJumps).
	// The frame sends it from the track's own display buffers (SeEntity_SendPoses), as the animator's two buffers may
	// change under a frame still being drawn when several updates run before the next frame.
	void SeEntity_RecordPose(SeInstanceEntityNode* node, const SlSkeletonPose* pose, const SlSimdMath::SlMatrix4* bones, const float* floats)
	{
		const SeInterpolation::TableGuard guard;
		const unsigned int joints = bones != 0 ? pose->m_jointCount : 0;
		const unsigned int floatCount = floats != 0 ? (pose->m_floatCount + 3) & ~3u : 0;
		if (joints == 0 && floatCount == 0)
		{
			// the model keeps the last pose sent (the task sets none): the track stays until the node goes
			return;
		}
		PoseTrack& track = g_SeEntity_Poses[node];
		const size_t matrixBytes = joints * 16 * sizeof(float);
		const size_t floatBytes = floatCount * sizeof(float);
		if (track.m_pMemory == 0 || track.m_joints != joints || track.m_floats != floatCount)
		{
			SeEntity_BuryPose(track.m_pMemory);
			track.m_joints = joints;
			track.m_floats = floatCount;
			track.m_pMemory = static_cast<float*>(_aligned_malloc(5 * (matrixBytes + floatBytes) + joints * 4 * sizeof(float), 16));
			memcpy(track.Matrices(0), bones, matrixBytes);
			memcpy(track.Matrices(1), bones, matrixBytes);
			memcpy(track.Floats(0), floats, floatBytes);
			memcpy(track.Floats(1), floats, floatBytes);
			for (unsigned int j = 0; j < joints; ++j)
			{
				float* const turn = track.Turns() + j * 4;
				turn[0] = turn[1] = turn[2] = 0.0f;
				turn[3] = 1.0f;
			}
			track.m_tick = SeTickRate::g_simTick;
			track.m_span = 1;
			track.m_slot = 0;
			track.m_newest = 1;
			track.m_jumps = 0;
			track.m_done = 1;
			track.m_send = 1;  // shown as it is
			return;
		}
		if (memcmp(track.Matrices(track.m_newest), bones, matrixBytes) == 0 && memcmp(track.Floats(track.m_newest), floats, floatBytes) == 0)
		{
			return;
		}
		track.m_newest ^= 1;
		memcpy(track.Matrices(track.m_newest), bones, matrixBytes);
		memcpy(track.Floats(track.m_newest), floats, floatBytes);
		track.m_jumps = 1;
		const unsigned int perBase = SeTickRate::TicksPerBaseTick();
		const unsigned int span = SeTickRate::g_simTick - track.m_tick;
		track.m_span = span < 1 ? 1 : (span > perBase ? perBase : span);
		track.m_tick = SeTickRate::g_simTick;
		track.m_done = 0;
		track.m_send = 0;
	}

	// The joints that jumped between the two ticks' poses the display frame blends, once for each new pose: such a
	// joint is blended from the new pose to itself.
	void SeEntity_SettleJumps(PoseTrack& track)
	{
		if (track.m_jumps == 0)
		{
			return;
		}
		track.m_jumps = 0;
		float* const from = track.Matrices(track.m_newest ^ 1);
		const float* const to = track.Matrices(track.m_newest);
		for (unsigned int j = 0; j < track.m_joints; ++j)
		{
			if (SeEntity_JointJumped(track.Turns() + j * 4, from + j * 16, to + j * 16) != 0)
			{
				memcpy(from + j * 16, to + j * 16, 16 * sizeof(float));
			}
		}
	}

	void SeEntity_Lerp(float* out, const float* from, const float* to, unsigned int count, float f)
	{
		const __m128 weight = _mm_set1_ps(f);
		for (unsigned int i = 0; i < count; i += 4)
		{
			const __m128 a = SlSimdMath::LoadFloats(from + i);
			SlSimdMath::StoreFloats(out + i, _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(SlSimdMath::LoadFloats(to + i), a), weight)));
		}
	}

	// every pose still blending: the pose at the frame's time, one pose update behind the newest
	void SeEntity_SendPoses(unsigned int tick, float alpha)
	{
		const SeInterpolation::TableGuard guard;
		LARGE_INTEGER start;
		QueryPerformanceCounter(&start);
		++g_SeEntity_PoseFrame;
		size_t kept = 0;
		for (size_t i = 0; i < g_SeEntity_PoseGraves.size(); ++i)
		{
			if (g_SeEntity_PoseFrame - g_SeEntity_PoseGraves[i].m_frame > 8)
			{
				_aligned_free(g_SeEntity_PoseGraves[i].m_pMemory);
			}
			else
			{
				g_SeEntity_PoseGraves[kept++] = g_SeEntity_PoseGraves[i];
			}
		}
		g_SeEntity_PoseGraves.resize(kept);
		for (std::unordered_map<SeInstanceEntityNode*, PoseTrack>::iterator it = g_SeEntity_Poses.begin(); it != g_SeEntity_Poses.end(); ++it)
		{
			PoseTrack& track = it->second;
			if (track.m_send != 0)
			{
				// the current pose as it is, from a display buffer
				track.m_send = 0;
				track.m_slot = (track.m_slot + 1) % 3;
				float* const matrices = track.Matrices(2 + track.m_slot);
				float* const floats = track.Floats(2 + track.m_slot);
				memcpy(matrices, track.Matrices(track.m_newest), track.m_joints * 16 * sizeof(float));
				memcpy(floats, track.Floats(track.m_newest), track.m_floats * sizeof(float));
				PosePayload* const payload = SeQueueMemberRenderCommand<SeInstanceEntityNode, PosePayload>(it->first, &SeInstanceEntityNode::OnUpdatePoseTask);
				payload->m_pBoneMatrices = track.m_joints != 0 ? reinterpret_cast<SlSimdMath::SlMatrix4*>(matrices) : 0;
				payload->m_pUserFloats = track.m_floats != 0 ? floats : 0;
				RenderCommand_Submit(payload);
				++SeTickRate::g_statBlendSends;
				continue;
			}
			if (track.m_done != 0)
			{
				continue;
			}
			SeEntity_SettleJumps(track);
			float f = (static_cast<float>(static_cast<int>(tick - track.m_tick)) + alpha) / static_cast<float>(track.m_span);
			f = f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
			track.m_slot = (track.m_slot + 1) % 3;
			float* const matrices = track.Matrices(2 + track.m_slot);
			float* const floats = track.Floats(2 + track.m_slot);
			// the pose at the frame's time, from the animator's streams; else the two ticks' poses blended
			const float* sampledBones = 0;
			const float* sampledFloats = 0;
			int settled = 0;
			int sampled = 0;
			const SePtr<SeNodeBase> held(it->first->m_pAnimator);
			if (held.Get() != 0)
			{
				SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
				const SlSkeletonPose* const live = animator->m_pAnim;
				if (live != 0 && live->m_jointCount == track.m_joints && ((live->m_floatCount + 3) & ~3u) == track.m_floats
					&& SeAnimationSample::Evaluate(animator, tick, alpha, &sampledBones, &sampledFloats, &settled) != 0)
				{
					memcpy(matrices, sampledBones, track.m_joints * 16 * sizeof(float));
					if (track.m_floats != 0)
					{
						memset(floats, 0, track.m_floats * sizeof(float));
						memcpy(floats, sampledFloats, live->m_floatCount * sizeof(float));
					}
					sampled = 1;
				}
			}
			if (sampled == 0)
			{
				SeAnimationSample::BlendMatrices(matrices, track.Matrices(track.m_newest ^ 1), track.Matrices(track.m_newest), track.m_joints, f);
				SeEntity_Lerp(floats, track.Floats(track.m_newest ^ 1), track.Floats(track.m_newest), track.m_floats, f);
				++SeTickRate::g_statPoseBlends;
			}
			PosePayload* const payload = SeQueueMemberRenderCommand<SeInstanceEntityNode, PosePayload>(it->first, &SeInstanceEntityNode::OnUpdatePoseTask);
			payload->m_pBoneMatrices = track.m_joints != 0 ? reinterpret_cast<SlSimdMath::SlMatrix4*>(matrices) : 0;
			payload->m_pUserFloats = track.m_floats != 0 ? floats : 0;
			RenderCommand_Submit(payload);
			++SeTickRate::g_statBlendSends;
			if (sampled != 0 ? settled != 0 : f >= 1.0f)
			{
				track.m_done = 1;
			}
		}
		LARGE_INTEGER end;
		LARGE_INTEGER frequency;
		QueryPerformanceCounter(&end);
		QueryPerformanceFrequency(&frequency);
		SeTickRate::g_statPoseSeconds += static_cast<double>(end.QuadPart - start.QuadPart) / static_cast<double>(frequency.QuadPart);
	}
}

// render thread: the blended pose (SeEntity_SendPoses), as OnUpdateWorldMatrixTask sets a tick's
void SeInstanceEntityNode::OnUpdatePoseTask(SlRenderContext& context, void* data)
{
	SlSceneModel* const scene = m_pSceneEntity.Get();
	if (scene == 0 || GetDefinitionPtr() == 0)
	{
		return;
	}
	const PosePayload* const payload = static_cast<const PosePayload*>(data);
	SlResPtr<SlModel> model = m_pSceneEntity->GetModel();
	if (model.Get() == 0)
	{
		return;
	}
	model->SetPose(context, payload->m_pBoneMatrices, payload->m_pUserFloats);
	scene->m_boundingSphere = model->m_centre;
	scene->UpdateCullSphere();
}

// the world matrix sent to the render thread (OnUpdateWorldMatrixTask) with the animator's current
// bone matrices and user floats
// (not in the original: under the tick loop only the records are made here, and each display frame sends what they
// give at its own time (InterpolateRenderFrame); the game reads m_world and the animator's pose, as it did)
void SeInstanceEntityNode::OnUpdatedWorldMatrix()
{
	SlSimdMath::SlMatrix4* bones = 0;
	float* floats = 0;
	SePtr<SeNodeBase> held(m_pAnimator);
	if (held.Get() != 0)
	{
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
		if (!animator->m_animCompletion.IsDone())
		{
			SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
		}
		SlSkeletonPose* pose = animator->m_pAnim;
		if (pose != 0)
		{
			if (pose->m_dirtyCount != 0)
			{
				pose->EvaluateMatrices();
			}
			bones = pose->m_pWorlds[pose->m_current];
		}
		if (!animator->m_animCompletion.IsDone())
		{
			SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
		}
		pose = animator->m_pAnim;
		floats = pose != 0 ? pose->m_pWorldFloats[pose->m_current] : 0;
		SeEntity_RecordPose(this, pose, bones, floats);
		SeAnimationSample::RecordOverrides(animator);
	}
	if (SeTickRate::g_tickLoop == 0)
	{
		SeEntityWorldMatrixPayload* const payload = SeQueueMemberRenderCommand<SeInstanceEntityNode, SeEntityWorldMatrixPayload>(this, &SeInstanceEntityNode::OnUpdateWorldMatrixTask);
		SlSimdMath::CopyMatrix(payload->m_world, m_world);
		payload->m_pBoneMatrices = bones;
		payload->m_pUserFloats = floats;
		RenderCommand_Submit(payload);
	}
	g_SeEntity_Interpolation.Record(this, &m_world.row[0].X(), SeTickRate::g_simTick, SeTickRate::g_tickLoop);
}

// the blended world of one entity for this display frame: the same render task as a tick's, without a pose
void SeEntity_SendInterpolatedWorld(void* key, const float* world, void*)
{
	SeInstanceEntityNode* const node = static_cast<SeInstanceEntityNode*>(key);
	SeEntityWorldMatrixPayload* const payload = SeQueueMemberRenderCommand<SeInstanceEntityNode, SeEntityWorldMatrixPayload>(node, &SeInstanceEntityNode::OnUpdateWorldMatrixTask);
	memcpy(&payload->m_world.row[0].X(), world, 16 * sizeof(float));
	payload->m_pBoneMatrices = 0;
	payload->m_pUserFloats = 0;
	RenderCommand_Submit(payload);
	++SeTickRate::g_statBlendSends;
}

// SeParticleSystem.cpp, SeParticleReference.cpp
int SeParticleSystem_SendFrameWorld(SeGraphNode* node, const float* world);
int SeParticleReference_SendFrameWorld(SeGraphNode* node, const float* world);

namespace
{
	// the nodes FollowJointAtFrameTime was given (references held), and whether the last frame sent was the newest
	// tick's (nothing more to send until the joint moves again)
	struct JointFollower
	{
		SePtr<SeGraphNode> m_pNode;
		int m_settledSent;
	};
	std::vector<JointFollower> g_SeEntity_Followers;

	// out = a * b (16 floats, row-major, row vectors: a's transform then b's)
	void SeEntity_Multiply(float* out, const float* a, const float* b)
	{
		float r[16];
		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 4; ++j)
			{
				r[i * 4 + j] = a[i * 4 + 0] * b[0 * 4 + j] + a[i * 4 + 1] * b[1 * 4 + j] + a[i * 4 + 2] * b[2 * 4 + j] + a[i * 4 + 3] * b[3 * 4 + j];
			}
		}
		memcpy(out, r, sizeof(r));
	}

	// out = the inverse of an affine m (upper 3x3 any invertible shape, last column 0 0 0 1); false if singular
	bool SeEntity_InverseAffine(float* out, const float* m)
	{
		const float c00 = m[5] * m[10] - m[6] * m[9], c01 = m[6] * m[8] - m[4] * m[10], c02 = m[4] * m[9] - m[5] * m[8];
		const float det = m[0] * c00 + m[1] * c01 + m[2] * c02;
		if (!(fabsf(det) > 1e-20f))
		{
			return false;
		}
		const float inv = 1.0f / det;
		float r[16];
		r[0] = c00 * inv; r[1] = (m[2] * m[9] - m[1] * m[10]) * inv; r[2] = (m[1] * m[6] - m[2] * m[5]) * inv; r[3] = 0.0f;
		r[4] = c01 * inv; r[5] = (m[0] * m[10] - m[2] * m[8]) * inv; r[6] = (m[2] * m[4] - m[0] * m[6]) * inv; r[7] = 0.0f;
		r[8] = c02 * inv; r[9] = (m[1] * m[8] - m[0] * m[9]) * inv; r[10] = (m[0] * m[5] - m[1] * m[4]) * inv; r[11] = 0.0f;
		for (int j = 0; j < 3; ++j)
		{
			r[12 + j] = -(m[12] * r[0 * 4 + j] + m[13] * r[1 * 4 + j] + m[14] * r[2 * 4 + j]);
		}
		r[15] = 1.0f;
		memcpy(out, r, sizeof(r));
		return true;
	}

	// every entity, particle system and particle reference under node (not node itself) sent its tick world moved
	// by change
	void SeEntity_SendFollowing(SeGraphNode* node, const float* change)
	{
		for (SeGraphNode* child = node->m_pFirstChild.Get(); child != 0; child = child->m_pNextSibling.Get())
		{
			if (child->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
			{
				float world[16];
				SeEntity_Multiply(world, &static_cast<SeInstanceTransformNode*>(child)->m_world.row[0].X(), change);
				if (child->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
				{
					SeEntity_SendInterpolatedWorld(child, world, 0);
				}
				else if (SeParticleSystem_SendFrameWorld(child, world) == 0)
				{
					SeParticleReference_SendFrameWorld(child, world);
				}
			}
			SeEntity_SendFollowing(child, change);
		}
	}

}

// each follower's joint at the frame's time, against where the tick put it: the nodes under it moved by the
// difference (after the blends, so these are the ones drawn). Nothing when the animator's streams cannot be
// sampled (the tick started or stopped one): the tick's matrices stand.
void SeInstanceEntityNode::SendJointFollowers(unsigned int tick, float alpha)
{
	for (size_t i = 0; i < g_SeEntity_Followers.size(); ++i)
	{
		JointFollower& follower = g_SeEntity_Followers[i];
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(follower.m_pNode.Get());
		const int joint = static_cast<int>(node->m_flags << 21) >> 22;
		const SePtr<SeNodeBase> held(node->m_pAnimator);
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
		if (animator == 0 || (node->m_flags & 1) == 0 || joint < 0 || joint >= static_cast<int>(animator->m_jointCount)
			|| animator->m_pAnim == 0)
		{
			continue;
		}
		if (!animator->m_animCompletion.IsDone())
		{
			SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
		}
		// (the joints the game set, which the sample needs: none on a navigator, so recorded once)
		SeAnimationSample::RecordOverrides(animator);
		const float* bones = 0;
		const float* floats = 0;
		int settled = 0;
		if (SeAnimationSample::Evaluate(animator, tick, alpha, &bones, &floats, &settled) == 0)
		{
			follower.m_settledSent = 0;
			continue;
		}
		if (settled != 0 && follower.m_settledSent != 0)
		{
			continue;
		}
		float frameWorld[16];
		SeEntity_Multiply(frameWorld, &node->m_local.row[0].X(), bones + joint * 16);
		SeEntity_Multiply(frameWorld, frameWorld, &animator->m_world.row[0].X());
		float change[16];
		if (!SeEntity_InverseAffine(change, &node->m_world.row[0].X()))
		{
			continue;
		}
		SeEntity_Multiply(change, change, frameWorld);
		SeEntity_SendFollowing(node, change);
		follower.m_settledSent = settled;
	}
}

void SeInstanceEntityNode::FollowJointAtFrameTime(SeGraphNode* node, bool follow)
{
	for (size_t i = 0; i < g_SeEntity_Followers.size(); ++i)
	{
		if (g_SeEntity_Followers[i].m_pNode.Get() == node)
		{
			if (!follow)
			{
				// the tick's matrices back in the renderer (it may have a frame's, a little behind them)
				static const float s_identity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
				SeEntity_SendFollowing(node, s_identity);
				g_SeEntity_Followers.erase(g_SeEntity_Followers.begin() + i);
			}
			return;
		}
	}
	if (follow && node != 0 && node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		JointFollower follower;
		follower.m_pNode = SePtr<SeGraphNode>(node);
		follower.m_settledSent = 0;
		g_SeEntity_Followers.push_back(follower);
	}
}

void SeInstanceEntityNode::InterpolateRenderFrame(unsigned int tick, float alpha)
{
	g_SeEntity_Interpolation.Emit(tick, alpha, &SeEntity_SendInterpolatedWorld, 0);
	SeEntity_SendPoses(tick, alpha);
	SeTickRate::g_statTrackedNodes = g_SeEntity_Interpolation.Count();
}

namespace
{
	SeInterpolation::Set g_SeEntity_DrawnNodes;  // TrackDrawn's (never emitted)
}

void SeInstanceEntityNode::TrackDrawn(SeNodeBase* node, const SlSimdMath::SlMatrix4& world)
{
	g_SeEntity_DrawnNodes.Record(node, &world.row[0].X(), SeTickRate::g_simTick);
}

void SeInstanceEntityNode::ForgetDrawn(SeNodeBase* node)
{
	g_SeEntity_DrawnNodes.Remove(node);
}

SlSimdMath::SlVector4 SeInstanceEntityNode::DrawnPoint(SeNodeBase* node, const SlSimdMath::SlVector4& point)
{
	if (node == 0)
	{
		return point;
	}
	float drawn[16];
	float newest[16];
	float change[16];
	const bool entity = node->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0;
	const SeInterpolation::Set& nodes = entity ? g_SeEntity_Interpolation : g_SeEntity_DrawnNodes;
	const void* const key = entity ? static_cast<const void*>(static_cast<SeInstanceEntityNode*>(node)) : node;
	if (!nodes.WorldAt(key, SeTickRate::g_frameTick, SeTickRate::g_frameAlpha, drawn, newest) || !SeEntity_InverseAffine(change, newest))
	{
		++SeTickRate::g_statHudPoints[1];
		return point;
	}
	++SeTickRate::g_statHudPoints[0];
	SeEntity_Multiply(change, change, drawn);
	return SlSimdMath::SlVector4(
		point.X() * change[0] + point.Y() * change[4] + point.Z() * change[8] + change[12],
		point.X() * change[1] + point.Y() * change[5] + point.Z() * change[9] + change[13],
		point.X() * change[2] + point.Y() * change[6] + point.Z() * change[10] + change[14], point.W());
}

void SeInstanceEntityNode::ForgetInterpolation(SeInstanceEntityNode* node)
{
	const SeInterpolation::TableGuard guard;
	g_SeEntity_Interpolation.Remove(node);
	SeEntity_ForgetPose(node);
	g_SeEntity_Colours[0].erase(node);
	g_SeEntity_Colours[1].erase(node);
}

void SeInstanceEntityNode::InterpolateColours(float offset)
{
	const SeInterpolation::TableGuard guard;
	// the time past the tick (not before it, at most two ticks on)
	const float time = offset < 0.0f ? 0.0f : (offset > SeTickRate::kMaxFrameOffset ? SeTickRate::kMaxFrameOffset : offset);
	for (unsigned int add = 0; add < 2; ++add)
	{
		std::unordered_map<SeInstanceEntityNode*, ColourTrack>& colours = g_SeEntity_Colours[add];
		for (std::unordered_map<SeInstanceEntityNode*, ColourTrack>::iterator it = colours.begin(); it != colours.end(); )
		{
			ColourTrack& track = it->second;
			ColourChange change;
			change.add = add;
			change.mask = track.m_mask;
			if (track.m_tick != SeTickRate::g_slowUpdates)
			{
				// the fade was not carried on: drawn as the update left it
				if (track.m_moved != 0)
				{
					for (int c = 0; c < 4; ++c)
					{
						change.colour[c] = track.m_colour[c];
					}
					SlRenderer::AddRenderTask(it->first, &SeInstanceEntityNode::OnSetColourTask, &change, sizeof(change));
				}
				it = colours.erase(it);
				continue;
			}
			bool moved = false;
			for (int c = 0; c < 4; ++c)
			{
				const float from = track.m_colour[c];
				const float to = track.m_target[c];
				const float step = track.m_rate[c] * time;
				change.colour[c] = from < to ? (from + step < to ? from + step : to) : (from - step > to ? from - step : to);
				moved = moved || change.colour[c] != from;
			}
			// (the tick's own task sent the colour itself)
			if (moved || track.m_moved != 0)
			{
				SlRenderer::AddRenderTask(it->first, &SeInstanceEntityNode::OnSetColourTask, &change, sizeof(change));
				++SeTickRate::g_statColourBlends;
			}
			track.m_moved = moved ? 1 : 0;
			++it;
		}
	}
}

SeInstanceEntityNode::ColourMotion::ColourMotion(const float* target, const float* rate)
	: m_target(target), m_rate(rate), m_outer(g_SeEntity_ColourMotion)
{
	g_SeEntity_ColourMotion = this;
}

SeInstanceEntityNode::ColourMotion::~ColourMotion()
{
	g_SeEntity_ColourMotion = m_outer;
}

// any graph node: a no-op unless it is an entity that moved, or a TrackDrawn node (SeWindowManager_SnapTree)
void SeEntity_SnapInterpolationKey(void* key)
{
	g_SeEntity_DrawnNodes.Snap(key, SeTickRate::g_simTick);
	SeTickRate::g_statSnapNodes += g_SeEntity_Interpolation.Snap(key, SeTickRate::g_simTick);
}

// render thread: an entity in the scene (graph flag 0x2) has its model's pose reset to the bind
// pose, its scene object taken out of the scene manager and its model dropped
void SeInstanceEntityNode::OnRemoveFromSceneManagerTask(SlRenderContext& context, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		return;
	}
	if (m_pSceneEntity->GetModel().Get() != 0)
	{
		m_pSceneEntity->GetModel()->SetPose(context, 0, 0);
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_pSceneEntity));
	m_graphFlags &= ~SeInstanceNode::kGraphFlag_InScene;
	m_pSceneEntity->SetModel(SlResPtr<SlModel>());
	m_drawMask &= ~(kOwnModel_Instance | kOwnModel_Materials);
}

// render thread: a colour change (see SetColour) applied to the entity's materials. The entity
// first gets a model (draw mask bit 13) and materials (bit 14) of its own; then each of its
// materials takes the definition model's colours: a change with no mask sets the multiply (or,
// when adding, the add) colour; otherwise the model's multiply colour is multiplied, or its add
// colour added to. A material that becomes see-through (alpha under 0.99) blends; an opaque one
// takes the model's render state again. The node remembers whether it is see-through (entity
// flag 0x1).
void SeInstanceEntityNode::OnSetColourTask(SlRenderContext& context, void* data)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	SlModel* const model = m_pDefinition != 0 ? static_cast<SeDefinitionEntityNode*>(m_pDefinition.Get())->m_model.Get() : 0;
	if (model == 0)
	{
		return;
	}
	const ColourChange* const change = static_cast<const ColourChange*>(data);
	if ((m_drawMask & (kOwnModel_Instance | kOwnModel_Materials)) != 0x6000)
	{
		if ((m_drawMask & kOwnModel_Instance) == 0)
		{
			SlResPtr<SlModel> old = m_pSceneEntity->GetModel();
			m_drawMask |= kOwnModel_Instance;
			SlResPtr<SlModel> unique;
			unique = SlModel::Create();
			unique->Instance(context, old, 0);
			m_pSceneEntity->SetModel(unique);
		}
		if ((m_drawMask & kOwnModel_Materials) == 0)
		{
			SlResPtr<SlModel> unique = m_pSceneEntity->GetModel();
			m_drawMask |= kOwnModel_Materials;
			unique->InstanceMaterials(context);
		}
	}
	SlModel* const instance = m_pSceneEntity->GetModel().Get();
	if (instance == 0 || model->m_materialCount != instance->m_materialCount)
	{
		return;
	}
	for (unsigned int i = 0; i < model->m_materialCount; ++i)
	{
		SlMaterial2* const source = model->GetMaterial(context, i).Get();
		SlMaterial2* const target = instance->GetMaterial(context, i).Get();
		if (source == target)
		{
			continue;
		}
		float* from = 0;
		SlConstantBuffer* const sourceBuffer = source->m_pConstantBuffers[2];
		if (sourceBuffer != 0)
		{
			from = sourceBuffer->Lock(context);
		}
		if (from != 0)
		{
			float* to = 0;
			SlConstantBuffer* const targetBuffer = target->m_pConstantBuffers[2];
			if (targetBuffer != 0)
			{
				to = targetBuffer->Lock(context);
			}
			if (to != 0)
			{
				if (change->mask != 0)
				{
					if (change->add == 0)
					{
						for (int c = 0; c < 4; ++c)
						{
							to[c] = from[c] * change->colour[c];
						}
					}
					else
					{
						for (int c = 0; c < 4; ++c)
						{
							to[4 + c] = from[4 + c] + change->colour[c];
						}
					}
				}
				else if (change->add == 0)
				{
					for (int c = 0; c < 4; ++c)
					{
						to[c] = change->colour[c];
					}
				}
				else
				{
					for (int c = 0; c < 4; ++c)
					{
						to[4 + c] = change->colour[c];
					}
				}
				SlRenderState* const state = target->m_stateCount != 0 ? target->m_pStates : 0;
				if (to[3] < 0.99f)
				{
					state->m_masks[0] |= SlRenderStateMask0_BlendEnable;
					state->m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
					state->m_bits2.m_blendEnable = 0;
					state->SetSrcBlend(4, 0);
					if (state->m_bits.m_destBlend == 0)
					{
						state->SetDestBlend(5, 0);
					}
				}
				else
				{
					*state = *(source->m_stateCount != 0 ? source->m_pStates : 0);
				}
				if (targetBuffer != 0)
				{
					targetBuffer->Unlock();
				}
			}
			if (sourceBuffer != 0)
			{
				sourceBuffer->Unlock();
			}
		}
	}
	const bool seeThrough = change->colour[3] < 0.99f;
	m_entityFlags.m_forceForwardRender = seeThrough;
}

// The entity's scene object, as a counted reference.
SlSceneRef<SlSceneObject> SeInstanceEntityNode::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject>(m_pSceneEntity.Get());
}

// a new scene object for an entity (16-aligned from the scene allocator), referenced
SlSceneRef<SeSceneModel> SeSceneModel::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SeSceneModel), 16);
	return SlSceneRef<SeSceneModel>(new (memory) SeSceneModel);
}

// the scene object made with its default draw settings, and the instance flags (bits 13, 14)
// cleared
int SeInstanceEntityNode::OnCreateObjects()
{
	m_pSceneEntity = SeSceneModel::Create();
	m_pSceneEntity->SetLayerMask(0);
	m_pSceneEntity->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_pSceneEntity->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	SlSceneEntity* const scene = m_pSceneEntity.Get();
	scene->SetRenderMask(SlSceneLayer_Lights);
	m_drawMask &= ~(kOwnModel_Instance | kOwnModel_Materials);
	return 1;
}

void SeInstanceEntityNode::OnRemovedFromGraph()
{
	if (SeTickRate::g_keepHistory == 0)
	{
		ForgetInterpolation(this);
	}
	else
	{
		// (a kept pose track drew the pose the tick sent on every display frame after; a new one samples again)
		SeEntity_ForgetPose(this);
	}
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnRemoveFromSceneManagerTask, 0, 0);
}

// render thread: the entity's scene object set up from what OnAddedToGraph sent. Without a model
// yet it gets one: the model itself when there is no animator or its bounds follow no bone, else
// an instance of its own (draw mask bit 13); the bounds centre comes from it. With a model, the
// pass flags follow it and the setup (bit 0: no culling, bit 1: shadows) and the scene masks are
// set; an entity with flag 0x4 is drawn without fading. An object not yet in the scene (graph flag
// 0x2) takes the world matrix and is added; the animator's cell is copied.
void SeInstanceEntityNode::OnAddToSceneManagerTask(SlRenderContext& context, void* data)
{
	const SeEntitySceneSetup* const setup = static_cast<const SeEntitySceneSetup*>(data);
	if (m_pSceneEntity->GetModel().Get() == 0 && setup->m_pModel != 0)
	{
		SlResPtr<SlModel> instance;
		const SlModelResource* const resource = setup->m_pModel->m_pResource.Get();
		if (setup->m_pAnimator != 0 && (resource == 0 || resource->m_centreBone != -1))
		{
			m_drawMask |= kOwnModel_Instance;
			instance = SlModel::Create();
			instance->Instance(context, SlResPtr<SlModel>(setup->m_pModel), 0);
		}
		else
		{
			instance = SlResPtr<SlModel>(setup->m_pModel);
		}
		m_pSceneEntity->SetModel(instance);
		m_pSceneEntity->m_boundingSphere = instance->m_centre;
		m_pSceneEntity->UpdateCullSphere();
	}
	if (m_pSceneEntity->GetModel().Get() != 0)
	{
		SlSceneModel* const scene = m_pSceneEntity.Get();
		unsigned int passFlags = scene->GetModel()->m_pResource->m_passFlags & ~SlScenePass_ForceForward;
		if ((setup->m_entityFlags & SeEntitySceneSetup::kSetup_ForceForward) != 0)
		{
			passFlags = (passFlags & 0xFFFFFFFC) | SlScenePass_ForceForward;
		}
		scene->m_passFlags = passFlags;
		unsigned int mask = setup->m_drawMask & scene->m_drawFlags & ~SlSceneLayer_ShadowCaster;
		if ((setup->m_entityFlags & SeEntitySceneSetup::kSetup_CastShadows) != 0)
		{
			mask |= SlSceneLayer_ShadowCaster;
		}
		scene->m_sortLayer = setup->m_sortLayer;
		scene->SetDrawFlags(mask);
		if (scene->m_layerMask != 0)
		{
			scene->SetLayerMask(mask);
		}
		if (m_entityFlags.m_isHidden)
		{
			scene->SetRenderMask(0);
		}
	}
	if (m_pSceneEntity->GetModel().Get() != 0 && (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		SlSimdMath::SlMat(setup->m_world).Store(m_pSceneEntity->m_matrix);
		m_pSceneEntity->UpdateCullSphere();
		SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(m_pSceneEntity));
		m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
	}
	if (setup->m_pAnimator != 0)
	{
		m_pSceneEntity->m_cell = static_cast<const SeInstanceAnimatorNode*>(setup->m_pAnimator)->m_cell;
	}
}

// a shown entity joining the graph: the scene object is set up on the render thread with the
// definition's model
void SeInstanceEntityNode::OnAddedToGraph()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	SeGraphNode::OnAddedToGraph();
	SeEntitySceneSetup* const setup = static_cast<SeEntitySceneSetup*>(SlRenderer::AllocRenderTask(this,
		&SeInstanceEntityNode::OnAddToSceneManagerTask, sizeof(SeEntitySceneSetup)));
	const SeDefinitionNode* const definition = m_pDefinition;
	SlModel* const model = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && definition != 0 ? static_cast<const SeDefinitionEntityNode*>(definition)->m_model.Get() : 0;
	setup->m_pModel = model;
	SlSimdMath::CopyMatrix(setup->m_world, m_world);
	setup->m_pAnimator = m_pAnimator;
	setup->m_entityFlags = m_entityFlags.m_SeInstanceEntityNodeFlagsStorage;
	setup->m_sortLayer = m_sortLayer;
	setup->m_drawMask = m_drawMask;
	RenderCommand_Submit(setup);
}

// render thread: a new animator for an entity in the scene; its model is dropped (and the instance
// flags, draw mask bits 13 and 14, cleared) and the entity is set up again from the setup
void SeInstanceEntityNode::OnAddToSceneManagerTaskNullModel(SlRenderContext& context, void* data)
{
	m_pSceneEntity->SetModel(SlResPtr<SlModel>());
	m_drawMask &= ~(kOwnModel_Instance | kOwnModel_Materials);
	OnAddToSceneManagerTask(context, data);
}

// the animator set; a first animator on a shown entity whose model can be animated (no resource,
// or one whose bounds follow a bone) is attached on the render thread
int SeInstanceEntityNode::SetAnimatorPtr(SeGraphNode* animator)
{
	SeGraphNode* const old = m_pAnimator;
	if (old != animator)
	{
		m_pAnimator = animator;
	}
	if (animator == 0 || old != 0 || (m_drawMask & kOwnModel_Instance) != 0 || (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return 0;
	}
	const SeDefinitionNode* const definition = m_pDefinition;
	SlModel* const model = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && definition != 0 ? static_cast<const SeDefinitionEntityNode*>(definition)->m_model.Get() : 0;
	if (model == 0)
	{
		return 0;
	}
	const SlModelResource* const resource = model->m_pResource.Get();
	if (resource != 0 && resource->m_centreBone == -1)
	{
		return 0;
	}
	SeEntitySceneSetup* const setup = static_cast<SeEntitySceneSetup*>(SlRenderer::AllocRenderTask(this,
		&SeInstanceEntityNode::OnAddToSceneManagerTaskNullModel, sizeof(SeEntitySceneSetup)));
	setup->m_pModel = model;
	SlSimdMath::CopyMatrix(setup->m_world, m_world);
	setup->m_pAnimator = m_pAnimator;
	setup->m_entityFlags = m_entityFlags.m_SeInstanceEntityNodeFlagsStorage;
	setup->m_sortLayer = m_sortLayer;
	setup->m_drawMask = m_drawMask;
	RenderCommand_Submit(setup);
	return 0;
}

// a colour change queued for the entity, then for the entities below it
void SeInstanceEntityNode::SetColourMul(const SlColourfRGBA& colour, unsigned int mask, int recurse)
{
	ColourChange change;
	change.colour[0] = colour[0];
	change.colour[1] = colour[1];
	change.colour[2] = colour[2];
	change.colour[3] = colour[3];
	change.add = 0;
	change.mask = mask;
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnSetColourTask, &change, sizeof(change));
	SeEntity_TrackColour(this, change.colour, mask, 0);  // not in the original
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourMul(colour, mask, 1);
	}
}

// a colour change from any node: on it when it is an entity, else on the entities below it
void SeInstanceEntityNode::SetColourMul(SePtr<SeGraphNode>& node, const SlColourfRGBA& colour, unsigned int mask, unsigned int recurse)
{
	SeGraphNode* const start = node.Get();
	if (start->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
	{
		static_cast<SeInstanceEntityNode*>(node.Get())->SetColourMul(colour, mask, recurse);
		return;
	}
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	start->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourMul(colour, mask, 1);
	}
}

// render thread: a multiply colour change applied to each entity of an array at once
void SeInstanceEntityNode::SetColourMul(SlRenderContext& context, const Se_TPointerArray<SeGraphNode>& nodes, const SlColourfRGBA& colour, unsigned int mask)
{
	ColourChange change;
	change.colour[0] = colour[0];
	change.colour[1] = colour[1];
	change.colour[2] = colour[2];
	change.colour[3] = colour[3];
	change.add = 0;
	change.mask = mask;
	for (unsigned int i = 0; i < nodes.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(nodes[i])->OnSetColourTask(context, &change);
	}
}

// a colour change queued for the entity, then for the entities below it
void SeInstanceEntityNode::SetColourAdd(const SlColourfRGBA& colour, unsigned int mask, int recurse)
{
	ColourChange change;
	change.colour[0] = colour[0];
	change.colour[1] = colour[1];
	change.colour[2] = colour[2];
	change.colour[3] = colour[3];
	change.add = 1;
	change.mask = mask;
	SlRenderer::AddRenderTask(this, &SeInstanceEntityNode::OnSetColourTask, &change, sizeof(change));
	SeEntity_TrackColour(this, change.colour, mask, 1);  // not in the original
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourAdd(colour, mask, 1);
	}
}

// a colour change from any node: on it when it is an entity, else on the entities below it
void SeInstanceEntityNode::SetColourAdd(SePtr<SeGraphNode>& node, const SlColourfRGBA& colour, unsigned int mask, unsigned int recurse)
{
	SeGraphNode* const start = node.Get();
	if (start->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
	{
		static_cast<SeInstanceEntityNode*>(node.Get())->SetColourAdd(colour, mask, recurse);
		return;
	}
	if (recurse == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> array;
	SeGraphNodeFindVisitor visitor = { &array };
	start->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < array.GetSize(); ++i)
	{
		static_cast<SeInstanceEntityNode*>(array[i])->SetColourAdd(colour, mask, 1);
	}
}

// 0x0069E110 folded on PC with ASNDefinitionScreenFadeNode::OnDelete
void SeDefinitionEntityNode::OnDelete()
{
	SeDefinitionNode::OnDelete();
}
