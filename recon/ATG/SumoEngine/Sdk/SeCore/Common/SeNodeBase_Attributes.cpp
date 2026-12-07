// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).
#include "SeCore/Common/SeRTTI.h"
#include "SeAttribute.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"

class SeMenu;

// OnCreatedObjectFromFile: a node loaded from a file creates its objects (OnCreateObjects) and, if it takes
// part in the update (flag 0x8000), is marked dirty.

int SeNodeBase::OnCreatedObjectFromFile()
{
	OnCreateObjects();
	if ((m_nodeFlags & SeNodeBaseFlag_InGraph) != 0)
	{
		const unsigned int bit = m_cacheIndex;
		SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[bit >> 5] |= 1u << (bit & 0x1F);
	}
	return 1;
}

void SeNodeBase::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("m_uiBaseFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_nodeFlags, 1, -1, 0x8300B7, 0);
	attributes->AddChild("m_pcUidName", SeDataType(2, 0, 0x7FFFFFFF), &m_pName, 1, -1, -1, 0);
	attributes->AddChild("m_pcTag", SeDataType(20, 0, 0x7FFFFFFF), &m_pTag, 1, -1, -1, 0);
	attributes->AddChild("FromFile", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 7, -1, 0);
	attributes->AddChild("m_uiRefCount", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_refCount, 1, -1, -1, 0);
	attributes->AddChild("Enabled", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 0, -1, 0);
	attributes->AddChild("EnableRender", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 1, -1, 0);
	attributes->AddChild("EnableUpdate", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 2, -1, 0);
	attributes->AddChild("EnableRenderDebug", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 3, -1, 0);
	attributes->AddChild("DisableThisRender", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 4, -1, 0);
	attributes->AddChild("DisableThisUpdate", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 5, -1, 0);
	attributes->AddChild("NeedsToBeResolved", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_nodeFlags, 1, 28, -1, 0);
	SeMessageBase message;
	attributes->AddChild("Forced Test Trigger Messages", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	message.m_group = 1;
	message.m_id = SeMessageId_Trigger;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Trigger", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	message.m_group = 1;
	message.m_id = SeMessageId_Reset;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Reset", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
}
