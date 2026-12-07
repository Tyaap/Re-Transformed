#pragma once
// Hand-written. The Sumo animation evaluator's work area and data, as the reference
// (non-SPU) code uses them: the context (three 0x2100-byte staging buffers for the animation
// data, then a ring of poses), a pose's three parts, the command list a blend tree becomes, and
// the cursor and result of the keyframe search. Names follow the original's symbols
// (SumoAnimSpuContext, SumoAnimPoseInfo, SumoAnimCommand, KeyFrameAccess, KeyFrameOutput); the
// member names are descriptive guesses.

#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimBlend.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimation.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"

struct SumoAnimSpuContext
{
	unsigned int flags;                 // +0x00
	char* buffers[3];                   // +0x04 the staging buffers
	unsigned int bufferSize;            // +0x10 0x2100
	char* poses;                        // +0x14 the pose ring
	unsigned int poseCapacity;          // +0x18
	unsigned int poseStride;            // +0x1C
	unsigned int jointBytes;            // +0x20 0x30 per joint (rotation, translation, scale)
	unsigned int floatBytes;            // +0x24
	unsigned int extraBytes;            // +0x28
	unsigned int alignment;             // +0x2C 0x10
	int depth;                          // +0x30 poses pushed
	unsigned int top;                   // +0x34 the top pose
};

struct SumoAnimPoseInfo
{
	char* joints;
	float* floats;
	char* extra;
};

// Guessed: the names (the old file-local consts of SlAnimEvaluateSumoSpu.cpp). The step a SumoAnimCommand takes, in its type.
enum SumoAnimCommandType
{
	SumoAnimCommandType_End = 0,
	SumoAnimCommandType_Evaluate = 1,
	SumoAnimCommandType_PushEvaluate = 2,
	SumoAnimCommandType_Blend = 3,
	SumoAnimCommandType_Flag = 4,
	SumoAnimCommandType_PushCopy = 5,
};

// one step: 1 evaluate an animation leaf into the top pose, 2 push a pose and do the same,
// 3 blend the two top poses by a branch, 4 (a leaf or branch flag, ignored), 5 push a copy of a pose
struct SumoAnimCommand
{
	unsigned short type;  // a SumoAnimCommandType
	unsigned short pad;
	union
	{
		const void* data;
		const SlAnimBlendLeaf* leaf;      // evaluate, push evaluate, push copy
		const SlAnimBlendBranch* branch;  // blend
	};
};

struct KeyFrameAccess
{
	void ReadKeyMask(unsigned int* mask) const;   // 0x0057CB90

	const unsigned char* firstData;     // +0x00 the values before the first key
	const unsigned char* keyData;       // +0x04
	const unsigned char* lastData;      // +0x08 the values after the last key
	const unsigned char* keyMasks;      // +0x0C a 128-bit mask of key frames per channel
	const unsigned char* firstFlags;    // +0x10 a step flag per component group
	const unsigned char* keyFlags;      // +0x14
	unsigned int flagCount;             // +0x18 step flags per channel
	unsigned int firstFlagBit;          // +0x1C
	unsigned int keyFlagBit;            // +0x20
	unsigned int firstBit;              // +0x24
	unsigned int keyBit;                // +0x28
	unsigned int lastBit;               // +0x2C
	unsigned int maskBytes;             // +0x30
	const unsigned int* formats;        // +0x34 a packing format per channel
	unsigned char type;                 // +0x38 the decoder
};

struct KeyFrameOutput
{
	const unsigned char* data[2];       // the bracketing keys: data and bit offset
	unsigned int bit[2];
	float weights[4];
	unsigned int keyCount;
};

typedef unsigned int (*SumoAnimDecodeFn)(float* out, const unsigned char* data, unsigned int bit, unsigned int count, unsigned int format);
typedef unsigned int (*SumoAnimStrideFn)(unsigned int format);
typedef void (*SumoAnimLerpFn)(float* out, const float* a, const float* b, const float* weights);

extern SumoAnimDecodeFn g_SumoAnimDecoders[4];                              // 0x00B0AF2C
extern SumoAnimStrideFn g_SumoAnimStrides[4];                               // 0x00B0AF3C

void SumoAnimSpuInitialize(SumoAnimSpuContext* context, unsigned int flags, void* buffer, unsigned int size,
	unsigned int joints, unsigned int floats);                                   // 0x0057C410
void SumoAnimPoseStackPush(SumoAnimSpuContext* context);                                                // 0x0057BDC0
void SumoAnimPoseStackPop(SumoAnimSpuContext* context);                                                 // 0x0057BDF0
unsigned int SumoAnimPoseStackGetPose(SumoAnimSpuContext* context, SumoAnimPoseInfo* pose, unsigned int depth);   // 0x0057BE10
void SumoAnimProcessBlendTree(SumoAnimSpuContext* context, unsigned short root, const SlAnimBlendBranch* branches,
	unsigned int branchCount, const SlAnimBlendLeaf* leaves, unsigned int leafCount,
	const SlSkeletonData* skeleton);                                        // 0x0057BF60
void SumoAnimProcessCommandList(SumoAnimSpuContext* context, const SumoAnimCommand* commands, const SlSkeletonData* skeleton);   // 0x0057C4D0
void SumoAnimEvaluate(char* joints, float* floats, const SlAnimDataSumo* animation, const void* block,
	unsigned int frame, float t);                                                     // 0x0057D330
void SumoAnimGenerateBitMask(unsigned int* mask, unsigned int bits);                                   // 0x0057C920
void SlerpQuaternion(float* out, const float* a, const float* b, const float* weights);                // 0x0057C070
void LerpVector(float* out, const float* a, const float* b, const float* weights);                     // 0x0057C020
void LerpFloat(float* out, const float* a, const float* b, const float* weights);                      // 0x0057C890
