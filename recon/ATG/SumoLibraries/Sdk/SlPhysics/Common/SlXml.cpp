// The tuning data tree. An attribute has a name, children, a text value (from a loaded file) and,
// once a setup has registered it, a typed pointer to the setup's member with its range: 1 int,
// 2 unsigned, 3 float, 4 vector, 5 bool, 6 curve, 7 group, 8 untyped. The setups' Serialise
// functions call the SlXML::Access* functions with flags 0 to build the tree (the tuning menus)
// or with flags set to read their values from a loaded tree. The loader is a minimal XML reader:
// tags ('<?..>' and '<!..>' skipped), nested elements and text values; "<name/>" adds nothing.
// Attributes and arrays come from SlPhysicsAllocator; arrays start at
// 32 entries and double.
//
// Member names are descriptive (the matched symbols name the
// functions only). Functions with register arguments on the PC are written as ordinary members or
// functions; that differs by design.
#include "SlPhysics/Common/SlXml.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCoreDataCurve.h"
#include "SlXMLAttribute.h"
#include "SlXMLFileLoader.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SlXMLFileSaver.h"
#include <malloc.h>
#include <new>
#include <stdio.h>
#include <string.h>
#include "SlCore/Common/SlDebug.h"

class SlRcListener;
namespace SlSimdMath { class SlVector4; }

namespace
{
	char g_valueBuffer[0x100];                                                              // 0x00E98ED8

	// a curve value "yscale,xmin,xmax,sample,sample,..."
	// kept: a function of the original.
	void ReadCurve(SlXMLAttribute* attribute, SlCoreDataCurve* curve)
	{
		if (attribute->m_value.GetLength() == 0)
		{
			return;
		}
		const char* text = attribute->m_value.AsChar();
		float yScale = 1.0f;
		float xMin = 0.0f;
		float xMax = 1.0f;
		int tokens = 0;
		const char* samplesText = 0;
		while (*text != '\0')
		{
			if (tokens <= 2)
			{
				float value;
				if (sscanf_s(text, "%f,", &value) == -1)
				{
					unsigned int whole;
					const int read = sscanf_s(text, "%d,", &whole);
					value = static_cast<float>(whole);
					if (read == -1)
					{
						SlDebugPrintfNoLevel("SScanF Failed DeSerialising XML Curve Type!!");
						tokens = 0;
						break;
					}
				}
				if (tokens == 0)
				{
					yScale = value;
				}
				else if (tokens == 1)
				{
					xMin = value;
				}
				else if (tokens == 2)
				{
					xMax = value;
				}
			}
			else if (tokens == 3)
			{
				samplesText = text;
			}
			++tokens;
			while (*text != ',' && *text != '\0')
			{
				++text;
			}
			if (*text == ',')
			{
				++text;
			}
		}
		const int count = tokens - 3;
		if (0 < count)
		{
			float* const samples = static_cast<float*>(_alloca(count * sizeof(float)));
			float* sample = samples;
			while (*samplesText != '\0')
			{
				sscanf_s(samplesText, "%f,", sample);
				++sample;
				while (*samplesText != ',' && *samplesText != '\0')
				{
					++samplesText;
				}
				if (*samplesText == ',')
				{
					++samplesText;
				}
			}
			curve->Initialise(static_cast<unsigned int>(count), samples);
			curve->m_fXMax = xMax;
			curve->m_fXMin = xMin;
			curve->m_fXStep = (xMax - xMin) / static_cast<float>(curve->m_count - 1);
			curve->m_fInvXStep = 1.0f / curve->m_fXStep;
			curve->m_fYScale = yScale;
		}
		attribute->m_type = SlXMLAttributeType_Curve;
		attribute->m_pData = curve;
	}
}

bool Deserialise(SlXMLAttribute* parent, const char* name, float* data, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return false;
	}
	SlXMLAttribute* const attribute = parent->FindChildConst(SlStringT<char>(name));
	if (attribute != 0)
	{
		if (attribute->m_value.GetLength() > 0)
		{
			sscanf_s(attribute->m_value.AsChar(), "%f", data);
		}
		attribute->m_type = SlXMLAttributeType_F32;
		attribute->m_min = minimum;
		attribute->m_pData = data;
		attribute->m_max = maximum;
		attribute->m_step = step;
		return true;
	}
	return false;
}

