#pragma once
// Hand-written (docs/Overrides.csv: hand). An animation resource as an animation stream's
// definition holds it (SeAnimationStreamNode.cpp, SeTimeLineNodes.cpp): a reference count
// (+0x08, released at zero like the skeleton's) and its header (+0x0C), whose +0x0C is the
// animation's length.
//
// Known: the offsets the code reads. Assumed: every name; the words not read are left unnamed.
// Not verified against the running game.

// a 16-bit offset from the field itself to a table in the same animation (0: none)
struct SlAnimSelfRelative16
{
	unsigned short m_offset;
	const char* Get() const
	{
		return m_offset != 0 ? reinterpret_cast<const char*>(this) + m_offset : 0;
	}
};

// a keyframe block: its first frame and (at +0xC) its data's offset from the animation
struct SlAnimDataSumoBlock
{
	unsigned int m_firstFrame;              // +0x00
	unsigned int m_unknown4[2];
	int m_dataOffset;                       // +0x0C
};

// the animation data (SlAnimDataSumo): constant and animated rotations,
// translations, scales and user floats, each group with its count, packing type, joint indices
// and formats (the tables follow one another), the animated ones in keyframe blocks
class SlAnimDataSumo
{
public:
	unsigned int m_unknown0[2];
	unsigned int m_dataSize;                // +0x08 the bytes a blend leaf stages
	float m_length;                         // +0x0C
	float m_frameRate;                      // +0x10 frames per unit of leaf time
	unsigned short m_jointCount;            // +0x14 (must match the skeleton's)
	unsigned short m_pad16;
	unsigned short m_frameCount;            // +0x18
	unsigned short m_blockCount;            // +0x1A
	unsigned short m_constRotationCount;    // +0x1C
	unsigned short m_constTranslationCount; // +0x1E
	unsigned short m_constScaleCount;       // +0x20
	unsigned short m_constFloatCount;       // +0x22
	unsigned short m_rotationCount;         // +0x24
	unsigned short m_translationCount;      // +0x26
	unsigned short m_scaleCount;            // +0x28
	unsigned short m_floatCount;            // +0x2A
	unsigned char m_types[4];               // +0x2C rotations, translations, scales, floats
	SlAnimSelfRelative16 m_constValues[4]; // +0x30 the packed constants of each group
	SlAnimSelfRelative16 m_indices;       // +0x38 the joint indices, all eight groups
	SlAnimSelfRelative16 m_blocks;        // +0x3A SlAnimDataSumoBlock[m_blockCount]
	unsigned short m_pad3C;
	SlAnimSelfRelative16 m_formats;       // +0x3E the packing formats, all eight groups

	const SlAnimDataSumoBlock* Blocks() const
	{
		return reinterpret_cast<const SlAnimDataSumoBlock*>(m_blocks.Get());
	}
	// a block's keyframe data, from the start of the animation
	const char* BlockData(const SlAnimDataSumoBlock& block) const
	{
		return reinterpret_cast<const char*>(this) + block.m_dataOffset;
	}
};

class SlAnimation
{
public:
	unsigned int m_unknown0;
	const char* m_pName;                    // +0x04
	long m_refCount;                        // +0x08
	const SlAnimDataSumo* m_pHeader;   // +0x0C
};

// an animation whose last reference goes is handed straight back to the animation allocator
// (no destructor runs)
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "SlAnimation/Common/SlAnimAllocator.h"
template <>
struct SlResPtrFree<SlAnimation>
{
	static void Free(SlAnimation* animation)
	{
		SlAnimAllocator::ms_tCpuAllocator.m_pFree(animation);
	}
};
