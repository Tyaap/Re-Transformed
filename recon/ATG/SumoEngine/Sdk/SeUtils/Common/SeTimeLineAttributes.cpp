#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeManagerBase.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeTimeLineFlowControlEvents.h"
#include "SeDefinitionTimelineNode.h"
#include "SeTimeLineManager.h"
#include "SeTimeLineNodes.h"
#include "TimeLineEventMessage.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeApp.h"

class SeMenu;

void SeTimeLineManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00573560
{
	m_SE_RTTI.m_pszCategory = "Utils";
}

void SeDefinitionTimelineNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00573570
{
	m_SE_RTTI.m_pszCategory = "Utils";
}

void SeInstanceTimeLineFlowControlEvent::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00573580
{
	m_SE_RTTI.m_pszCategory = "Utils";
}

// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
void SeDefinitionTimeLineEventBaseNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
	attributes->AddChild("Event Time", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Start", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_activation, 1, -1, -1, 0);
	attributes->AddChild("Duration", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_duration, 1, -1, -1, 0);
}

void SeDefinitionTimeLineEventNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
	attributes->AddChild("Activation Message", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* child = attributes->AddChild("StartMessageDestination", SeDataType(0x505, 0, 0x7FFFFFFF), &m_startMessage.m_destination, 1, -1, -1, 0);
	m_startMessage.AddDestinationComboStrings(child);
	child = attributes->AddChild("StartMessage", SeDataType(0x505, 0, 0x7FFFFFFF), &m_startMessage.m_message, 1, -1, -1, 0);
	m_startMessage.AddMessageComboStrings(child);
	attributes->AddChild("StartRecipient", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_startMessage.m_destinationNode, 1, -1, -1, 0);
	attributes->AddChild("StartRecipUID", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_startMessage.m_destinationUid, 1, -1, -1, 0);
	attributes->AddChild("Deactivation Message", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	child = attributes->AddChild("EndMessageDestination", SeDataType(0x505, 0, 0x7FFFFFFF), &m_endMessage.m_destination, 1, -1, -1, 0);
	m_endMessage.AddDestinationComboStrings(child);
	child = attributes->AddChild("EndMessage", SeDataType(0x505, 0, 0x7FFFFFFF), &m_endMessage.m_message, 1, -1, -1, 0);
	m_startMessage.AddMessageComboStrings(child);
	attributes->AddChild("EndRecipient", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_endMessage.m_destinationNode, 1, -1, -1, 0);
	attributes->AddChild("EndRecipUID", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_endMessage.m_destinationUid, 1, -1, -1, 0);
}

void SeInstanceTimeLineEventNodeBase::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
	attributes->AddChild("For Debug", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("m_uiIsActive", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_fired, 1, 0, -1, 0);
	attributes->AddChild("Event Time", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Start", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_activation, 1, -1, -1, 0);
	attributes->AddChild("Duration", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_duration, 1, -1, -1, 0);
	attributes->AddChild("End", SeDataType(0x50007, 0, 0x7FFFFFFF), &m_end, 1, -1, -1, 0);
}

void SeInstanceTimeLineEventNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
	attributes->AddChild("Activation Message", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("StartRecipient", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_startNode, 1, -1, -1, 0);
	attributes->AddChild("StartUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_startUid, 1, -1, -1, 0);
	attributes->AddChild("Deactivation Message", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("EndRecipient", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_endNode, 1, -1, -1, 0);
	attributes->AddChild("EndUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_endUid, 1, -1, -1, 0);
}

void SeInstanceTimelineNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
	attributes->AddChild("TimeLineEndBehavior", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("DisableAtEnd", SeDataType(0x305, 0, 0x7FFFFFFF), &m_hideAtEnd, 1, 0, -1, 0);
}

void SeDefinitionTimeLineFlowControlEvent::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
	attributes->AddChild("Flow Control", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("AutoLoopCountReset", SeDataType(0x305, 0, 0x7FFFFFFF), &m_autoLoopCountReset, 1, 0, -1, 0);
	attributes->AddChild("LoopCount", SeDataType(kDataType_Int, 0, 0x7FFFFFFF), &m_loopCount, 1, -1, -1, 0);
}

// the start and end destinations named by node id are found once loaded
int SeDefinitionTimeLineEventNode::OnPostLoadResolve()
{
	int resolved = 1;
	if (m_startMessage.m_destinationUid != 0 && m_startMessage.m_destinationNode.Get() == 0)
	{
		m_startMessage.m_destinationNode = SeApp::ms_pSingleton->FindNodeByUid(m_startMessage.m_destinationUid, 1, 1);
		resolved &= m_startMessage.m_destinationNode.Get() != 0;
	}
	if (m_endMessage.m_destinationUid != 0 && m_endMessage.m_destinationNode.Get() == 0)
	{
		m_endMessage.m_destinationNode = SeApp::ms_pSingleton->FindNodeByUid(m_endMessage.m_destinationUid, 1, 1);
		resolved &= m_endMessage.m_destinationNode.Get() != 0;
	}
	return SeGraphNode::OnPostLoadResolve() & resolved;
}

// 0x00573550
int SeDefinitionTimeLineEventNode::OnCreatedObjectFromFile()
{
	OnPostLoadResolve();
	return 1;
}

// 0x005748D0
int SeDefinitionTimeLineEventNode::OnCreate()
{
	return 1;
}
