// The reference evaluator works the way the console's SPU code does. A blend tree (branches of
// two children each, leaves that name an animation and a time) becomes a command list in
// post-order; running it pushes a pose per leaf, evaluates the leaf's animation into it, and
// blends the top two poses per branch. Commands run in a three-stage pipeline: one command's
// animation data is copied into a staging buffer while the previous command finds its keyframe
// block and the one before that is executed. Poses live in a ring in the work buffer (joints of
// 0x30 bytes: rotation, translation, scale; then the user floats).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SumoAnimSpu.h"
#include <malloc.h>
#include <string.h>

namespace
{
	const unsigned int kStagingBytes = 0x2100;
}

void SumoAnimPoseStackPush(SumoAnimSpuContext* context)
{
	if (context->top == context->poseCapacity - 1)
	{
		context->top = 0;
		++context->depth;
		return;
	}
	++context->depth;
	++context->top;
}

void SumoAnimPoseStackPop(SumoAnimSpuContext* context)
{
	if (context->top == 0)
	{
		context->top = context->poseCapacity;
	}
	--context->depth;
	--context->top;
}

// the pose `depth` below the top (the ring wraps); the result is its DMA tag
unsigned int SumoAnimPoseStackGetPose(SumoAnimSpuContext* context, SumoAnimPoseInfo* pose, unsigned int depth)
{
	const unsigned int index = context->top + (context->top < depth ? context->poseCapacity - depth : 0u - depth);
	char* const joints = context->poses + context->poseStride * index;
	pose->joints = joints;
	pose->floats = reinterpret_cast<float*>(joints + context->jointBytes);
	pose->extra = joints + context->jointBytes + context->floatBytes;
	return (index & 0xF) + 2;
}

// a branch's commands: its two children (branches recursively, leaves directly), then the blend
SumoAnimCommand* _SumoAnimRecursiveProcessBlendTree(SumoAnimCommand* cursor, SumoAnimCommand* end, unsigned int index,
	const SlAnimBlendBranch* branches, const SlAnimBlendLeaf* leaves)
{
	const SlAnimBlendBranch* const branch = &branches[index & ~::kSlAnimBlendChild_Branch];
	if (cursor >= end)
	{
		return cursor;
	}
	if ((branch->m_first & ::kSlAnimBlendChild_Branch) != 0)
	{
		cursor = _SumoAnimRecursiveProcessBlendTree(cursor, end, branch->m_first & ~::kSlAnimBlendChild_Branch, branches, leaves);
	}
	else if ((branch->m_first & ::kSlAnimBlendChild_Leaf) != 0)
	{
		const SlAnimBlendLeaf* const leaf = &leaves[branch->m_first & ~::kSlAnimBlendChild_Leaf];
		cursor->type = SumoAnimCommandType_PushEvaluate;
		cursor->leaf = leaf;
		++cursor;
		if ((leaf->m_flags & 1) != 0)
		{
			cursor->type = SumoAnimCommandType_Flag;
			++cursor;
		}
	}
	if (cursor >= end)
	{
		return cursor;
	}
	if ((branch->m_second & ::kSlAnimBlendChild_Branch) != 0)
	{
		cursor = _SumoAnimRecursiveProcessBlendTree(cursor, end, branch->m_second & ~::kSlAnimBlendChild_Branch, branches, leaves);
	}
	else if ((branch->m_second & ::kSlAnimBlendChild_Leaf) != 0)
	{
		const SlAnimBlendLeaf* const leaf = &leaves[branch->m_second & ~::kSlAnimBlendChild_Leaf];
		cursor->type = SumoAnimCommandType_PushEvaluate;
		cursor->leaf = leaf;
		++cursor;
		if ((leaf->m_flags & 1) != 0)
		{
			cursor->type = SumoAnimCommandType_Flag;
			++cursor;
		}
	}
	if (cursor >= end)
	{
		return cursor;
	}
	cursor->type = SumoAnimCommandType_Blend;
	cursor->branch = branch;
	++cursor;
	if ((branch->m_flags & 1) != 0)
	{
		cursor->type = SumoAnimCommandType_Flag;
		++cursor;
	}
	return cursor;
}