bool Deserialise(SlXMLAttribute* parent, const char* name, unsigned int* data, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return false;
	}
	SlXMLAttribute* const attribute = parent->FindChildConst(SlStringT<char>(name));
	if (attribute != 0)
	{
		if (attribute->m_value.GetLength() > 0)
		{
			sscanf_s(attribute->m_value.AsChar(), "%u", data);
		}
		attribute->m_type = SlXMLAttributeType_U32;
		attribute->m_min = minimum;
		attribute->m_pData = data;
		attribute->m_max = maximum;
		attribute->m_step = step;
		return true;
	}
	return false;
}

bool Deserialise(SlXMLAttribute* parent, const char* name, int* data, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return false;
	}
	SlXMLAttribute* const attribute = parent->FindChildConst(SlStringT<char>(name));
	if (attribute != 0)
	{
		if (attribute->m_value.GetLength() > 0)
		{
			sscanf_s(attribute->m_value.AsChar(), "%i", data);
		}
		attribute->m_type = SlXMLAttributeType_S32;
		attribute->m_min = minimum;
		attribute->m_pData = data;
		attribute->m_max = maximum;
		attribute->m_step = step;
		return true;
	}
	return false;
}

bool Deserialise(SlXMLAttribute* parent, const char* name, SlCoreDataCurve* data, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return false;
	}
	SlXMLAttribute* const attribute = parent->FindChildConst(SlStringT<char>(name));
	if (attribute != 0)
	{
		ReadCurve(attribute, data);
		attribute->m_min = minimum;
		attribute->m_max = maximum;
		attribute->m_step = step;
		return true;
	}
	return false;
}

bool Deserialise(SlXMLAttribute* parent, const char* name, SlSimdMath::SlVector4* data, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return false;
	}
	SlXMLAttribute* const attribute = parent->FindChildConst(SlStringT<char>(name));
	if (attribute != 0)
	{
		if (attribute->m_value.GetLength() > 0)
		{
			float* const xyzw = reinterpret_cast<float*>(data);
			sscanf_s(attribute->m_value.AsChar(), "%f %f %f %f", &xyzw[0], &xyzw[1], &xyzw[2], &xyzw[3]);
		}
		attribute->m_type = SlXMLAttributeType_Vector;
		attribute->m_min = minimum;
		attribute->m_pData = data;
		attribute->m_max = maximum;
		attribute->m_step = step;
		return true;
	}
	return false;
}

void SlXMLFileSaver::WriteString(const char* text)
{
	const unsigned int length = static_cast<unsigned int>(strlen(text));
	if (m_pBuffer == 0)
	{
		m_totalLength += length;
		return;
	}
	memcpy(m_pBuffer + m_writePosition, text, length);
	m_writePosition += length;
}

void SaveString(SlXMLFileSaver& saver, void* data)
{
	saver.WriteString(static_cast<const SlStringT<char> *>(data)->AsChar());
}

// the savers write one number as its text
void SaveS32(SlXMLFileSaver& saver, void* data)
{
	sprintf_s(g_valueBuffer, sizeof(g_valueBuffer), "%i", *static_cast<const int*>(data));
	saver.WriteString(g_valueBuffer);
}

void SaveU32(SlXMLFileSaver& saver, void* data)
{
	sprintf_s(g_valueBuffer, sizeof(g_valueBuffer), "%u", *static_cast<const unsigned int*>(data));
	saver.WriteString(g_valueBuffer);
}

void SaveF32(SlXMLFileSaver& saver, void* data)
{
	sprintf_s(g_valueBuffer, sizeof(g_valueBuffer), "%.8f", *static_cast<const float*>(data));
	saver.WriteString(g_valueBuffer);
}

// the savers write a vector as "x y z w" and a curve as "yscale,xmin,xmax" and ",sample" per sample
void SaveVector(SlXMLFileSaver& saver, void* data)
{
	const float* const xyzw = static_cast<const float*>(data);
	sprintf_s(g_valueBuffer, sizeof(g_valueBuffer), "%.8f %.8f %.8f %.8f", xyzw[0], xyzw[1], xyzw[2], xyzw[3]);
	saver.WriteString(g_valueBuffer);
}

