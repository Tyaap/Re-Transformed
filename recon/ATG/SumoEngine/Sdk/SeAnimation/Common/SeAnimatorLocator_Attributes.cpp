#include "SeCore/Common/SeRTTI.h"
#include "SeAnimatorLocatorManager.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"

class SeMenu;

void SeAnimatorLocatorManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F0080
{
	m_SE_RTTI.m_pszCategory = "Animation";
}

void SeDefinitionAnimatorLocatorNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F0090
{
	m_SE_RTTI.m_pszNamePrefix = "SE_ANIMATORLOCATOR_";
}
// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).

void SeInstanceAnimatorLocatorNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("AnimatorChannel", SeDataType(1286, 0, 0x7FFFFFFF), &m_channel, 1, -1, -1, 0);
	child1->AddEnumValue("Invalid", 0);
}

// the SeInstanceAnimatorLocatorNode constructor is in SeAnimatorLocator.cpp

int SeInstanceAnimatorLocatorNode::OnCreatedObjectFromFile()
{
	return 1;
}
