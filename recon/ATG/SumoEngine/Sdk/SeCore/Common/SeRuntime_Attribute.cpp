// A runtime attribute is a child attribute whose type gets kAttributeFlag_Stored, with no
// data, no limits and no message.
#include "SeAttribute.h"

SeAttribute* SeAttribute::AddChildRuntimeAttribute(const SlStringT<char>& name, SeDataType type)
{
	type.m_uType |= kAttributeFlag_Stored;
	return AddChild(name, type, 0, -1, -1, 0xFFFFFFFF, 0);
}
