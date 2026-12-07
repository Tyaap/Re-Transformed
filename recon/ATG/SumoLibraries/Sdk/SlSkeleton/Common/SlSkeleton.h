#pragma once
// Hand-written (docs/Overrides.csv: hand). An animation skeleton resource as the animator node
// (SeAnimationNodes.cpp), its pose (SlSkeletonPose::Init) and the camera node read it: a reference count
// (freed through g_SlSkeletonAllocator at zero), its header (the joint count and the user channel count)
// and, per user channel, the name of the node it drives and of the attribute ("FOV" / "F_L" for a camera).
// A SlResPtr<SlSkeleton> gives the last reference back through the animation library's hook
// (SlResPtr<SlSkeleton>::~SlResPtr).
// Known: the offsets the code reads. Assumed: every name; the words not read are left unnamed. Not verified
// against the running game.

#include "SlFile/Common/SlHeapAllocator.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include <stddef.h>

#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"

// a 32-bit offset from the field itself to a table in the same resource
template <typename T>
struct SlSelfRelative
{
	int m_offset;
	const T* Get() const
	{
		return reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + m_offset);
	}
};

// a joint (or user channel) in hierarchy order and its parent (0xFFFF for a root)
struct SlSkeletonOrderEntry
{
	unsigned short m_index;
	unsigned short m_parent;
};

// a joint's base transform: rotation quaternion, translation, scale (x, y, z, unused)
class SlSkeletonJointTransform
{
public:
	float m_rotation[4];
	float m_translation[4];
	float m_scale[4];
};

class SlSkeletonData
{
public:
	unsigned int m_unknown0[2];
	unsigned short m_jointCount;        // +0x08
	unsigned short m_channelCount;      // +0x0A
	unsigned int m_orderJointCount;     // +0x0C joints in the hierarchy order table
	unsigned int m_orderChannelCount;   // +0x10 user channels after them
	SlSelfRelative<unsigned short> m_parents;  // +0x14 each joint's parent (0xFFFF for a root)
	SlSelfRelative<SlSkeletonOrderEntry> m_order;               // +0x18
	SlSelfRelative<SlSkeletonJointTransform> m_baseTransforms;  // +0x1C
	SlSelfRelative<float> m_baseUserData;                          // +0x20

	// a joint's parent from the table m_parents points at (the offset is from the field itself)
	unsigned short ParentOf(unsigned int joint) const;
	// the tables the other offsets point at
	const SlSkeletonOrderEntry* Order() const;
	const SlSkeletonJointTransform* BaseTransforms() const;
	const float* BaseUserData() const;
};

inline unsigned short SlSkeletonData::ParentOf(unsigned int joint) const
{
	return *reinterpret_cast<const unsigned short*>(reinterpret_cast<const char*>(this) + (m_parents.m_offset + offsetof(SlSkeletonData, m_parents) + joint * sizeof(unsigned short)));
}

inline const SlSkeletonOrderEntry* SlSkeletonData::Order() const
{
	return reinterpret_cast<const SlSkeletonOrderEntry*>(reinterpret_cast<const char*>(this) + offsetof(SlSkeletonData, m_order) + m_order.m_offset);
}

inline const SlSkeletonJointTransform* SlSkeletonData::BaseTransforms() const
{
	return reinterpret_cast<const SlSkeletonJointTransform*>(reinterpret_cast<const char*>(this) + offsetof(SlSkeletonData, m_baseTransforms) + m_baseTransforms.m_offset);
}

inline const float* SlSkeletonData::BaseUserData() const
{
	return reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + offsetof(SlSkeletonData, m_baseUserData) + m_baseUserData.m_offset);
}

class SlSkeleton
{
public:
	unsigned int m_unknown0[2];
	long m_refCount;                                // +0x08
	const SlSkeletonData* m_pHeader;            // +0x0C
	const char* const* m_pJointNames;              // +0x10 a name per joint
	unsigned int m_unknown14;
	const char* const* m_pChannelNodeNames;         // +0x18
	const char* const* m_pChannelAttributeNames;    // +0x1C

	// a joint's parent (0xFFFF for a root, -1 for a joint past the skeleton's)
	short GetJointParent(unsigned int joint) const
	{
		if (m_pHeader != 0 && joint < m_pHeader->m_jointCount)
		{
			return m_pHeader->ParentOf(joint);
		}
		return -1;
	}

	unsigned int GetChannelCount() const;                           // 0x004F2970
	unsigned int GetNumBones() const;                               // 0x004F0220
};

// a skeleton is freed through the animation library's hook (it has no destructor)
template <>
struct SlResPtrFree<SlSkeleton>
{
	static void Free(SlSkeleton* skeleton)
	{
		g_SlSkeletonAllocator.m_pFree(skeleton);
	}
};

class SlSkeletonLibInitParams
{
public:
	SlSkeletonLibInitParams();

	const SlAllocator::HeapAllocator* m_pAllocator;   // +0x00, null keeps the defaults
	const SlAllocator::HeapAllocator* m_pAllocator04; // +0x04 (the animation's second allocator)
};
