#pragma once
// A material constant found by name (what SlMaterial2::FindBufferMember hands back, kept by
// AllStarFX::CameraEffectNode): the constant's description and the index of the material's constant buffer holding it
// (SlMaterial2::m_pConstantBuffers, eight of them). Guessed: every name here.

class SlConstantBufferDesc;

// A shader constant, a cell of a loaded description. Checked in every resource file: the name offset and hash, the size,
// and the array stride.
struct SlShaderConstantDesc
{
	const SlConstantBufferDesc* m_pStructDesc; // +0x00 a structure's members (0: not a structure)
	unsigned int m_nameOffset; // +0x04 from the buffer description's m_pNames
	unsigned int m_nameHash; // +0x08
	int m_offset; // +0x0C byte offset in the constant buffer
	unsigned short m_size; // +0x10 in bytes, a whole array's
	unsigned char m_columns; // +0x12
	char m_pad13[0x1];
	unsigned short m_componentSize; // +0x14 in bytes (CarSkidMarks: the fourth component is three of them on)
	short m_arraySize; // +0x16 0: not an array
	unsigned short m_arrayStride; // +0x18 in bytes, 0: not an array
	char m_unknown1A[0x4];
	unsigned char m_type; // +0x1E 0 / 1: float types, 2: a structure
	unsigned char m_class; // +0x1F 0: scalar, 1: vector, 2: matrix, 3: structure
};

struct SlMaterialMemberRef
{
	const SlShaderConstantDesc* m_pDescription;
	unsigned int m_buffer;
};
