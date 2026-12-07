#pragma once
// Hand-written. A blend tree's nodes as SlAnimManager::Evaluate2 takes them (16 bytes each, made
// in the animation allocator's scratch room by SeInstanceAnimatorNode::OnUpdate and read by
// SumoAnimProcessBlendTree):
// a leaf: the animation data, its size in bytes (rounded up to 16 when staged), flags (bit 0
// adds a flag command) and the time it is evaluated at;
// a branch: its two children (0x4000 | branch index, 0x8000 | leaf index), flags and the
// weight its second child is blended in with.
// Known: the layout (the writer and the reader above). Assumed: the names. Not verified against
// the running game.

class SlAnimDataSumo;

// child index bits
enum
{
	kSlAnimBlendChild_Branch = 0x4000,
	kSlAnimBlendChild_Leaf = 0x8000
};

// a branch's operation: a linear blend, or one of three relative blends, each with a twin that takes the
// two poses the other way round (the lower one onto the upper). Guessed: the names.
enum SlAnimBlendOp
{
	kSlAnimBlendOp_Linear = 0,
	kSlAnimBlendOp_Relative1 = 1,
	kSlAnimBlendOp_Relative1Swapped = 2,
	kSlAnimBlendOp_Relative2 = 3,
	kSlAnimBlendOp_Relative2Swapped = 4,
	kSlAnimBlendOp_Relative3 = 5,
	kSlAnimBlendOp_Relative3Swapped = 6
};

class SlAnimBlendLeaf
{
public:
	SlAnimBlendLeaf(const void* data, unsigned short dataSize, float time)
		: m_pData(data), m_dataSize(dataSize), m_flags(0), m_time(time), m_unknownC(0)
	{
	}

	union
	{
		const void* m_pData;            // +0x00 an animation, or for a copy the pose copied
		const SlAnimDataSumo* m_pAnimation;
	};
	unsigned short m_dataSize;          // +0x04
	unsigned short m_flags;             // +0x06
	float m_time;                       // +0x08
	unsigned int m_unknownC;           // +0x0C
};

class SlAnimBlendBranch
{
public:
	SlAnimBlendBranch(unsigned short first, unsigned short second, float weight)
		: m_operation(kSlAnimBlendOp_Linear), m_first(first), m_second(second), m_flags(0), m_weight(weight), m_unknownC(0), m_unknownE(0)
	{
	}

	short m_operation;                  // +0x00 an SlAnimBlendOp
	unsigned short m_first;             // +0x02
	unsigned short m_second;            // +0x04
	unsigned short m_flags;             // +0x06
	float m_weight;                     // +0x08
	unsigned short m_unknownC;         // +0x0C
	unsigned short m_unknownE;         // +0x0E
};