void SaveCurve(SlXMLFileSaver& saver, void* data)
{
	const SlCoreDataCurve* const curve = static_cast<const SlCoreDataCurve*>(data);
	sprintf_s(g_valueBuffer, sizeof(g_valueBuffer), "%.8f,%.8f,%.8f", curve->m_fYScale, curve->m_fXMin, curve->m_fXMax);
	saver.WriteString(g_valueBuffer);
	for (unsigned int i = 0; i < curve->m_count; ++i)
	{
		sprintf_s(g_valueBuffer, sizeof(g_valueBuffer), ",%.8f", curve->m_pSamples[i]);
		saver.WriteString(g_valueBuffer);
	}
}

// the savers in one table; nothing reads it.
extern void (* const g_SlXml_Savers[6])(SlXMLFileSaver&, void*) = { &SaveString, &SaveS32, &SaveU32, &SaveF32, &SaveVector, &SaveCurve };

SlXMLAttribute::SlXMLAttribute()
{
	m_min = 0.0f;
	m_max = 0.0f;
	m_type = SlXMLAttributeType_Unset;
	m_step = 0.0f;
	m_pData = 0;
	m_active = 1;
	m_pLinked = 0;
}

SlXMLAttribute::SlXMLAttribute(const SlStringT<char>& name)
	: m_name(name)
{
	m_min = 0.0f;
	m_max = 0.0f;
	m_pData = 0;
	m_step = 0.0f;
	m_pLinked = 0;
	m_type = SlXMLAttributeType_Unset;
	m_active = 1;
}

SlXMLAttribute::~SlXMLAttribute()
{
	for (unsigned int i = 0; i < m_children.m_count; ++i)
	{
		SlPhysicsAllocator::Destruct(m_children[i]);
	}
}

// empty in the final build (callers reach the shared empty body 0x0079C370)
void SlXMLAttribute::UnexposeVariables(SlRcListener*, unsigned int)
{
}

SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(int* data, const SlStringT<char>& name, int minimum, int maximum)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_min = static_cast<float>(minimum);
	child->m_pData = data;
	child->m_type = SlXMLAttributeType_S32;
	child->m_max = static_cast<float>(maximum);
	child->m_step = 1.0f;
	m_children.Append(child);
	return child;
}

SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(unsigned int* data, const SlStringT<char>& name, unsigned int minimum, unsigned int maximum)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_pData = data;
	child->m_type = SlXMLAttributeType_U32;
	child->m_min = static_cast<float>(minimum);
	child->m_max = static_cast<float>(maximum);
	child->m_step = 1.0f;
	m_children.Append(child);
	return child;
}

SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(float* data, const SlStringT<char>& name, float minimum, float maximum, float step)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_min = minimum;
	child->m_max = maximum;
	child->m_pData = data;
	child->m_step = step;
	child->m_type = SlXMLAttributeType_F32;
	m_children.Append(child);
	return child;
}

SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(SlSimdMath::SlVector4* data, const SlStringT<char>& name, float minimum, float maximum, float step)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_min = minimum;
	child->m_max = maximum;
	child->m_pData = data;
	child->m_step = step;
	child->m_type = SlXMLAttributeType_Vector;
	m_children.Append(child);
	return child;
}

SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(SlCoreDataCurve* data, const SlStringT<char>& name, float minimum, float maximum, float step)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_min = minimum;
	child->m_max = maximum;
	child->m_pData = data;
	child->m_step = step;
	child->m_type = SlXMLAttributeType_Curve;
	m_children.Append(child);
	return child;
}

// a group (no data)
SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(const SlStringT<char>& name)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_pData = 0;
	child->m_type = SlXMLAttributeType_Group;
	m_children.Append(child);
	return child;
}

// a bool: an unsigned word ranged 0..1
SlXMLAttribute* SlXMLAttribute::CreateChildAttribute(unsigned int* data, const SlStringT<char>& name)
{
	SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>(name);
	child->m_min = 0.0f;
	child->m_max = 1.0f;
	child->m_pData = data;
	child->m_step = 1.0f;
	child->m_type = SlXMLAttributeType_Bool;
	m_children.Append(child);
	return child;
}

