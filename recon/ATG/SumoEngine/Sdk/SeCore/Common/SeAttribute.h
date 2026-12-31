#pragma once
#include "SlMemory/Common/SlMemory.h"
class SeDataType
{
public:
	// the defaults of an attribute's type before Setup / AddChild (SeAttribute::SeAttribute)
	SeDataType() : m_uType(0), m_fStep(0.1f), m_fScale(1.0f), m_fMin(0.0f), m_fMax(0.0f) {}
	SeDataType(const SeDataType& o) : m_uType(o.m_uType), m_fStep(o.m_fStep), m_fScale(o.m_fScale), m_uMin(o.m_uMin), m_uMax(o.m_uMax) {}
	static int GetDataTypeSize(unsigned int typeId);
	SeDataType(unsigned int type, unsigned int minimum, unsigned int maximum);  // 0x0050FB70

	unsigned int m_uType; // +0x0
	float m_fStep; // +0x4
	float m_fScale; // +0x8
	union
	{
		unsigned int m_uMin;
		int m_iMin;
		float m_fMin;
	}; // +0xC
	union
	{
		unsigned int m_uMax;
		int m_iMax;
		float m_fMax;
	}; // +0x10
};

// SeDataType::m_uType (also SeAttribute::m_type): the type id in the low byte, the type
// in TypeMask (Group a group with no data), the flags above (Guessed: the names)
enum
{
	kAttributeType_Group = 0x700,
	kAttributeTypeMask = 0xFF00,
	kAttributeFlag_NotPerNode = 0x200000,
	kAttributeFlag_Stored = 0x2000000,      // the value is kept in the node's extra data
	kAttributeFlag_Unsaved = 0x40000000
};

// the type id (the low byte of SeDataType::m_uType): unsigned (range from 0) and signed (from INT_MIN) integers,
// floats, 64 byte matrices, vectors and colours (16 bytes), a packed colour (4 bytes). Guessed: the names.
enum
{
	kDataType_UInt = 5,
	kDataType_Int = 6,
	kDataType_Float = 7,
	kDataType_Matrix43 = 12,
	kDataType_Matrix44 = 13,
	kDataType_Vector3 = 14,
	kDataType_Quaternion = 15,
	kDataType_Vector4 = 16,
	kDataType_Colour = 17,
	kDataType_Colour32 = 18
};

#include "SlCore/Common/SlStringT.h"
#include "Se_TDataArray.h"
#include "SeAttributeTypes.h"
#include "SeMessageBase.h"

class SeNodeBase;

class SeAttribute
{
public:
	// m_stateFlags. Guessed: the name.
	enum
	{
		kStateFlag_Closed = 1  // the tool starts with the group closed
	};

	virtual ~SeAttribute(); // 0x005022C0

	SeAttribute* RawAddChild(const SlStringT<char>& name, SeDataType type, int offset, int arraySize, int bitIndex, int bitMask, const SeMessageBase* message,
		SlStringT<char>* extraDataName, void* value);  // 0x00510290
	SeAttribute* RawNoneExpandAddChild(const SlStringT<char>& name, SeDataType type, int offset, int arraySize, int bitIndex, int bitMask,
		const SeMessageBase* message, SlStringT<char>* extraDataName, void* value);  // 0x00510390
	template <class T> SeAttribute* AddChildRuntimeAttribute(const SlStringT<char>& name, SeDataType type, const T& value)
	{
		const int size = SeDataType::GetDataTypeSize(type.m_uType & 0xFF);
		if (size != -1 && size != sizeof(T)) { return 0;
		} type.m_uType |= kAttributeFlag_Stored;
		SeAttribute* const attribute = AddChild(name, type, 0, 1, -1, -1, 0);
		attribute->m_elementSize = sizeof(T);
		attribute->m_pDefaultValue = new (16) T(value);
		return attribute;
	}  // an array attribute of one element with its default

	void AddEnumValue(const char* name, int value);  // 0x004525D0
	void ClearEnumValues();  // 0x004F07D0
	SeAttribute* FindAttributeName(unsigned int hash, SeAttribute* from);  // 0x00500CD0
	SeAttribute();  // 0x005020E0
	void Set(SlStringT<char> name, SeDataType type, void* value, int arraySize);  // 0x0050FAB0
	void SetAttributePointer(SeNodeBase* node);  // 0x0050FC10
	SeAttribute* AddChild(const SlStringT<char>& name, SeDataType type, void* value, int arraySize, int bitIndex, unsigned int bitMask, SeMessageBase* message);  // 0x00510400
	SeAttribute* AddChildRuntimeAttribute(const SlStringT<char>& name, SeDataType type);  // 0x005108F0
	void FindAllRuntimeAttributes(Se_TPointerArray<SeAttribute>* list);  // 0x00510940
	void AddPickerType(const SlStringT<char>& type);  // 0x00515F90
	void CopyEnumValues(const SeAttribute* source);  // 0x00544960
	void SetSteps(float smallStep, float largeStep, float minValue, float maxValue)
	{
		m_type.m_fStep = smallStep;
		m_type.m_fScale = largeStep;
		m_type.m_fMin = minValue;
		m_type.m_fMax = maxValue;
	}  // Guessed: the name.
	void SetRange(float minValue, float maxValue) { m_type.m_fMin = minValue; m_type.m_fMax = maxValue; }  // Guessed: the name.

	char m_unknown4[0x4];
	const void* m_pDefaultValue; // +0x8
	Se_TDataArray<SeAttributeEnumName> m_enumNames; // +0xC
	char m_unknown24[0x8];
	Se_TDataArray<int> m_enumValues; // +0x2C
	char m_unknown44[0x8];
	SeDataType m_type; // +0x4C
	union { int m_offset; void * m_pGlobalValue; }; // +0x60
	int m_userFlags; // +0x64
	int m_arraySize; // +0x68
	int m_elementSize; // +0x6C
	int m_bitIndex; // +0x70
	int m_bitMask; // +0x74
	SeMessageBase m_message; // +0x78
	SeAttribute* m_pParent; // +0xF4
	Se_TPointerArray<SeAttribute> m_children; // +0xF8
	Se_TPointerArray<SeAttribute> m_linkedAttributes; // +0x110
	int m_unknown128; // +0x128
	SlStringT<char> m_name; // +0x12C
	SlStringT<char> m_pickerType; // +0x14C
	int m_unknown16C; // +0x16C
	unsigned int m_stateFlags; // +0x170
	void* m_pValue; // +0x174
	SlStringT<char> m_text; // +0x178
	SlStringT<char>* m_pExtraDataName; // +0x198
	char m_unknown19C[0x4]; // up to the class size 0x1A0
};