// The tree from its root (a branch, or a single leaf) as a command list on the stack (two
// commands per node at most, and the end), then run.
void SumoAnimProcessBlendTree(SumoAnimSpuContext* context, unsigned short root, const SlAnimBlendBranch* branches,
	unsigned int branchCount, const SlAnimBlendLeaf* leaves, unsigned int leafCount,
	const SlSkeletonData* skeleton)
{
	const unsigned int capacity = (leafCount + branchCount) * 2 + 2;
	SumoAnimCommand* const commands = static_cast<SumoAnimCommand*>(_alloca(capacity * sizeof(SumoAnimCommand)));
	SumoAnimCommand* const end = commands + capacity;
	SumoAnimCommand* cursor = commands;
	if ((root & ::kSlAnimBlendChild_Branch) != 0)
	{
		cursor = _SumoAnimRecursiveProcessBlendTree(cursor, end, root & 0x3FFF, branches, leaves);
	}
	else if ((root & ::kSlAnimBlendChild_Leaf) != 0)
	{
		const SlAnimBlendLeaf* const leaf = &leaves[root & 0x3FFF];
		cursor->type = SumoAnimCommandType_PushEvaluate;
		cursor->leaf = leaf;
		++cursor;
		if ((leaf->m_flags & 1) != 0)
		{
			cursor->type = SumoAnimCommandType_Flag;
			++cursor;
		}
	}
	if (cursor < end)
	{
		cursor->type = SumoAnimCommandType_End;
	}
	SumoAnimProcessCommandList(context, commands, skeleton);
}

// Two poses blended linearly: rotations slerped, translations and scales (w kept 1) and the
// user floats interpolated.
void _SumoAnimBlendLinear(SumoAnimPoseInfo& out, const SumoAnimPoseInfo& a, const SumoAnimPoseInfo& b, float weight,
	unsigned int joints, unsigned int floats)
{
	float* outJoint = reinterpret_cast<float*>(out.joints);
	const float* aJoint = reinterpret_cast<const float*>(a.joints);
	const float* bJoint = reinterpret_cast<const float*>(b.joints);
	const SlSimdMath::SlVector4 weights = SlSimdMath::SlVec(weight, weight, weight, weight);
	const SlSimdMath::SlVec blend(weights.X(), weights.Y(), weights.Z(), weights.W());
	const SlSimdMath::SlVec one = SlSimdMath::SlVec(SlSimdMath::cOne);
	for (unsigned int i = 0; i < joints; ++i)
	{
		SlerpQuaternion(outJoint, aJoint, bJoint, &weights.X());
		const SlSimdMath::SlVec translationA(aJoint + 4);
		const SlSimdMath::SlVec translationB(bJoint + 4);
		SlSimdMath::SetW((translationB - translationA) * blend + translationA, one).Store(outJoint + 4);
		const SlSimdMath::SlVec scaleA(aJoint + 8);
		const SlSimdMath::SlVec scaleB(bJoint + 8);
		SlSimdMath::SetW((scaleB - scaleA) * blend + scaleA, one).Store(outJoint + 8);
		outJoint += 12;
		aJoint += 12;
		bJoint += 12;
	}
	for (unsigned int i = 0; i < floats; ++i)
	{
		out.floats[i] = (b.floats[i] - a.floats[i]) * weight + a.floats[i];
	}
}

