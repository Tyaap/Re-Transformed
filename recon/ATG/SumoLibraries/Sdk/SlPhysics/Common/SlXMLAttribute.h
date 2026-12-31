#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

class SlCoreDataCurve;
class SlRcListener;
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour). The kind of value an XML attribute exposes through m_pData, in m_type (String and Unset have none).
enum SlXMLAttributeType
{
	SlXMLAttributeType_String = 0,  // PcControllerSetup stores it before it points m_pData at a string
	SlXMLAttributeType_S32 = 1,
	SlXMLAttributeType_U32 = 2,
	SlXMLAttributeType_F32 = 3,
	SlXMLAttributeType_Vector = 4,
	SlXMLAttributeType_Bool = 5,
	SlXMLAttributeType_Curve = 6,
	SlXMLAttributeType_Group = 7,
	SlXMLAttributeType_Unset = 8,  // the constructors
};

class SlXMLAttribute
{
public:
	SlXMLAttribute();
	void UnexposeVariables(SlRcListener*, unsigned int);
	SlXMLAttribute(const SlStringT<char>& name);  // 0x00429700
	~SlXMLAttribute();  // 0x00429770
	SlXMLAttribute* CreateChildAttribute(int* data, const SlStringT<char>& name, int minimum, int maximum);  // 0x00429830
	SlXMLAttribute* CreateChildAttribute(unsigned int* data, const SlStringT<char>& name, unsigned int minimum, unsigned int maximum);  // 0x004298D0
	SlXMLAttribute* CreateChildAttribute(float* data, const SlStringT<char>& name, float minimum, float maximum, float step);  // 0x00429990
	SlXMLAttribute* CreateChildAttribute(SlSimdMath::SlVector4* data, const SlStringT<char>& name, float minimum, float maximum, float step);  // 0x00429A30
	SlXMLAttribute* CreateChildAttribute(SlCoreDataCurve* data, const SlStringT<char>& name, float minimum, float maximum, float step);  // 0x00429AD0
	SlXMLAttribute* CreateChildAttribute(const SlStringT<char>& name);  // 0x00429B70
	SlXMLAttribute* CreateChildAttribute(unsigned int* data, const SlStringT<char>& name);  // 0x00429C00
	SlXMLAttribute* FindChild(const SlStringT<char>& name);  // 0x00429E60
	SlXMLAttribute* FindChildConst(const SlStringT<char>& name) const;  // 0x00429E80
	SlXMLAttribute* FindChildRecurse(const SlStringT<char>& name);  // 0x00429ED0
	void RecurseExposeVariabes(SlRcListener*, void*, void (*)(void*), void*);  // 0x00429F50
	int ExposeVariabes(SlRcListener*, void*, void (*)(void*), void*, unsigned int);  // 0x00429FD0

	SlStringT<char> m_name; // +0x0
	SlCoreArray<SlXMLAttribute*> m_children; // +0x20
	SlStringT<char> m_value; // +0x2C
	SlXMLAttributeType m_type; // +0x4C
	void* m_pData; // +0x50
	float m_min; // +0x54
	float m_max; // +0x58
	float m_step; // +0x5C
	int m_active; // +0x60
	SlXMLAttribute* m_pLinked; // +0x64
};
