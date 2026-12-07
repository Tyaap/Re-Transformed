// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeRender/Common/SeDecal_Attributes.h"
#include "SeRender/Common/SeDecal.h"

#include "SeRender/Common/SeMaterial.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SlSceneManager/Common/SlSceneEntity.h"

class SeMenu;

SeDecalManager* SeDecalManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3B0 (the decal manager)

void SeDecalData::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("Normal_Cull", SeDataType(2055, 0, 0x7FFFFFFF), &m_normalCull, 1, -1, -1, 0);
	child1->m_type.m_fMin = -1.0f;
	child1->m_type.m_fMax = 1.0f;
	SeAttribute* const child2 = attributes->AddChild("Normal_Alpha_Fade", SeDataType(2055, 0, 0x7FFFFFFF), &m_normalAlphaFade, 1, -1, -1, 0);
	child2->m_type.m_fMin = -1.0f;
	child2->m_type.m_fMax = 1.0f;
}

void SeInstanceDecalNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu* menu)
{
	SeDecalData::OnRegisterAttributes(attributes, menu);
	attributes->AddChild("Sort_Value", SeDataType(5, 0, 0x7FFFFFFF), &m_sortValue, 1, -1, -1, 0);
	attributes->AddChild("UV_Index", SeDataType(5, 0, 0x7FFFFFFF), &m_uvIndex, 1, -1, -1, 0);
	attributes->AddChild("Bind_To_Parent", SeDataType(773, 0, 0x7FFFFFFF), &m_bindToParent, 1, -1, -1, 0);
	attributes->AddChild("Has_Collision", SeDataType(773, 0, 0x7FFFFFFF), &m_hasCollision, 1, -1, -1, 0);
	attributes->AddChild("Num_Triangles", SeDataType(0x40005, 0, 0x7FFFFFFF), &m_numTriangles, 1, -1, -1, 0);
}

void SeDecalManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	// one message for the three buttons: only its name changes
	SeMessageBase message;
	message.m_group = 1;
	message.m_id = 0;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	message.m_name = "UpdateAllDecals";
	attributes->AddChild("Update All Decals", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	message.m_name = "ToggleDebugGeom";
	attributes->AddChild("Toggle Debug Feedback", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	message.m_name = "ToggleHideDebugRenderForInstances";
	attributes->AddChild("Toggle Enable_Render_Debug For Instances", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
}

// The editor attributes: the material (picked from the type named by the material node class's run-time information),
// its name, the UV set word (16-bit count, 16-bit type, and the layout as an enum of grid sizes),
// the surface type and flags; then the decal data's own.

void SeDefinitionDecalNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu* menu)
{
	SeAttribute* const material = attributes->AddChild("Material", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_materialNode, 1, -1, -1, 0);
	material->AddPickerType(SeDefinitionMaterialNode::m_SE_RTTI.m_pName);
	attributes->AddChild("MaterialName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_materialName, 1, -1, -1, 0);
	attributes->AddChild("Num_UV_Sets", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_uvSets, 0x10, 0, 0xFFFF, 0);
	attributes->AddChild("UV_Set_Type", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_uvSets, 0x10, 0x10, 0xFFFF0000, 0);
	SeAttribute* const uvSets = attributes->AddChild("UV_Sets", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_uvSets, 1, -1, -1, 0);
	uvSets->AddEnumValue("1", 1);
	uvSets->AddEnumValue("2 (1x2)", 0x10002);
	uvSets->AddEnumValue("3 (1x3)", 0x10003);
	uvSets->AddEnumValue("4 (1x4)", 0x10004);
	uvSets->AddEnumValue("4 (2x2)", 4);
	uvSets->AddEnumValue("9 (3x3)", 9);
	uvSets->AddEnumValue("16 (4x4)", 0x10);
	attributes->AddChild("Surface_Type", SeDataType(0xB, 0, 0x7FFFFFFF), &m_surfaceType, 1, -1, -1, 0);
	attributes->AddChild("Surface_Flags", SeDataType(0xB, 0, 0x7FFFFFFF), &m_surfaceFlags, 1, -1, -1, 0);
	SeDecalData::OnRegisterAttributes(attributes, menu);
}