SlXMLAttribute* SlXMLAttribute::FindChild(const SlStringT<char>& name)
{
	return FindChildConst(name);
}

// the first child with the name (case insensitive)
SlXMLAttribute* SlXMLAttribute::FindChildConst(const SlStringT<char>& name) const
{
	SlXMLAttribute* found = 0;
	for (unsigned int i = 0; i < m_children.m_count && found == 0; ++i)
	{
		if (name.CompareCaseInsensitive(m_children[i]->m_name.AsChar()))
		{
			found = m_children[i];
		}
	}
	return found;
}

// a child with the name, else the first match in each child's subtree
SlXMLAttribute* SlXMLAttribute::FindChildRecurse(const SlStringT<char>& name)
{
	SlXMLAttribute* const direct = FindChildConst(name);
	if (direct != 0)
	{
		return direct;
	}
	for (unsigned int i = 0; i < m_children.m_count; ++i)
	{
		SlXMLAttribute* const found = m_children[i]->FindChildRecurse(name);
		if (found != 0)
		{
			return found;
		}
	}
	return 0;
}
// Walks the children: those with children of their own are walked in turn, a leaf of an unknown
// type is reported.
void SlXMLAttribute::ExposeChildren(SlRcListener* listener, void*, void* callback, void* context)
{
	for (int i = 0; i < static_cast<int>(m_children.m_count); ++i)
	{
		SlXMLAttribute* const child = m_children[i];
		if (child->m_children.m_count == 0)
		{
			switch (child->m_type)
			{
			case SlXMLAttributeType_S32:
			case SlXMLAttributeType_U32:
			case SlXMLAttributeType_F32:
			case SlXMLAttributeType_Vector:
			case SlXMLAttributeType_Bool:
			case SlXMLAttributeType_Curve:
			case SlXMLAttributeType_Group:
				break;
			default:
				printf("Unknown XML Type!\n");
				break;
			}
		}
		else
		{
			child->ExposeChildren(listener, 0, callback, context);
		}
	}
}

int SlXMLAttribute::ExposeVariabes(SlRcListener* listener, void*, void* callback, void* context, unsigned int)
{
	if (listener != 0)
	{
		ExposeChildren(listener, 0, callback, context);
	}
	return 0;
}

SlXMLFileLoader::SlXMLFileLoader()
{
	m_pData = 0;
	m_size = 0;
	m_position = 0;
}

SlXMLFileLoader::SlXMLFileLoader(const unsigned char* data, unsigned int size)
{
	LoadFile(data, size);
}

SlXMLFileLoader::~SlXMLFileLoader()
{
	for (unsigned int i = 0; i < m_roots.m_count; ++i)
	{
		SlPhysicsAllocator::Destruct(m_roots[i]);
	}
}

// a root with the name, else (with "recurse") a child or descendant of a root
SlXMLAttribute* SlXMLFileLoader::FindAttribute(const char* name, unsigned int recurse)
{
	const SlStringT<char> text(name);
	for (unsigned int i = 0; i < m_roots.m_count; ++i)
	{
		if (m_roots[i]->m_name.CompareCaseInsensitive(name))
		{
			return m_roots[i];
		}
	}
	if (recurse != 0)
	{
		for (unsigned int i = 0; i < m_roots.m_count; ++i)
		{
			SlXMLAttribute* found = m_roots[i]->FindChildConst(text);
			if (found != 0)
			{
				return found;
			}
			found = m_roots[i]->FindChildRecurse(text);
			if (found != 0)
			{
				return found;
			}
		}
	}
	return 0;
}

void SlXMLFileLoader::LoadFile(const unsigned char* data, unsigned int size)
{
	m_pData = data;
	m_size = size;
	m_position = 0;
	while (ReadAttributeName())
	{
		SlXMLAttribute* const root = SlPhysicsAllocator::Construct<SlXMLAttribute>();
		Parse(root, 0);
		m_roots.Append(root);
	}
}

// up to count bytes of the file copied out, clipped at its end; the count copied
unsigned int SlXMLFileLoader::ReadBytes(unsigned char* buffer, unsigned int count)
{
	if (m_position + count >= m_size)
	{
		count -= m_position + count - m_size;
	}
	memcpy(buffer, m_pData + m_position, count);
	m_position += count;
	return count;
}

