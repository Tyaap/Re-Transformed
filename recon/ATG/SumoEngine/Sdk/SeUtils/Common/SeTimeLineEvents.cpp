#include "SeCore/Common/SeAttribute.h"
#include "TimeLineEventMessage.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SeTimeLineManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeDefinitionTimelineNode.h"
#include "SeUtils/Common/SeTimeLineFlowControlEvents.h"

#include "SeSceneGraph/Common/SeInstanceNode.h"

// The choices of a time line event message's destination and message attributes: the names of
// the static tables (5 destinations: NONE, SYSTEM, CHILDREN, NODE, NEARBY INSTANCE
// (from definition)) and the 8 messages (Trigger, Stop Trigger, Enable, Disable,
// Enable / Disable Render, Enable / Disable Update), each with its index as the value. The PC
// build inlines SeAttribute::AddEnumValue in both loops.

extern const char* g_TimeLineEventMessage_DestinationNames[5] = { "NONE", "SYSTEM", "CHILDREN", "NODE", "NEARBY INSTANCE (from definition)" }; // 0x00B0AEE8
extern const char* g_TimeLineEventMessage_MessageNames[8] = { "Trigger", "Stop Trigger", "Enable", "Disable", "Enable Render", "Disable Render", "Enable Update", "Disable Update" }; // 0x00B0AEFC

void TimeLineEventMessage::SetUpMessageParams(SeMessageBase* message)
{
	switch (m_message)
	{
	case kMessage_Trigger:
		message->m_kind = SeMessageKind_Node;
		message->m_id = SeMessageId_Trigger;
		break;
	case kMessage_StopTrigger:
		message->m_kind = SeMessageKind_Node;
		message->m_id = SeMessageId_StopTrigger;
		break;
	case kMessage_Enable:
		message->m_group = 1;
		message->m_value = SeNodeBaseFlag_Enabled;
		message->m_kind = SeMessageKind_SetNodeFlags;
		break;
	case kMessage_Disable:
		message->m_group = 1;
		message->m_kind = SeMessageKind_ClearNodeFlags;
		message->m_value = SeNodeBaseFlag_Enabled;
		break;
	case kMessage_EnableRender:
		message->m_group = 1;
		message->m_kind = SeMessageKind_SetNodeFlags;
		message->m_value = SeNodeBaseFlag_EnableRender;
		break;
	case kMessage_DisableRender:
		message->m_group = 1;
		message->m_kind = SeMessageKind_ClearNodeFlags;
		message->m_value = SeNodeBaseFlag_EnableRender;
		break;
	case kMessage_EnableUpdate:
		message->m_group = 1;
		message->m_kind = SeMessageKind_ClearNodeFlags;
		message->m_value = SeNodeBaseFlag_DisableThisUpdate;
		break;
	case kMessage_DisableUpdate:
		message->m_group = 1;
		message->m_value = SeNodeBaseFlag_DisableThisUpdate;
		message->m_kind = SeMessageKind_SetNodeFlags;
		break;
	}
}

// a message from the event to its destination: none without a destination or with no destination
// kind; a system message is sent as it is, a node message carries the destination node
bool TimeLineEventMessage::SendMessage(SePtr<SeNodeBase> event, SePtr<SeNodeBase> destination)
{
	if (destination.Get() == 0 || m_destination == kDestination_None)
	{
		return false;
	}
	SeMessageBase message;
	message.m_pTarget = event;
	message.m_id = m_value;
	SetUpMessageParams(&message);
	switch (m_destination)
	{
	case kDestination_Node:
		message.m_pSender = destination;
		// fall through
	case kDestination_System:
		message.Send();
		break;
	}
	return true;
}

void TimeLineEventMessage::AddDestinationComboStrings(SeAttribute* attribute)
{
	for (unsigned int i = 0; i < 5; ++i)
	{
		attribute->AddEnumValue(g_TimeLineEventMessage_DestinationNames[i], static_cast<int>(i));
	}
}

void TimeLineEventMessage::AddMessageComboStrings(SeAttribute* attribute)
{
	for (unsigned int i = 0; i < 8; ++i)
	{
		attribute->AddEnumValue(g_TimeLineEventMessage_MessageNames[i], static_cast<int>(i));
	}
}
