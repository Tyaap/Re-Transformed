#pragma once
// A material constant found by name (what SlMaterial2::FindBufferMember hands back, kept by
// AllStarFX::CameraEffectNode): the constant's description and the index of the material's constant buffer holding it
// (SlMaterial2::m_pConstantBuffers, eight of them). Guessed: every name here.

class SlConstantBufferDesc;

struct SlShaderConstantDesc
{
	const SlConstantBufferDesc* m_pStruct; // +0x00 a structure's members (0 for the other types)
	unsigned int m_nameOffset; // +0x04 where its name starts in the buffer's names
	unsigned int m_nameHash; // +0x08
	int m_offset; // +0x0C byte offset in the constant buffer
	char m_unknown10[0x2];
	unsigned char m_columns; // +0x12
	char m_pad13[0x1];
	unsigned short m_index; // +0x14 (CarSkidMarks adds three bytes per unit to m_offset)
	short m_arraySize; // +0x16 0: not an array
	char m_unknown18[0x6];
	unsigned char m_type; // +0x1E 0 / 1: float types
	unsigned char m_class; // +0x1F 1: vector
};

struct SlMaterialMemberRef
{
	const SlShaderConstantDesc* m_pDescription;
	unsigned int m_buffer;
};
