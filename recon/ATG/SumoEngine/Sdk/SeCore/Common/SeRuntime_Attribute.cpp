// A runtime attribute is a child attribute whose type gets kAttributeFlag_Stored, with no
// data, no limits and no message.
#include "SeAttribute.h"
#include "SeNodeBase.h"
#include "SeNodeBase_ExtraData.h"
#include "SeRTTI.h"
#include "SlCore/Common/MemAllocNew.h"

SeAttribute* SeAttribute::AddChildRuntimeAttribute(const SlStringT<char>& name, SeDataType type)
{
	type.m_uType |= kAttributeFlag_Stored;
	return AddChild(name, type, 0, -1, -1, 0xFFFFFFFF, 0);
}

// A node's stored attributes: those of its classes (base class first) that keep their value
// in extra data get a block on the node, unless they are not per-node.
void SeAttribute::FindAllRuntimeAttributes(Se_TPointerArray<SeAttribute>* list)
{
	if ((m_type.m_uType & kAttributeFlag_Stored) != 0 && (m_type.m_uType & kAttributeTypeMask) != kAttributeType_Group)
	{
		list->Add(this);
	}
	for (unsigned int i = 0; i < m_children.GetSize(); ++i)
	{
		m_children[i]->FindAllRuntimeAttributes(list);
	}
}

void SeAttribute_PopulateRuntimeAttributes(SeNodeBase* node)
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
	Se_TPointerArray<SeAttribute> list;
	while (--depth >= 0)
	{
		const_cast<SE_RTTI*>(chain[depth])->m_attributes.FindAllRuntimeAttributes(&list);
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
