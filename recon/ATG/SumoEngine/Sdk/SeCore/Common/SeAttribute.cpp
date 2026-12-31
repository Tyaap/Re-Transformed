#include "SeAttribute.h"
#include "SeMessageManager.h"
#include "SeNodeBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeNodeBase_ExtraData.h"
#include <string.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const unsigned int kPlatformIndex_Unset = 100;
}

// the suffix that marks a platform-specific attribute name (constructed at start-up)
SlStringT<char> gPlatformString("Platform");  // 0x00BC3ED4
unsigned int g_SePlatformIndex;  // 0x00BC3ED0 the running platform (index into sPlatform)
// the platform name suffixes, indexed by platform (0 is the default)
extern const char* sPlatform[7] = { "Default", "PcDx9", "Xb360", "Ps3", "WiiU", "Vita", "3DS" };  // 0x00AF0084

SeAttribute::SeAttribute()
{
	m_offset = -1;
	m_userFlags = 0;
	m_pValue = 0;
	m_arraySize = -1;
	m_elementSize = -1;
	m_bitIndex = -1;
	m_bitMask = -1;
	m_pParent = 0;
	m_unknown16C = 0;
	m_stateFlags = 0;
	m_unknown128 = 0;
	m_pDefaultValue = 0;
	m_pExtraDataName = 0;
}

SeAttribute::~SeAttribute()
{
	SlStringT<char>::IntDeleteAll(m_name);
	SlStringT<char>::IntDeleteAll(m_pickerType);
	m_enumNames.Clear();
	m_enumValues.Clear();
	m_children.DeleteAll();
	m_linkedAttributes.FreeStorage();
}

// the size of an element of the type id: 4, 16 or 64 bytes, or -1 for the others
int SeDataType::GetDataTypeSize(unsigned int typeId)
{
	switch (typeId)
	{
	case kDataType_UInt:
	case kDataType_Int:
	case kDataType_Float:
	case kDataType_Colour32:
		return 4;
	case kDataType_Matrix43:
	case kDataType_Matrix44:
		return 64;
	case kDataType_Quaternion:
	case kDataType_Vector4:
	case kDataType_Colour:
		return 16;
	default:
		return -1;
	}
}

// does the name end in the platform's name?
int SeAttribute_HasPlatformSuffix(const SlStringT<char>& name)
{
	const int start = name.m_uLength - gPlatformString.m_uLength;
	return start > 0 && _stricmp(name.AsChar() + start, gPlatformString.AsChar()) == 0;
}

void SeAttribute_ReplacePlatformSuffix(const SlStringT<char>& name, SlStringT<char>& result, const char* suffix)
{
	result.SetSubString(name.AsChar(), 0, name.m_uLength - gPlatformString.m_uLength);
	SlStringT<char>::IntConcat(result, suffix, SlStringT<char>::IntGetLength(suffix));
}

void SeAttribute::Set(SlStringT<char> name, SeDataType type, void* value, int arraySize)
{
	m_name = name;
	m_type.m_uType = type.m_uType;
	m_type.m_fStep = type.m_fStep;
	m_type.m_fScale = type.m_fScale;
	m_type.m_fMin = type.m_fMin;
	m_type.m_fMax = type.m_fMax;
	m_offset = -1;
	m_userFlags = 0;
	m_pValue = value;
	m_arraySize = arraySize;
}

// An attribute's data type: the type word (low byte the base type), its range and the editor's
// step and scale. Integers (UInt) start their range at 0 and signed ones (Int) at INT_MIN, both up to
// INT_MAX with step 1 and scale 10; floats and vectors (Float, Vector3, Quaternion, Vector4) get +-FLT_MAX / 10
// stored as float bits in the range words, step 0.1 and scale 1. Other types keep the arguments.
SeDataType::SeDataType(unsigned int type, unsigned int minimum, unsigned int maximum)
{
	m_uType = type;
	m_uMin = minimum;
	m_uMax = maximum;
	switch (type & 0xFF)
	{
	case kDataType_UInt:
		m_uMin = 0;
		break;
	case kDataType_Int:
		m_uMin = 0x80000000;
		break;
	case kDataType_Float:
	case kDataType_Vector3:
	case kDataType_Quaternion:
	case kDataType_Vector4:
		m_fMin = -SL_F32_MAX;
		m_fMax = SL_F32_MAX;
		m_fStep = 0.1f;
		m_fScale = 1.0f;
		return;
	default:
		return;
	}
	m_uMax = 0x7FFFFFFF;
	m_fStep = 1.0f;
	m_fScale = 10.0f;
}

