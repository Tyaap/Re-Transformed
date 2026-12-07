#include "SeCore/Common/SeNodeBase_ExtraData.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeApp.h"
#include "SeAttribute.h"

#include "SeNodeBase.h"
#include "SlMemory/Common/SlMemory.h"
#include <string.h>
#include <stdio.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeBaseClass.h"

class SeMenu;

SeExtraData::~SeExtraData()
{
	if (m_pValue != 0)
	{
		::operator delete[](m_pValue);
	}
	if (m_pName != 0)
	{
		delete[] m_pName;
	}
	if (m_pClassName != 0)
	{
		delete[] m_pClassName;
	}

	if ((m_flags & kExtraDataFlag_ObjectNotOwned) == 0)
	{
		delete m_pOwnedObject;
	}
}

SeManagerBase* SeExtraData::GetManager() const
{
	SeManagerBase* const* const managerHandle = m_SE_RTTI.m_ppManager;
	if (managerHandle != 0 && *managerHandle != 0)
	{
		return *managerHandle;
	}
	return 0;
}

char* SeExtraData::GetClassName() const
{
	return const_cast<char*>(GetSE_RTTIPtr()->m_pName);
}

int SeExtraData::GetClassNameIdHash()
{
	return GetSE_RTTIPtr()->m_classId;
}

const unsigned int& SeExtraData::GetClassId()
{
	return GetSE_RTTIPtr()->m_classId;
}

int SeExtraData::GetClassShowInEditor() const
{
	return GetSE_RTTIPtr()->m_classShowInEditor;
}

int SeExtraData::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

int SeExtraData::GetNodeNameIsAFilename() const
{
	return GetSE_RTTIPtr()->m_nodeNameIsAFilename;
}

int SeExtraData::DerivesFrom(const SE_RTTI& rtti) const
{
	return SeApp::ms_pSingleton->RTTIDerivesFrom(*static_cast<const SE_RTTI*>(GetSE_RTTIPtr()), rtti);
}

int SeExtraData::DerivesFrom(const unsigned int& classId) const
{
	for (const SE_RTTI* rtti = GetSE_RTTIPtr(); rtti != 0; rtti = rtti->m_pParent)
	{
		if (rtti->m_classId == classId)
		{
			return 1;
		}
	}
	return 0;
}

int SeExtraData::DerivesFrom(const char* className) const
{
	return static_cast<const SE_RTTI*>(GetSE_RTTIPtr())->DerivesFrom(className);
}

int SeExtraData::IsA(const SE_RTTI& rtti) const
{
	return static_cast<const SE_RTTI*>(GetSE_RTTIPtr())->IsA(rtti);
}

