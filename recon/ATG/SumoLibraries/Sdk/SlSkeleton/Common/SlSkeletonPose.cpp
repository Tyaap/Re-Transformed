// A skeleton pose (0x34 bytes): the skeleton, its joint and user float counts,
// which of the two world buffers is current, the local matrices, the
// override matrices (identity until set), the two world matrix buffers, the local user floats, the two world user float buffers, a flag byte
// per joint (1 apply the override, 2 ignore the animation, 4 dirty) and a dirty count.
// Joints are visited in the skeleton's hierarchy order (a table of joint and parent
// pairs), so a parent's world matrix is ready before its children's. Matrices are row-major
// with row vectors: a joint's world matrix is its local matrix times its parent's.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonLib.h"
#include "SlSkeletonPose.h"
#include "SlSkeletonRegistration.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include <string.h>

SlAllocator::HeapAllocator g_SlSkeletonAllocator = { MemAllocAligned, MemAllocAligned, MemFree };   // 0x00B51FC8

// A skeleton's animated channel count (none without a header).
unsigned int SlSkeleton::GetChannelCount() const
{
	return m_pHeader != 0 ? m_pHeader->m_channelCount : 0;
}

SlSkeletonPose::SlSkeletonPose()
{
	m_pSkeleton = 0;
	m_jointCount = 0;
	m_floatCount = 0;
	m_current = 0;
	m_pLocals = 0;
	m_pOverrides = 0;
	m_pLocalFloats = 0;
	m_pJointFlags = 0;
	m_dirtyCount = 0;
	m_pWorlds[0] = 0;
	m_pWorlds[1] = 0;
	m_pWorldFloats[0] = 0;
	m_pWorldFloats[1] = 0;
}

// every buffer freed
void SlSkeletonPose::Clean()
{
	if (m_pLocals != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pLocals);
	}
	if (m_pOverrides != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pOverrides);
	}
	if (m_pWorlds[0] != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pWorlds[0]);
	}
	if (m_pWorlds[1] != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pWorlds[1]);
	}
	if (m_pLocalFloats != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pLocalFloats);
	}
	if (m_pWorldFloats[0] != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pWorldFloats[0]);
	}
	if (m_pWorldFloats[1] != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pWorldFloats[1]);
	}
	if (m_pJointFlags != 0)
	{
		g_SlSkeletonAllocator.m_pFree(m_pJointFlags);
	}
	m_jointCount = 0;
	m_floatCount = 0;
	m_pLocals = 0;
	m_pOverrides = 0;
	m_pWorlds[0] = 0;
	m_pWorlds[1] = 0;
	m_pLocalFloats = 0;
	m_pWorldFloats[0] = 0;
	m_pWorldFloats[1] = 0;
	m_pJointFlags = 0;
}

// the destructor frees the buffers
SlSkeletonPose::~SlSkeletonPose()
{
	Clean();
}

// The pose for a skeleton: the buffers made (the overrides identity, the flags clear), then
// both world buffers evaluated from the skeleton's base pose and base user data.
void SlSkeletonPose::Init(const SlSkeleton* skeleton)
{
	Clean();
	m_pSkeleton = skeleton;
	const SlSkeletonData* header = m_pSkeleton->m_pHeader;
	m_jointCount = header->m_jointCount;
	m_floatCount = header->m_channelCount;
	if (m_jointCount != 0)
	{
		m_pLocals = static_cast<SlSimdMath::SlMatrix4*>(g_SlSkeletonAllocator.m_pAllocLow(m_jointCount << 6, 0x40));
		m_pOverrides = static_cast<SlSimdMath::SlMatrix4*>(g_SlSkeletonAllocator.m_pAllocLow(m_jointCount << 6, 0x40));
		m_pWorlds[0] = static_cast<SlSimdMath::SlMatrix4*>(g_SlSkeletonAllocator.m_pAllocLow(m_jointCount << 6, 0x40));
		m_pWorlds[1] = static_cast<SlSimdMath::SlMatrix4*>(g_SlSkeletonAllocator.m_pAllocLow(m_jointCount << 6, 0x40));
		m_pJointFlags = static_cast<unsigned char*>(g_SlSkeletonAllocator.m_pAllocLow((m_jointCount + 0xF) & ~0xFu, 0x10));
		for (unsigned int i = 0; i < m_jointCount; ++i)
		{
			SlSimdMath::SlMat::Identity().Store(m_pOverrides[i]);
			m_pJointFlags[i] = 0;
		}
	}
	if (m_floatCount != 0)
	{
		const unsigned int bytes = ((m_floatCount + 3) & ~3u) * 4;
		m_pLocalFloats = static_cast<float*>(g_SlSkeletonAllocator.m_pAllocLow(bytes, 0x10));
		m_pWorldFloats[0] = static_cast<float*>(g_SlSkeletonAllocator.m_pAllocLow(bytes, 0x10));
		m_pWorldFloats[1] = static_cast<float*>(g_SlSkeletonAllocator.m_pAllocLow(bytes, 0x10));
	}
	// both buffers start from the base pose (written out once per buffer)
	header = m_pSkeleton->m_pHeader;
	EvaluateMatrices(header->BaseTransforms());
	EvaluateUserData(const_cast<float*>(header->BaseUserData()));
	m_current ^= 1;
	header = m_pSkeleton->m_pHeader;
	EvaluateMatrices(header->BaseTransforms());
	EvaluateUserData(const_cast<float*>(header->BaseUserData()));
	m_current ^= 1;
}

SlSkeletonLibInitParams::SlSkeletonLibInitParams() : m_pAllocator(0), m_pAllocator04(0)
{
}
