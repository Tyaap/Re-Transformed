// SlSkeletonPose_Platform.cpp: split from SlSkeletonPose.cpp (the Wii U object SlSkeletonPose_Platform holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include <string.h>

void SlSkeletonPose::EvaluateMatrices() const
{
	const SlSkeletonData* const header = m_pSkeleton->m_pHeader;
	const SlSkeletonOrderEntry* const order = header->Order();
	SlSimdMath::SlMatrix4* const worlds = m_pWorlds[m_current];
	const unsigned int count = header->m_orderJointCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned short joint = order[i].m_index;
		const unsigned short parent = order[i].m_parent;
		if (parent != kNoParent && (m_pJointFlags[parent] & kJoint_Dirty) != 0)
		{
			m_pJointFlags[joint] |= kJoint_Dirty;
		}
		if ((m_pJointFlags[joint] & kJoint_Dirty) != 0)
		{
			const SlSimdMath::SlMatrix4& parentWorld = parent != kNoParent ? worlds[parent] : g_SlMatrix4_Identity;
			if ((m_pJointFlags[joint] & kJoint_Override) != 0)
			{
				const SlSimdMath::SlMat combined = SlSimdMath::Multiply(m_pOverrides[joint], SlSimdMath::SlMat(m_pLocals[joint]));
				SlSimdMath::Multiply(combined, SlSimdMath::SlMat(parentWorld)).Store(worlds[joint]);
			}
			else
			{
				SlSimdMath::Multiply(m_pLocals[joint], SlSimdMath::SlMat(parentWorld)).Store(worlds[joint]);
			}
		}
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pJointFlags[i] &= ~kJoint_Dirty;
	}
	const_cast<SlSkeletonPose*>(this)->m_dirtyCount = 0;
}

// Every joint's local matrix from its evaluated transform (the identity where the animation is
// ignored), then its world matrix.
void SlSkeletonPose::EvaluateMatrices(const SlSkeletonJointTransform* transforms)
{
	const SlSkeletonData* const header = m_pSkeleton->m_pHeader;
	const SlSkeletonOrderEntry* const order = header->Order();
	SlSimdMath::SlMatrix4* const worlds = m_pWorlds[m_current];
	const unsigned int count = header->m_orderJointCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned short joint = order[i].m_index;
		const unsigned short parent = order[i].m_parent;
		SlSimdMath::SlMatrix4& local = m_pLocals[joint];
		if ((m_pJointFlags[joint] & kJoint_Ignore) == 0)
		{
			const SlSkeletonJointTransform& transform = transforms[joint];
			const SlSimdMath::SlVector4 rotation = SlSimdMath::SlVec(transform.m_rotation[0], transform.m_rotation[1], transform.m_rotation[2], transform.m_rotation[3]);
			SlSimdMath::SlVector4 row0;
			SlSimdMath::SlVector4 row1;
			SlSimdMath::SlVector4 row2;
			SlSimdMath::QuaternionToRows(&rotation.X(), row0, row1, row2);
			local.row[0] = row0;
			local.row[1] = row1;
			local.row[2] = row2;
			SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(local.row[3]);
			(transform.m_scale[0] * SlSimdMath::SlVec(local.row[0])).Store(local.row[0]);
			(transform.m_scale[1] * SlSimdMath::SlVec(local.row[1])).Store(local.row[1]);
			(transform.m_scale[2] * SlSimdMath::SlVec(local.row[2])).Store(local.row[2]);
			SlSimdMath::SlVec(transform.m_translation).Store(local.row[3]);
		}
		else
		{
			SlSimdMath::SlMat::Identity().Store(local);
		}
		const SlSimdMath::SlMatrix4& parentWorld = parent != kNoParent ? worlds[parent] : g_SlMatrix4_Identity;
		if ((m_pJointFlags[joint] & kJoint_Override) != 0)
		{
			const SlSimdMath::SlMat combined = SlSimdMath::Multiply(m_pOverrides[joint], SlSimdMath::SlMat(m_pLocals[joint]));
			SlSimdMath::Multiply(combined, SlSimdMath::SlMat(parentWorld)).Store(worlds[joint]);
		}
		else
		{
			SlSimdMath::Multiply(m_pLocals[joint], SlSimdMath::SlMat(parentWorld)).Store(worlds[joint]);
		}
		m_pJointFlags[joint] &= ~kJoint_Dirty;
	}
	m_dirtyCount = 0;
}

// The user floats: each kept as given and, in the current buffer, scaled by its parent's
// value (in hierarchy order after the joints).
void SlSkeletonPose::EvaluateUserData(float* values)
{
	const SlSkeletonData* const header = m_pSkeleton->m_pHeader;
	const SlSkeletonOrderEntry* const order = header->Order() + header->m_orderJointCount;
	float* const worldFloats = m_pWorldFloats[m_current];
	for (unsigned int i = 0; i < header->m_orderChannelCount; ++i)
	{
		const unsigned short index = order[i].m_index;
		const unsigned short parent = order[i].m_parent;
		const float scale = parent == kNoParent ? 1.0f : worldFloats[parent];
		worldFloats[index] = values[index] * scale;
		m_pLocalFloats[index] = values[index];
	}
}