// the poses `a` and `b` below the top blended into the pose `out` below it (the relative blend
// operations, 1 to 6, do nothing here)
void SumoAnimBlendPose(SumoAnimSpuContext* context, unsigned int out, unsigned int a, unsigned int b, int operation,
	float weight, const SlSkeletonData* skeleton)
{
	SumoAnimPoseInfo outPose;
	SumoAnimPoseInfo aPose;
	SumoAnimPoseInfo bPose;
	SumoAnimPoseStackGetPose(context, &outPose, out);
	SumoAnimPoseStackGetPose(context, &aPose, a);
	SumoAnimPoseStackGetPose(context, &bPose, b);
	switch (operation)
	{
	case kSlAnimBlendOp_Relative1:
		break;
	case kSlAnimBlendOp_Relative1Swapped:
		break;
	case kSlAnimBlendOp_Relative2:
		break;
	case kSlAnimBlendOp_Relative2Swapped:
		break;
	case kSlAnimBlendOp_Relative3:
		break;
	case kSlAnimBlendOp_Relative3Swapped:
		break;
	default:
		_SumoAnimBlendLinear(outPose, aPose, bPose, weight, skeleton->m_jointCount, skeleton->m_channelCount);
		break;
	}
}

// the context over a work buffer: three staging buffers, then as many poses as fit (each the
// joints, the floats and the extra data, 64-aligned)
void SumoAnimSpuInitialize(SumoAnimSpuContext* context, unsigned int flags, void* buffer, unsigned int size,
	unsigned int joints, unsigned int floats)
{
	char* const base = static_cast<char*>(buffer);
	// each block rounded up to 16 bytes (the original rounds them, although the sizes are whole vectors already)
	const unsigned int jointBytes = (((joints + 4) & ~3u) * 0x30 + 0xF) & ~0xFu;
	const unsigned int floatBytes = (((floats + 4) & ~3u) * 4 + 0xF) & ~0xFu;
	const unsigned int extraBytes = ((floats + 3) & ~3u) + ((joints + 3) & ~3u);
	const unsigned int stride = (((extraBytes + 0xF) & ~0xFu) + jointBytes + floatBytes + 0x4F) & ~0x3Fu;
	const unsigned int capacity = (size - 3 * kStagingBytes) / stride;
	context->bufferSize = kStagingBytes;
	context->buffers[1] = base + kStagingBytes;
	context->buffers[0] = base;
	context->buffers[2] = context->buffers[1] + kStagingBytes;
	context->jointBytes = jointBytes;
	context->floatBytes = floatBytes;
	context->poses = context->buffers[2] + kStagingBytes;
	context->extraBytes = extraBytes;
	context->poseStride = stride;
	context->alignment = 0x10;
	context->flags = flags;
	context->depth = 0;
	context->poseCapacity = capacity;
	context->top = capacity - 1;
}

