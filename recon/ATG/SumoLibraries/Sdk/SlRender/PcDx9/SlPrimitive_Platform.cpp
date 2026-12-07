// Number of primitives of the draw call: (index count - the primitive type's fixed count) divided
// by the number of indices per primitive. Two tables, indexed by the type, give the divisor and
// the offset (8 bytes per entry: +0 indices per primitive, +4 indices before the first primitive).
// g_PrimitiveTypeToEntry, g_PrimitiveEntries and
// PrimitiveEntry are descriptive guesses.
#include "ATG/SumoLibraries/Sdk/SlRender/PcDx9/SlPrimitive_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlPrimitive.h"

int g_PrimitiveTypeToEntry[8] = { 1, 2, 3, 4, 5, 6, 1, 1 };             // 0x00A6205C
// per entry: the indices one primitive takes and the leading indices before the first
extern const PrimitiveEntry g_PrimitiveEntries[7] = {
	{ 0, 0 },{ 1, 0 },{ 2, 0 },{ 1, 1 },{ 3, 0 },{ 1, 2 },{ 1, 2 }
};     // 0x00A62168

void SlPrimitive_Platform::CalcNumPrims()
{
	const PrimitiveEntry& entry = g_PrimitiveEntries[g_PrimitiveTypeToEntry[m_pPrimitive->m_type]];
	m_primCount = (m_pPrimitive->m_indexCount - entry.m_leadingIndices) / entry.m_indicesPerPrimitive;
}
