#pragma once
// The data SlPrimitive_Platform.cpp defines for other files.

struct PrimitiveEntry
{
	unsigned int m_indicesPerPrimitive;     // 0x00A62168 + entry * 8
	unsigned int m_leadingIndices;          // 0x00A6216C + entry * 8
};

extern int g_PrimitiveTypeToEntry[8];                                       // 0x00A6205C (the Direct3D primitive type by primitive type)
extern const PrimitiveEntry g_PrimitiveEntries[7];                                 // 0x00A62168