// The command list run through the three-stage pipeline: fetch (an evaluated leaf's animation
// data copied to its staging buffer), prepare (its keyframe block found) and execute.
void SumoAnimProcessCommandList(SumoAnimSpuContext* context, const SumoAnimCommand* commands, const SlSkeletonData* skeleton)
{
	const SumoAnimCommand idle = { SumoAnimCommandType_End, 0, 0 };
	const SumoAnimCommand* execute = &idle;
	const SumoAnimCommand* prepare = &idle;
	const SumoAnimCommand* fetch = commands;
	unsigned int executeSlot = 0;
	unsigned int prepareSlot = 1;
	unsigned int fetchSlot = 2;
	const SlAnimDataSumo* staged[3] = { 0, 0, 0 };
	const char* blocks[3] = { 0, 0, 0 };
	for (;;)
	{
		if (execute->type == SumoAnimCommandType_End && prepare->type == SumoAnimCommandType_End && fetch->type == SumoAnimCommandType_End)
		{
			return;
		}
		if (fetch->type == SumoAnimCommandType_Evaluate || fetch->type == SumoAnimCommandType_PushEvaluate)
		{
			const SlAnimDataSumo* const source = fetch->leaf->m_pAnimation;
			char* const target = context->buffers[fetchSlot] + (reinterpret_cast<unsigned int>(source) & 0x7F);
			staged[fetchSlot] = reinterpret_cast<const SlAnimDataSumo*>(target);
			memcpy(target, source, (fetch->leaf->m_dataSize + 0xF) & ~0xFu);
		}
		if (prepare->type == SumoAnimCommandType_Evaluate || prepare->type == SumoAnimCommandType_PushEvaluate)
		{
			const SlAnimDataSumo* const animation = staged[prepareSlot];
			if (animation->m_frameCount != 0)
			{
				// the frame (the leaf's time times the frame rate, clamped to the last pair of frames) and the keyframe block
				// holding it: a binary search of the block table, the data then found in the leaf's own copy of the animation
				float time = prepare->leaf->m_time * animation->m_frameRate;
				if (time < 0.0f)
				{
					time = 0.0f;
				}
				unsigned int frame = static_cast<unsigned int>(time);
				if (static_cast<unsigned int>(animation->m_frameCount - 1) <= frame)
				{
					frame = animation->m_frameCount - 2;
				}
				const SlAnimDataSumoBlock* const table = animation->Blocks();
				unsigned int high = animation->m_blockCount - 1;
				unsigned int low = 0;
				while (low + 1 < high)
				{
					const unsigned int middle = (high + low) >> 1;
					if (frame < table[middle].m_firstFrame)
					{
						high = middle;
					}
					else
					{
						low = middle;
					}
				}
				blocks[prepareSlot] = prepare->leaf->m_pAnimation->BlockData(table[low]);
			}
		}
		switch (execute->type)
		{
		case SumoAnimCommandType_PushEvaluate:
			SumoAnimPoseStackPush(context);
			// fall through: evaluated into the new top
		case SumoAnimCommandType_Evaluate:
		{
			const SlAnimDataSumo* const animation = staged[executeSlot];
			SumoAnimPoseInfo pose;
			SumoAnimPoseStackGetPose(context, &pose, 0);
			// the skeleton's base pose
			memcpy(pose.joints, skeleton->m_baseTransforms.m_offset != 0 ? skeleton->BaseTransforms() : 0,
				skeleton->m_jointCount * sizeof(SlSkeletonJointTransform));
			for (unsigned int i = 0; i < skeleton->m_channelCount; ++i)
			{
				pose.floats[i] = 0.0f;
			}
			if (animation->m_frameCount != 0)
			{
				// the frame and the fraction, clamped to the last pair of frames (the fraction 1 there)
				float time = execute->leaf->m_time * animation->m_frameRate;
				if (time < 0.0f)
				{
					time = 0.0f;
				}
				unsigned int frame = static_cast<unsigned int>(time);
				float fraction = time - static_cast<float>(frame);
				if (static_cast<unsigned int>(animation->m_frameCount - 1) <= frame)
				{
					frame = animation->m_frameCount - 2;
					fraction = 1.0f;
				}
				SumoAnimEvaluate(pose.joints, pose.floats, animation, blocks[executeSlot], frame, fraction);
			}
			break;
		}
		case SumoAnimCommandType_Blend:
		{
			const short operation = execute->branch->m_operation;
			if (operation >= kSlAnimBlendOp_Linear && operation <= kSlAnimBlendOp_Relative3Swapped)
			{
				// the operations that blend the lower pose onto the upper one take them the other way round
				const bool swapped = operation == kSlAnimBlendOp_Relative1Swapped || operation == kSlAnimBlendOp_Relative2Swapped || operation == kSlAnimBlendOp_Relative3Swapped;
				SumoAnimBlendPose(context, 1, swapped ? 0 : 1, swapped, operation, execute->branch->m_weight, skeleton);
			}
			SumoAnimPoseStackPop(context);
			break;
		}
		case SumoAnimCommandType_PushCopy:
			SumoAnimPoseStackPush(context);
			memcpy(context->poses + context->top * context->poseStride, execute->leaf->m_pData, context->poseStride & ~0xFu);
			break;
		}
		const unsigned int freed = executeSlot;
		executeSlot = prepareSlot;
		prepareSlot = fetchSlot;
		fetchSlot = freed;
		execute = prepare;
		prepare = fetch;
		if (fetch->type != SumoAnimCommandType_End)
		{
			++fetch;
		}
	}
}