// the next tag's text between '<' and '>', skipping "<?...>" and "<!...>"; false when the file ends
// before the tag is closed
bool SlXMLFileLoader::ReadAttributeName()
{
	bool closed;
	for (;;)
	{
		m_tag.Empty();
		unsigned char c;
		ReadBytes(&c, 1);
		bool more = m_position < m_size;
		closed = c == '<';
		while (more && c != '<')
		{
			ReadBytes(&c, 1);
			more = m_position < m_size;
			closed = c == '<';
		}
		if (closed)
		{
			ReadBytes(&c, 1);
			more = m_position < m_size;
			closed = c == '<';
			while (more && !closed)
			{
				const char text[2] = { c, 0 };
				SlStringT<char>::IntConcat(m_tag, text, 1);
				ReadBytes(&c, 1);
				more = m_position < m_size;
				closed = c == '>';
			}
		}
		// processing instructions (<?...?>) and comments (<!...>) are skipped
		if (!(m_tag.GetLength() > 0 && (m_tag.AsChar()[0] == '?' || m_tag.AsChar()[0] == '!')))
		{
			return closed;
		}
	}
}

// the text before the next tag (leading blanks skipped); the position stays on the '<'
bool SlXMLFileLoader::ReadValue()
{
	bool found;
	for (;;)
	{
		m_value.Empty();
		bool started = false;
		unsigned char c;
		ReadBytes(&c, 1);
		bool more = m_position < m_size;
		found = c == '<';
		while (more && !found)
		{
			if (c >= '!' || started)
			{
				if (c != '<')
				{
					started = true;
					SlStringT<char>::IntConcat(m_value, reinterpret_cast<const char*>(&c), 1);
				}
			}
			ReadBytes(&c, 1);
			more = m_position < m_size;
			found = c == '<';
		}
		if (found)
		{
			int position = static_cast<int>(m_position) - 1;
			if (position < 0)
			{
				position = 0;
			}
			else if (static_cast<int>(m_size) < position)
			{
				position = static_cast<int>(m_size);
			}
			m_position = static_cast<unsigned int>(position);
		}
		if (m_value.m_uLength == 0 || (m_value.m_pData[0] != '?' && m_value.m_pData[0] != '!'))
		{
			return found && m_value.GetLength() != 0;
		}
	}
}

// an element: its name is the tag just read; then either a text value and the closing tag, or
// child elements up to the closing tag (false when a closing tag ends the parent instead)
bool SlXMLFileLoader::Parse(SlXMLAttribute* attribute, unsigned int depth)
{
	attribute->m_name = m_tag;
	if (ReadValue())
	{
		attribute->m_value = m_value;
		ReadAttributeName();
		return true;
	}
	bool more = ReadAttributeName();
	while (more)
	{
		if (m_tag.AsChar()[0] == '/')
		{
			return false;
		}
		const int last = static_cast<int>(m_tag.GetLength()) - 1;
		if (last < 0 || m_tag.AsChar()[last] != '/')
		{
			SlXMLAttribute* const child = SlPhysicsAllocator::Construct<SlXMLAttribute>();
			attribute->m_children.Append(child);
			Parse(child, depth);
			++depth;
		}
		more = ReadAttributeName();
	}
	return true;
}

void SlXML::AccessF32(SlXMLAttribute* parent, const char* name, float* data, unsigned int flags, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return;
	}
	if (flags != 0)
	{
		Deserialise(parent, name, data, minimum, maximum, step);
		return;
	}
	parent->CreateChildAttribute(data, SlStringT<char>(name), minimum, maximum, step);
}

void SlXML::AccessU32(SlXMLAttribute* parent, const char* name, unsigned int* data, unsigned int flags, int minimum, int maximum)
{
	if (parent == 0)
	{
		return;
	}
	if (flags != 0)
	{
		Deserialise(parent, name, data, static_cast<float>(minimum), static_cast<float>(maximum), 1.0f);
		return;
	}
	parent->CreateChildAttribute(data, SlStringT<char>(name), static_cast<unsigned int>(minimum), static_cast<unsigned int>(maximum));
}

