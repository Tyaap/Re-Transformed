#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeTransform.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.

class SeMenu;

// not shown in the editor
void SeTransformManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}

// A node read from a file takes its definition's settings; the animator is found again later.
int SeInstanceTransformNode::OnCreatedObjectFromFile()
{
	if (GetDefinitionPtr() != 0)
	{
		const SeDefinitionTransformNode* const definition = static_cast<const SeDefinitionTransformNode*>(m_pDefinition.Get());
		if ((definition->m_transformFlags & kAnim_JointAnimated) != 0)
		{
			m_flags = (((m_flags ^ definition->m_transformFlags) & kAnim_JointMask) ^ m_flags) | 1;
		}
		else if ((m_flags & kAnim_JointAnimated) != 0)
		{
			m_flags &= ~1u;
		}
		if ((definition->m_transformFlags & kAnim_VisibleAnimated) != 0)
		{
			m_flags = (((m_flags ^ definition->m_transformFlags) & kAnim_VisibleChannelMask) ^ m_flags) | 0x800;
		}
		else if ((m_flags & kAnim_VisibleAnimated) != 0)
		{
			m_flags &= ~kAnim_VisibleAnimated;
		}
	}
	else
	{
		m_flags &= ~(kAnim_JointAnimated | kAnim_VisibleAnimated);
	}
	m_pAnimator = 0;
	return 1;
}

void SeDefinitionTransformNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	attributes->AddChild("InheritTransforms", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_inheritTransforms, 1, 0, -1, 0);
	attributes->AddChild("SeDefinitionTransformNodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_inheritTransforms, 1, -1, -1, 0);
	attributes->AddChild("Local", SeDataType(0x6000D, 0, 0x7FFFFFFF), &m_matrix, 1, -1, -1, 0);
	SeAttribute* const results = attributes->AddChild("Results", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), this, -1, -1, -1, 0);
	results->m_stateFlags |= SeAttribute::kStateFlag_Closed;
	results->AddChild("Local", SeDataType(0x5000D, 0, 0x7FFFFFFF), &m_matrix, 1, -1, -1, 0);
}

void SeInstanceTransformNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	attributes->AddChild("HaAnimChannel", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_flags, 1, 0, -1, 0);
	attributes->AddChild("AnimChannel", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_flags, 10, 1, -1, 0);
	attributes->AddChild("HasVisAnimChannel", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_flags, 1, 11, -1, 0);
	attributes->AddChild("VisAnimChannel", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_flags, 10, 12, -1, 0);
	attributes->AddChild("InheritTransforms", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_transformFlags, 1, 0, -1, 0);
	attributes->AddChild("SeInstanceTransformNodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_transformFlags, 1, -1, -1, 0);
	attributes->AddChild("Local", SeDataType(0x6000D, 0, 0x7FFFFFFF), &m_local, 1, -1, -1, 0);
	attributes->AddChild("World", SeDataType(0x6000D, 0, 0x7FFFFFFF), &m_world, 1, -1, -1, 0);
	SeAttribute* const results = attributes->AddChild("Results", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), this, -1, -1, -1, 0);
	results->m_stateFlags |= SeAttribute::kStateFlag_Closed;
	results->AddChild("Local", SeDataType(0x5000D, 0, 0x7FFFFFFF), &m_local, 1, -1, -1, 0);
	results->AddChild("World", SeDataType(0x5000D, 0, 0x7FFFFFFF), &m_world, 1, -1, -1, 0);
}
