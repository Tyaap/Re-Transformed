// An evaluator (0x0C bytes) owns a work buffer (its size, and the memory) for the
// reference evaluation: the blend tree becomes a command list run over a ring of poses in the
// buffer, and the result goes into the skeleton pose's matrices and user data. The platform
// part evaluates nothing (0: not handled), so the reference code always runs.
#include "SlMemory/Common/SlMemory.h"
#include "SlAnimEvaluateSumo.h"

#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimCompletion.h"
#include "SlEngineInitParams.h"
#include "SumoAnimSpu.h"
#include <intrin.h>

#include "SlAnimation/Common/SlAnimAllocator.h"
#include "SlFile/Common/SlHeapAllocator.h"

SlAnimEvaluateSumo::SlAnimEvaluateSumo()
{
	m_bufferSize = 0;
	m_pBuffer = 0;
}

SlAnimEvaluateSumo::~SlAnimEvaluateSumo()
{
	Shutdown();
}

// the work buffer, of the size the parameters ask for, 64-aligned
void SlAnimEvaluateSumo::Init(SlAnimManagerInitParams* params)
{
	m_platform.Init(params);
	const unsigned int size = params->m_evaluateBufferSize;
	m_bufferSize = size;
	m_pBuffer = SlAnimAllocator::ms_tCpuAllocator.m_pAllocLow(size, 0x40);
}

void SlAnimEvaluateSumo::Shutdown()
{
	m_platform.Shutdown();
	if (m_pBuffer != 0)
	{
		SlAnimAllocator::ms_tCpuAllocator.m_pFree(m_pBuffer);
		m_pBuffer = 0;
	}
}

// The pose evaluated: the blend tree (from branch 0, or leaf 0 when there are no branches) is
// evaluated into the top of the pose ring, which becomes the pose's matrices and user data;
// the completion word then gets its done bit.
void SlAnimEvaluateSumo::Evaluate2(SlSkeletonPose* pose, unsigned int branchCount, SlAnimBlendBranch* branches,
	unsigned int leafCount, SlAnimBlendLeaf* leaves, SlAnimCompletion* completion)
{
	if (pose == 0)
	{
		if (completion != 0)
		{
			_InterlockedOr(&completion->m_state, 1);
		}
		return;
	}
	const SlSkeletonData* const skeleton = pose->m_pSkeleton != 0 ? pose->m_pSkeleton->m_pHeader : 0;
	if (reinterpret_cast<SlAnimEvaluateSumoPlatform*>(this)->SlAnimEvaluateSumoPlatform::Evaluate2(pose, branchCount, branches, leafCount, leaves, completion) != 0)
	{
		return;
	}
	SumoAnimSpuContext context;
	SumoAnimSpuInitialize(&context, 0, m_pBuffer, m_bufferSize, skeleton->m_jointCount, skeleton->m_channelCount);
	if (branchCount != 0)
	{
		SumoAnimProcessBlendTree(&context, 0x4000, branches, branchCount, leaves, leafCount, skeleton);
	}
	else
	{
		SumoAnimProcessBlendTree(&context, 0x8000, branches, branchCount, leaves, leafCount, skeleton);
	}
	SumoAnimPoseInfo result;
	SumoAnimPoseStackGetPose(&context, &result, 0);
	pose->EvaluateMatrices(reinterpret_cast<const SlSkeletonJointTransform*>(result.joints));
	pose->EvaluateUserData(result.floats);
	SumoAnimPoseStackPop(&context);
	if (completion != 0)
	{
		_InterlockedOr(&completion->m_state, 1);
	}
}

// the platform half does nothing on PC: its constructor, destructor, Init and Shutdown are
// empty
SlAnimEvaluateSumoPlatform::SlAnimEvaluateSumoPlatform()
{
}

SlAnimEvaluateSumoPlatform::~SlAnimEvaluateSumoPlatform()
{
}

void SlAnimEvaluateSumoPlatform::Init(SlAnimManagerInitParams*)
{
}

void SlAnimEvaluateSumoPlatform::Shutdown()
{
}

// nothing done here on PC: the reference evaluation runs
int SlAnimEvaluateSumoPlatform::Evaluate2(SlSkeletonPose*, unsigned int, SlAnimBlendBranch*, unsigned int,
	SlAnimBlendLeaf*, SlAnimCompletion*)
{
	return 0;
}