void SlXML::AccessS32(SlXMLAttribute* parent, const char* name, int* data, unsigned int flags, int minimum, int maximum)
{
	if (parent == 0)
	{
		return;
	}
	if (flags != 0)
	{
		Deserialise(parent, name, data, static_cast<float>(minimum), static_cast<float>(maximum), 1.0f);
		return;
	}
	parent->CreateChildAttribute(data, SlStringT<char>(name), minimum, maximum);
}

void SlXML::AccessGap(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	if (flags == 0)
	{
		parent->CreateChildAttribute(SlStringT<char>(name));
	}
}

void SlXML::AccessBool(SlXMLAttribute* parent, const char* name, unsigned int* data, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	if (flags != 0)
	{
		Deserialise(parent, name, data, 0.0f, 1.0f, 1.0f);
		return;
	}
	parent->CreateChildAttribute(data, SlStringT<char>(name));
}

void SlXML::AccessCurve(SlXMLAttribute* parent, const char* name, SlCoreDataCurve* data, unsigned int flags, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return;
	}
	if (flags != 0)
	{
		Deserialise(parent, name, data, minimum, maximum, step);
		return;
	}
	parent->CreateChildAttribute(data, SlStringT<char>(name), minimum, maximum, step);
}

void SlXML::AccessVector(SlXMLAttribute* parent, const char* name, SlSimdMath::SlVector4* data, unsigned int flags, float minimum, float maximum, float step)
{
	if (parent == 0)
	{
		return;
	}
	if (flags != 0)
	{
		Deserialise(parent, name, data, minimum, maximum, step);
		return;
	}
	parent->CreateChildAttribute(data, SlStringT<char>(name), minimum, maximum, step);
}

// a group: created (flags 0), or found among the children (or, with "recurse", the subtree)
SlXMLAttribute* SlXML::AccessAttribute(SlXMLAttribute* parent, const char* name, unsigned int flags, unsigned int recurse)
{
	if (parent == 0)
	{
		return 0;
	}
	if (flags != 0)
	{
		const SlStringT<char> text(name);
		if (recurse != 0)
		{
			return parent->FindChildRecurse(text);
		}
		return parent->FindChildConst(text);
	}
	return parent->CreateChildAttribute(SlStringT<char>(name));
}

void SlXML::MarkInactive(SlXMLAttribute* attribute)
{
	attribute->m_active = 0;
	for (int i = 0; i < static_cast<int>(attribute->m_children.m_count); ++i)
	{
		MarkInactive(attribute->m_children[i]);
	}
}

// the target's children stay active where both trees have the same path, else they go inactive
void SlXML::MarkOverriddenNodes(const SlXMLAttribute* first, const SlXMLAttribute* second, SlXMLAttribute* target)
{
	if (first == 0 || second == 0 || target == 0)
	{
		target->m_active = 0;
		for (int i = 0; i < static_cast<int>(target->m_children.m_count); ++i)
		{
			MarkInactive(target->m_children[i]);
		}
		return;
	}
	for (int i = 0; i < static_cast<int>(target->m_children.m_count); ++i)
	{
		SlXMLAttribute* const child = target->m_children[i];
		const SlXMLAttribute* const inFirst = first->FindChildConst(child->m_name);
		if (inFirst != 0)
		{
			const SlXMLAttribute* const inSecond = second->FindChildConst(inFirst->m_name);
			if (inSecond == 0)
			{
				MarkInactive(child);
			}
			else
			{
				MarkOverriddenNodes(inFirst, inSecond, child);
			}
		}
	}
}

// each node of "tree" points at the node with the same path in "source"
void SlXML::LinkTree(const SlXMLAttribute* source, SlXMLAttribute* tree)
{
	if (source == 0 || tree == 0)
	{
		return;
	}
	for (int i = 0; i < static_cast<int>(tree->m_children.m_count); ++i)
	{
		SlXMLAttribute* const child = tree->m_children[i];
		SlXMLAttribute* const match = source->FindChildConst(child->m_name);
		if (match != 0)
		{
			child->m_pLinked = match;
			LinkTree(match, child);
		}
	}
}

// the out-of-line reserve of the attribute pointer arrays
void SlXMLAttributeArray_Reserve(SlCoreArray<SlXMLAttribute*>* array, unsigned int capacity)
{
	array->Reserve(capacity);
}
