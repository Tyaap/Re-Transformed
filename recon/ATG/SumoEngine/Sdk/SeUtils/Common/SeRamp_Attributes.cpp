// The editor attributes of the ramp definitions: their class information (the "Gfx" category, the tree icons),
// then a serialised array (type 0x20017, edited through the node) per ramp: the positions and the values (the
// vector ramp's values are at another offset) with their count and element size word, and the allocator and
// free functions the loader uses (g_SeSceneGraphCacheHeapAllocator's low allocation and free hooks). Members
// are reached by offset.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeDefinitionRampNode.h"
#include "SeUtils/Common/SeRamp.h"

#include "SlFile/Common/SlHeapAllocator.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeGlobalNodeStateDirtyFlags_v2.h"

class SeMenu;

namespace
{
	const char* const kRampIcon = "Icons\\TreeIcons\\SumoEngine\\SeDefinitionRampNode.bmp";
}

void SeDefinitionRampNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	m_SE_RTTI.m_pszIcon = kRampIcon;
	m_SE_RTTI.m_pszOpenIcon = kRampIcon;
	SeAttribute* const positions = attributes->AddChild("SerialisePositions", SeDataType(0x20017, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	positions->SetAttributePointer(this);
	positions->AddChild("CountAndSize", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_count, 4, -1, -1, 0);
	positions->AddChild("DataPtr", SeDataType(0x20018, 0, 0x7FFFFFFF), &m_ramp.m_pPositions, 1, -1, -1, 0);
	positions->AddChild("AllocPtr", SeDataType(0x20019, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pAllocLow), 1, -1, -1, 0);
	positions->AddChild("FreePtr", SeDataType(0x2001A, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pFree), 1, -1, -1, 0);
	SeAttribute* const values = attributes->AddChild("SerialiseValues", SeDataType(0x20017, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	values->SetAttributePointer(this);
	values->AddChild("CountAndSize", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_count, 4, -1, -1, 0);
	values->AddChild("DataPtr", SeDataType(0x20018, 0, 0x7FFFFFFF), &m_ramp.m_pValues, 1, -1, -1, 0);
	values->AddChild("AllocPtr", SeDataType(0x20019, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pAllocLow), 1, -1, -1, 0);
	values->AddChild("FreePtr", SeDataType(0x2001A, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pFree), 1, -1, -1, 0);
}

void SeDefinitionRampNodeVector4::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	m_SE_RTTI.m_pszIcon = kRampIcon;
	m_SE_RTTI.m_pszOpenIcon = kRampIcon;
	attributes->AddChild("RampElementCount", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_count, 1, -1, -1, 0);
	SeAttribute* const positions = attributes->AddChild("SerialisePositions", SeDataType(0x20017, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	positions->SetAttributePointer(this);
	positions->AddChild("CountAndSize", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_positions.m_size, 16, -1, -1, 0);
	positions->AddChild("DataPtr", SeDataType(0x20018, 0, 0x7FFFFFFF), &m_ramp.m_positions.m_pData, 1, -1, -1, 0);
	positions->AddChild("CountB", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_positions.m_capacity, 1, -1, -1, 0);
	positions->AddChild("AllocPtr", SeDataType(0x20019, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pAllocLow), 1, -1, -1, 0);
	positions->AddChild("FreePtr", SeDataType(0x2001A, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pFree), 1, -1, -1, 0);
	SeAttribute* const values = attributes->AddChild("SerialiseValues", SeDataType(0x20017, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	values->SetAttributePointer(this);
	values->AddChild("CountAndSize", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_values.m_size, 16, -1, -1, 0);
	values->AddChild("DataPtr", SeDataType(0x20018, 0, 0x7FFFFFFF), &m_ramp.m_values.m_pData, 1, -1, -1, 0);
	values->AddChild("CountB", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_ramp.m_values.m_capacity, 1, -1, -1, 0);
	values->AddChild("AllocPtr", SeDataType(0x20019, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pAllocLow), 1, -1, -1, 0);
	values->AddChild("FreePtr", SeDataType(0x2001A, 0, 0x7FFFFFFF), reinterpret_cast<void*>(g_SeSceneGraphCacheHeapAllocator.m_pFree), 1, -1, -1, 0);
}