unsigned int SeExtraData::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeExtraData::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Another extra data's value bytes copied over this one's when both are of the same type (the
// low byte of m_attributeFlags), the same size, and this one is not locked (m_flags bit 0x4).
void SeExtraData::CopyDataFrom(const SeExtraData* other)
{
	if (other == this || (static_cast<unsigned char>(m_flags) & 4) != 0)
	{
		return;
	}
	if ((other->m_attributeFlags & 0xFF) != (m_attributeFlags & 0xFF))
	{
		return;
	}
	const unsigned int size = other->m_size;
	const void* const data = other->m_pValue;
	if (size == m_size && data != 0 && size != 0 && m_pValue != data)
	{
		memcpy(m_pValue, data, size);
	}
}

// Extra data made from an attribute: a copy of the attribute's default value, under its name.
// a block holding the hash of a text, then the text (inline: no copy)
inline void SeExtraData::SetName(const char* text)
{
	if (m_pName != 0)
	{
		delete[] m_pName;
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	SeHashedText* const block = static_cast<SeHashedText*>(g_pGlobalAllocator->Alloc(strlen(text) + 5, 4, 1, 0));
	sprintf(block->m_text, "%s", text);
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = text; *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	block->m_hash = hash;
	m_pName = block;
}

// a block holding the hash of a text, then the text (inline: no copy)
inline void SeExtraData::SetClassName(const char* text)
{
	if (m_pClassName != 0)
	{
		delete[] m_pClassName;
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	SeHashedText* const block = static_cast<SeHashedText*>(g_pGlobalAllocator->Alloc(strlen(text) + 5, 4, 1, 0));
	sprintf(block->m_text, "%s", text);
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = text; *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	block->m_hash = hash;
	m_pClassName = block;
}

SeExtraData::SeExtraData(const SlStringT<char>& name, unsigned int attributeFlags, unsigned int size, const void* initial, unsigned int flags)
{
	m_unknown4 = 0;
	m_pName = 0;
	m_unknown14 = 0;
	m_flags = 0;
	m_pOwnedObject = 0;
	m_unknown3C = 0;
	m_attributeFlags = attributeFlags;
	const char* const text = name.AsChar();
	if (text != 0)
	{
		SetName(text);
	}
	SetClassName("SeExtraData");
	m_objectSize = 0x40;
	m_size = size;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const data = g_pGlobalAllocator->Alloc(size, 0x10, 1, 0);
	m_pValue = data;
	if (initial == 0)
	{
		memset(m_pValue, 0, m_size);
	}
	else
	{
		memcpy(m_pValue, initial, m_size);
	}
	m_flags = flags;
}

// the entry linked on at the end of the list
void SeNodeBase::AddExtraDataTail(SeExtraData* data)
{
	if (data == 0)
	{
		return;
	}
	SeExtraData* last = 0;
	for (SeExtraData* extraData = m_pExtraData; extraData != 0; extraData = extraData->m_pNext)
	{
		last = extraData;
	}
	if (last != 0)
	{
		last->m_pNext = data;
		return;
	}
	m_pExtraData = data;
}

// the entry whose name hashes to hash (an entry without a name counts as hash 0), or 0
SeExtraData* SeNodeBase::FindExtraData(unsigned int hash)
{
	for (SeExtraData* extraData = m_pExtraData; extraData != 0; extraData = extraData->m_pNext)
	{
		if ((extraData->m_pName != 0 ? extraData->m_pName->m_hash : 0) == hash)
		{
			return extraData;
		}
	}
	return 0;
}

void SeNodeBase::RemoveAllExtraData()
{
	SeExtraData* extraData = m_pExtraData;
	while (extraData != 0)
	{
		SeExtraData* const next = extraData->m_pNext;
		delete extraData;
		extraData = next;
	}

	m_pExtraData = 0;
}

// A node's stored attributes: those of its classes (base class first) that keep their value
// in extra data get a block on the node, unless they are not per-node.

void SeAttribute::CollectStoredAttributes(Se_TPointerArray<SeAttribute >* list)
{
	if ((m_type.m_uType & kAttributeFlag_Stored) != 0 && (m_type.m_uType & kAttributeTypeMask) != kAttributeType_Group)
	{
		list->Add(this);
	}
	for (unsigned int i = 0; i < m_children.GetSize(); ++i)
	{
		m_children[i]->CollectStoredAttributes(list);
	}
}

void SeNodeBase_CreateStoredExtraData(SeNodeBase* node)
{
	if (node == 0)
	{
		return;
	}
	const SE_RTTI* chain[20];
	int depth = 0;
	for (const SE_RTTI* rtti = node->GetSE_RTTIPtr(); rtti != 0; rtti = rtti->m_pParent)
	{
		chain[depth] = rtti;
		++depth;
	}
	Se_TPointerArray<SeAttribute > list;
	while (--depth >= 0)
	{
		const_cast<SE_RTTI*>(chain[depth])->m_attributes.CollectStoredAttributes(&list);
	}
	for (unsigned int i = 0; i < list.GetSize(); ++i)
	{
		SeAttribute* const attribute = list[i];
		if ((attribute->m_type.m_uType & kAttributeFlag_NotPerNode) != 0)
		{
			continue;
		}
		SeExtraData* data = node->FindExtraData(attribute->m_name.GetHash());
		if (data == 0)
		{
			data = new SeExtraData(attribute->m_name, attribute->m_type.m_uType, attribute->m_elementSize, attribute->m_pDefaultValue, 0);
			if ((attribute->m_type.m_uType & kAttributeFlag_Unsaved) != 0)
			{
				data->m_flags |= kExtraDataFlag_Unsaved;
			}
			node->AddExtraDataTail(data);
			if (data == 0)
			{
				continue;
			}
		}
		data->SetAttribute(attribute);
		data->m_flags |= kExtraDataFlag_ObjectNotOwned;
	}
}

SE_RTTI* SeExtraData::GetSE_RTTI() const
{
	return &SeExtraData::m_SE_RTTI;
}

SE_RTTI* SeExtraData::GetSE_RTTIPtr() const
{
	return &SeExtraData::m_SE_RTTI;
}

int SeExtraData::OnCreatedObjectFromFile()
{
	return 1;
}

void SeExtraData::OnUpdate()
{
}

void SeExtraData::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00707470 folded into SeNodeBase::GetFileClassSize on PC (identical code)
unsigned int SeExtraData::GetClassSize() const
{
	return m_objectSize;
}

// 0x0075B850 (folded on PC with the other empty functions)
void SeExtraData::OnReset()
{
}