// the attribute's value is looked up on this node
void SeAttribute::SetAttributePointer(SeNodeBase* node)
{
	const unsigned int flags = m_type.m_uType;
	if ((flags & kAttributeFlag_Stored) == 0)
	{
		if (m_pExtraDataName == 0)
		{
			if ((flags & kAttributeFlag_NotPerNode) == 0)
			{
				m_pValue = reinterpret_cast<char*>(node) + m_offset;
				return;
			}
			m_pValue = m_pGlobalValue;  // not per node: the offset is the address
		}
		else
		{
			const SeExtraData* const data = node->FindExtraData(m_pExtraDataName->GetHash());
			if (data != 0)
			{
				m_pValue = static_cast<char*>(data->m_pValue.Get()) + m_offset;
			}
		}
	}
	else if ((flags & kAttributeFlag_NotPerNode) != 0)
	{
		m_pValue = m_pGlobalValue;  // not per node: the offset is the address
	}
	else
	{
		SeAttribute_PopulateRuntimeAttributes(node);
		// one store of the value pointer for both forms (after the platform name is freed)
		const SeExtraData* data;
		if (SeAttribute_HasPlatformSuffix(m_name) == 0)
		{
			data = node->FindExtraData(m_name.GetHash());
		}
		else
		{
			unsigned int platform = g_SePlatformIndex;
			if (platform == kPlatformIndex_Unset)
			{
				platform = 1;
			}
			SlStringT<char> platformName;
			if (platform >= 7)
			{
				platform = 0;
			}
			SeAttribute_ReplacePlatformSuffix(m_name, platformName, sPlatform[platform]);
			SeExtraData* const source = node->FindExtraData(platformName.GetHash());
			SeExtraData* const target = node->FindExtraData(m_name.GetHash());
			if (source != 0 && target != 0)
			{
				target->CopyDataFrom(source);
			}
			data = target;
		}
		if (data != 0)  // not in the original: the test (the lookup by the extra data's name has it)
		{
			m_pValue = data->m_pValue;
		}
	}
}

SeAttribute* SeAttribute::RawAddChild(const SlStringT<char>& name, SeDataType type, int offset, int arraySize, int bitIndex, int bitMask,
	const SeMessageBase* message, SlStringT<char>* extraDataName, void* value)
{
	SeAttribute* const child = new SeAttribute;
	child->m_name = name;
	child->m_offset = offset;
	child->m_userFlags = 0;
	child->m_type.m_uType = type.m_uType;
	child->m_type.m_fStep = type.m_fStep;
	child->m_type.m_fScale = type.m_fScale;
	child->m_type.m_fMin = type.m_fMin;
	child->m_arraySize = arraySize;
	child->m_pExtraDataName = extraDataName;
	child->m_type.m_fMax = type.m_fMax;
	child->m_pValue = value;
	child->m_bitIndex = bitIndex;
	child->m_bitMask = bitMask;
	if (message != 0)
	{
		child->m_message = *message;
	}
	m_children.Add(child);
	child->m_pParent = this;
	return child;
}

SeAttribute* SeAttribute::RawNoneExpandAddChild(const SlStringT<char>& name, SeDataType type, int offset, int arraySize, int bitIndex, int bitMask,
	const SeMessageBase* message, SlStringT<char>* extraDataName, void* value)
{
	SeAttribute* const child = RawAddChild(name, type, offset, arraySize, bitIndex, bitMask, message, extraDataName, value);
	if ((type.m_uType & kAttributeTypeMask) != kAttributeType_Group)
	{
		child->m_stateFlags |= kStateFlag_Closed;
	}
	return child;
}

// the value's address becomes an offset from the parent's (unless it is not per-node)
SeAttribute* SeAttribute::AddChild(const SlStringT<char>& name, SeDataType type, void* value, int arraySize, int bitIndex, unsigned int bitMask, SeMessageBase* message)
{
	int offset = 0;
	if (value != 0)
	{
		offset = static_cast<int>(static_cast<char*>(value) - static_cast<char*>(m_pValue));
	}
	SeAttribute* const child = RawNoneExpandAddChild(name, type, offset, arraySize, bitIndex, bitMask, message, 0, value);
	if ((type.m_uType & kAttributeFlag_NotPerNode) != 0)
	{
		child->m_pGlobalValue = value;
	}
	return child;
}

SeMessageBase& SeMessageBase::operator=(const SeMessageBase& other)
{
	m_timeSeconds = other.m_timeSeconds;
	m_timeFraction = other.m_timeFraction;
	m_pSender = other.m_pSender;
	m_pTarget = other.m_pTarget;
	m_pCallback = other.m_pCallback;
	m_callbackData = other.m_callbackData;
	m_allocSize = other.m_allocSize;
	m_flags = other.m_flags;
	m_value = other.m_value;
	m_kind = other.m_kind;
	m_id = other.m_id;
	m_group = other.m_group;
	m_name = other.m_name;
	m_parameter = other.m_parameter;
	return *this;
}

void SeAttribute::AddEnumValue(const char* name, int value)
{
	const SeAttributeEnumName text(name);
	m_enumNames.Add(text);
	m_enumValues.Add(value);
}

// the choices of another attribute replace the attribute's own.
void SeAttribute::CopyEnumValues(const SeAttribute* source)
{
	m_enumNames.Clear();
	m_enumValues.Clear();
	for (unsigned int i = 0; i < source->m_enumNames.m_count; ++i)
	{
		AddEnumValue(source->m_enumNames[i].m_text.AsChar(), source->m_enumValues[i]);
	}
}
