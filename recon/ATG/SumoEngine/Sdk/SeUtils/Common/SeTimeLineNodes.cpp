#include <new>
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimation.h"
#include "TimeLineEventMessage.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

#include "SeCore/Common/SeMessageManager.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"

#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeTimeLineManager.h"
#include "SeDefinitionTimelineNode.h"
#include "SeUtils/Common/SeTimeLineFlowControlEvents.h"

// A timeline event: whether it fired, its window (activation and duration), the timeline it
// follows (the nearest timeline among its ancestors) and its clock. A node counts as one of the
// event's ancestors when it is found walking up the parents (a node flagged 0x01000000 has the
// empty parent) before reaching a timeline node.
//
// The walk up the parents uses plain pointers where the
// PC holds counted references (the counts change and change back).

SeDefinitionTimeLineEventBaseNode::SeDefinitionTimeLineEventBaseNode()
{
	m_activation = 0.0f;
	m_duration = 1.0f;
}

int SeDefinitionTimeLineEventNode::OnReset()
{
	return SeGraphNode::OnReset();
}

float SeInstanceTimeLineEventNodeBase::GetActivationTime() const
{
	return m_activation;
}

float SeInstanceTimeLineEventNodeBase::GetDurationTime() const
{
	return m_duration;
}

SeDefinitionTimelineNode::SeDefinitionTimelineNode()
{
}

SeInstanceTimelineNode::SeInstanceTimelineNode()
{
	m_endTime = 0.0f;
	m_length = 0.0f;
	m_hideAtEnd = 1;
	m_unknown8C = 0;
}

SE_RTTI* SeDefinitionTimeLineEventBaseNode::GetSE_RTTI() const  // 0x005749B0
{
	return &SeDefinitionTimeLineEventBaseNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTimeLineEventBaseNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionTimeLineEventBaseNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionTimeLineEventBaseNode::GetManager() const  // 0x005749C0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionTimeLineEventBaseNode::GetManagerListVisible()  // 0x005749E0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTimeLineEventBaseNode::GetMetaFileSerialise() const  // 0x005749F0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTimeLineEventBaseNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00574A00
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionTimelineNode::GetSE_RTTI() const  // 0x00574A10
{
	return &SeDefinitionTimelineNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTimelineNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionTimelineNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionTimelineNode::GetManager() const  // 0x00574A20
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionTimelineNode::GetManagerListVisible()  // 0x00574A40
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTimelineNode::GetMetaFileSerialise() const  // 0x00574A50
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTimelineNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00574A60
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceTimelineNode::GetSE_RTTI() const  // 0x00574A70
{
	return &SeInstanceTimelineNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceTimelineNode::GetSE_RTTIPtr() const
{
	return &SeInstanceTimelineNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceTimelineNode::GetManager() const  // 0x00574A80
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceTimelineNode::GetManagerListVisible()  // 0x00574AA0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTimelineNode::GetMetaFileSerialise() const  // 0x00574AB0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTimelineNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00574AC0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeOnGameResult SeInstanceTimelineNode::OnGameStart(unsigned int restart)
{
	if (restart == 0)
	{
		OnReset();
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

SeOnGameResult SeInstanceTimelineNode::OnGameStop(unsigned int)
{
	m_endTime = 0.0f;       // the play time
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

// the latest end (activation + duration) of the timeline events among a group's children
float SeInstanceTimelineNode::GetGroupEndTime(SeGraphNode* group) const
{
	float end = 0.0f;
	for (SeGraphNode* child = group->m_pFirstChild; child != 0; child = child->m_pNextSibling)
	{
		if (child->DerivesFrom(SeInstanceTimeLineEventNodeBase::m_SE_RTTI) != 0)
		{
			const SeInstanceTimeLineEventNodeBase* const event = static_cast<const SeInstanceTimeLineEventNodeBase*>(child);
			const float childEnd = event->m_duration + event->m_activation;
			if (childEnd > end)
			{
				end = childEnd;
			}
		}
	}
	return end;
}

// the event's two destination nodes let go, then the definition node's own
int SeDefinitionTimeLineEventNode::OnScheduledForDeletion()
{
	m_startMessage.m_destinationNode = static_cast<SeNodeBase*>(0);
	m_endMessage.m_destinationNode = static_cast<SeNodeBase*>(0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

// resolved when its base is, and when it has an end time or no children to find one from
int SeInstanceTimelineNode::OnPostLoadResolve()
{
	OnInit();
	int ok = m_endTime != 0.0f;
	unsigned int children = 0;
	for (SeGraphNode* child = m_pFirstChild; child != 0; child = child->m_pNextSibling)
	{
		++children;
	}
	if (children == 0 && m_endTime == 0.0f)
	{
		ok = 1;
	}
	return SeInstanceNode::OnPostLoadResolve() & ok;
}

// the event's window from its definition; under an animation stream the duration is the
// stream's animation length
void SeInstanceTimeLineEventNodeBase::OnInstance()
{
	const SeDefinitionTimeLineEventBaseNode* const definition = static_cast<const SeDefinitionTimeLineEventBaseNode*>(GetDefinition().Get());
	m_activation = definition->m_activation;
	bool underStream = false;
	for (SePtr<SeGraphNode> node(GetParent()); node.Get() != 0 && !underStream; node = node->GetParent())
	{
		const SE_RTTI* const type = node->GetSE_RTTIPtr();
		if (type->IsA(SeInstanceAnimationStreamNode::m_SE_RTTI))
		{
			m_duration = static_cast<const SeInstanceAnimationStreamNode*>(node.Get())->GetLength();
			underStream = true;
		}
	}
	if (!underStream)
	{
		m_duration = definition->m_duration;
	}
}

int SeInstanceTimeLineEventNodeBase::OnScheduledForDeletion()
{
	m_timeline = static_cast<SeInstanceTimelineNode*>(0);
	return SeInstanceNode::OnScheduledForDeletion();
}

int SeInstanceTimeLineEventNodeBase::OnReset()
{
	m_fired = 0;
	m_timeline = static_cast<SeInstanceTimelineNode*>(0);
	m_time = 0.0f;
	SeGraphNode::OnReset();
	return 1;
}

int SeInstanceTimeLineEventNodeBase::RecipientIsAncestor(SeNodeBase* recipient)
{
	if (recipient == this)
	{
		return 1;
	}
	for (SePtr<SeGraphNode > node(GetParent()); node.Get() != 0; node = node->GetParent())
	{
		if (node.Get()->DerivesFrom(SeInstanceTimelineNode::m_SE_RTTI) != 0)
		{
			return 0;
		}
		if (recipient == node.Get())
		{
			return 1;
		}
	}
	return 0;
}

// the event is no longer hidden from the update (flag 0x2; in the editor the saved flags too)
void SeInstanceTimeLineEventNode::OnInstance()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	SeInstanceTimeLineEventNodeBase::OnInstance();
}

// SeInstanceTimeLineEventNode::OnScheduledForDeletion: the event lets go of its
// three nodes before the instance's own handling.

int SeInstanceTimeLineEventNode::OnScheduledForDeletion()
{
	m_startNode = static_cast<SeNodeBase*>(0);
	m_endNode = static_cast<SeNodeBase*>(0);
	m_timeline = static_cast<SeInstanceTimelineNode*>(0);
	return SeInstanceNode::OnScheduledForDeletion();
}

// the destinations outside the event's own timeline are reset with it
int SeInstanceTimeLineEventNode::OnReset()
{
	if (m_startNode.Get() != 0 && RecipientIsAncestor(m_startNode.Get()) == 0)
	{
		m_startNode.Get()->OnReset();
	}
	if (m_endNode.Get() != 0 && RecipientIsAncestor(m_endNode.Get()) == 0)
	{
		m_endNode.Get()->OnReset();
	}
	m_fired = 0;
	m_timeline = static_cast<SeInstanceTimelineNode*>(0);
	m_time = 0.0f;
	SeGraphNode::OnReset();
	return 1;
}

void SeInstanceTimeLineEventNode::OnEventStart()
{
	SeDefinitionTimeLineEventNode* const definition = static_cast<SeDefinitionTimeLineEventNode*>(GetDefinition().Get());
	SePtr<SeNodeBase > self(this);
	SePtr<SeNodeBase > destination(definition->m_startMessage.m_destinationNode);
	if (m_startNode.Get() != 0)
	{
		destination = m_startNode;
	}
	definition->m_startMessage.SendMessage(self, destination);
}

void SeInstanceTimeLineEventNode::OnEventEnd()
{
	SeDefinitionTimeLineEventNode* const definition = static_cast<SeDefinitionTimeLineEventNode*>(GetDefinition().Get());
	SePtr<SeNodeBase > self(this);
	SePtr<SeNodeBase > destination(definition->m_endMessage.m_destinationNode);
	if (m_endNode.Get() != 0)
	{
		destination = m_endNode;
	}
	definition->m_endMessage.SendMessage(self, destination);
}

int SeInstanceTimeLineEventNode::OnPostLoadResolve()
{
	int resolved = 1;
	if (m_startUid != 0 && m_startNode.Get() == 0)
	{
		m_startNode = SeApp::ms_pSingleton->FindNodeByUid(m_startUid, 1, 1);
		resolved &= m_startNode.Get() != 0;
	}
	if (m_endUid != 0 && m_endNode.Get() == 0)
	{
		m_endNode = SeApp::ms_pSingleton->FindNodeByUid(m_endUid, 1, 1);
		resolved &= m_endNode.Get() != 0;
	}
	return SeInstanceNode::OnPostLoadResolve() & resolved;
}

// A timeline's update. Under an animation stream it follows the stream: its time, or, while the
// stream plays, the length of the stream's animation. Otherwise, until its end time (none when 0)
// it advances by the time step in the running modes (time mode low bits 0, 3, 4, 5), held at the
// stop time once past it; at the end it hides when asked and the running modes go back to 0.

void SeInstanceTimelineNode::OnUpdate()
{
	const SePtr<SeGraphNode > parent(GetParent());
	SeGraphNode* const node = parent.Get();
	float time;
	if (node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
	{
		const SeInstanceAnimationStreamNode* const stream = static_cast<const SeInstanceAnimationStreamNode*>(node);
		m_time = stream->m_time;
		if (stream->m_reachedEnd == 0)
		{
			return;
		}
		const SlAnimDataSumo* header = 0;
		if ((stream->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && stream->m_pDefinition != 0)
		{
			const SlAnimation* const animation = static_cast<const SeDefinitionAnimationStreamNode*>(stream->m_pDefinition.Get())->m_animation.Get();
			if (animation != 0)
			{
				header = animation->m_pHeader;
			}
		}
		time = header != 0 ? header->m_length : 0.0f;
	}
	else
	{
		if (m_endTime != 0.0f && GetTime() >= m_endTime)
		{
			if (m_hideAtEnd != 0)
			{
				ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
			const unsigned int mode = m_sgFlags & 0xF;
			if (mode != SeInstanceNode::kTimeFrame_Local && mode != SeInstanceNode::kTimeFrame_ParentPlusLocal && mode != SeInstanceNode::kTimeFrame_GlobalPlusLocal && mode != SeInstanceNode::kTimeFrame_GlobalPlusParentPlusLocal)
			{
				return;
			}
			time = 0.0f;
		}
		else
		{
			const unsigned int mode = m_sgFlags & 0xF;
			if (mode != SeInstanceNode::kTimeFrame_Local && mode != SeInstanceNode::kTimeFrame_ParentPlusLocal && mode != SeInstanceNode::kTimeFrame_GlobalPlusLocal && mode != SeInstanceNode::kTimeFrame_GlobalPlusParentPlusLocal)
			{
				return;
			}
			time = GetTimeStep() + m_time;
			const float stop = m_length;
			if (stop != 0.0f && m_time <= stop && stop <= time)
			{
				time = stop;
			}
		}
	}
	m_time = time;
}

// SeInstanceTimelineNode::OnTrigger: the time line restarts (OnReset) and switches on (flag 1).
void SeInstanceTimelineNode::OnTrigger()
{
	OnReset();
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
}

// a timeline's end time: under an animation stream the stream's animation length, otherwise the
// latest end of its events and of its child groups' events (never less than set)
void SeInstanceTimelineNode::FindEndTime()
{
	const SePtr<SeGraphNode> parent(GetParent());
	if (parent.Get() == 0)
	{
		return;
	}
	if (parent->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
	{
		if (static_cast<const SeInstanceNode*>(parent.Get())->GetDefinition() != 0)
		{
			m_endTime = static_cast<SeInstanceAnimationStreamNode*>(parent.Get())->GetLength();
		}
		return;
	}
	float end = GetGroupEndTime(this);
	m_endTime = end > m_endTime ? end : m_endTime;
	for (SeGraphNode* child = m_pFirstChild; child != 0; child = child->m_pNextSibling)
	{
		end = GetGroupEndTime(child);
		m_endTime = end > m_endTime ? end : m_endTime;
	}
}

SeDefinitionTimeLineEventNode::SeDefinitionTimeLineEventNode()
{
	m_startMessage.m_destination = TimeLineEventMessage::kDestination_Node;
	m_endMessage.m_destination = TimeLineEventMessage::kDestination_Node;
}

SE_RTTI* SeDefinitionTimeLineEventNode::GetSE_RTTI() const  // 0x00575A30
{
	return &SeDefinitionTimeLineEventNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTimeLineEventNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionTimeLineEventNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionTimeLineEventNode::GetManager() const  // 0x00575A40
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionTimeLineEventNode::GetManagerListVisible()  // 0x00575A60
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTimeLineEventNode::GetMetaFileSerialise() const  // 0x00575A70
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTimeLineEventNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00575A80
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeInstanceTimeLineEventNodeBase::SeInstanceTimeLineEventNodeBase()
{
	m_activation = 0.0f;
	m_fired = 0;
	m_duration = 1.0f;
}

SE_RTTI* SeInstanceTimeLineEventNodeBase::GetSE_RTTI() const  // 0x00575AC0
{
	return &SeInstanceTimeLineEventNodeBase::m_SE_RTTI;
}

SE_RTTI* SeInstanceTimeLineEventNodeBase::GetSE_RTTIPtr() const
{
	return &SeInstanceTimeLineEventNodeBase::m_SE_RTTI;
}

SeManagerBase* SeInstanceTimeLineEventNodeBase::GetManager() const  // 0x00575AD0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceTimeLineEventNodeBase::GetManagerListVisible()  // 0x00575AF0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTimeLineEventNodeBase::GetMetaFileSerialise() const  // 0x00575B00
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTimeLineEventNodeBase::SetMetaFileSerialise(unsigned int serialise)  // 0x00575B10
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeInstanceTimeLineEventNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeInstanceTimelineNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x00573550 folded on PC with SeDefinitionTimeLinePerformAction::OnCreatedObjectFromFile
int SeInstanceTimeLineEventNodeBase::OnCreatedObjectFromFile()
{
	OnPostLoadResolve();
	return 1;
}

// 0x005748D0 folded on PC with SeDefinitionRampNodeVector4::OnCreatedObjectFromFile
int SeInstanceTimeLineEventNode::OnCreate()
{
	return 1;
}

// 0x005767A0 folded on PC with SeDefinitionTimeLineEventBaseNode::OnAddedToGraph
void SeInstanceTimeLineEventNodeBase::OnAddedToGraph()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		return;
	}
	SeMessageBase* const message = static_cast<SeMessageBase*>(SeMessageManager::ms_pSE_RTTI_SINGLETON->AllocMessage(0, 0));
	if (message == 0)
	{
		return;
	}
	message->m_name = "RefreshTimeLine";
	message->m_pSender = SeApp::ms_pSingleton;
	SeMessageManager::ms_pSE_RTTI_SINGLETON->QueueTimed(message);
}

// 0x00687920 folded on PC with ScreenSplashSgNode::OnCreate
int SeInstanceTimeLineEventNodeBase::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// slot 84: empty (folded on PC with the other empty notifications, 0x0082AA10)
void SeInstanceTimeLineEventNode::OnFirstUpdate()
{
}

// The event follows its timeline (the nearest timeline among its ancestors, found on the first
// update, which then goes on with it): with the timeline's clock inside the window [activation, activation + duration] it
// starts; once the clock reaches the end it ends and its own clock restarts. A window running
// past the timeline's length is cut to it when the event has an end recipient.
void SeInstanceTimeLineEventNodeBase::OnUpdate()
{
	if (m_timeline.Get() == 0)
	{
		for (SePtr<SeInstanceNode> node = SePtr<SeGraphNode>(GetParent()); node.Get() != 0; node = SePtr<SeGraphNode>(node->GetParent()))
		{
			if (node.Get()->DerivesFrom(SeInstanceTimelineNode::m_SE_RTTI) != 0)
			{
				m_timeline = static_cast<SeInstanceTimelineNode*>(node.Get());
				break;
			}
		}
		if (m_timeline.Get() == 0)
		{
			return;
		}
	}
	if (!(!(m_timeline->m_endTime <= 0.0f)))
	{
		return;
	}
	const float length = m_timeline->m_endTime;
	float end = m_duration + m_activation;
	if (!(length < m_activation))
	{
		if (length < end && HasEndRecipient())
		{
			SetDuration(length - m_activation);
			end = length;
		}
		const float now = m_timeline->GetTime();
		if (m_activation < now && now < end && m_fired == 0)
		{
			OnEventStart();
			m_fired = 1;
		}
		if (!(end <= now) || m_fired != 1)
		{
			return;
		}
		OnEventEnd();
		m_time = 0.0f;
	}
	m_fired = 0;
}

SeInstanceTimeLineEventNode::SeInstanceTimeLineEventNode()
{
	m_startNode = static_cast<SeNodeBase*>(0);
	m_startUid = 0;
	m_endNode = static_cast<SeNodeBase*>(0);
	m_endUid = 0;
	m_unknownB8 = 0;
	m_unknownBC = 0;
}

SE_RTTI* SeInstanceTimeLineEventNode::GetSE_RTTI() const  // 0x00575ED0
{
	return &SeInstanceTimeLineEventNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceTimeLineEventNode::GetSE_RTTIPtr() const
{
	return &SeInstanceTimeLineEventNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceTimeLineEventNode::GetManager() const  // 0x00575EE0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceTimeLineEventNode::GetManagerListVisible()  // 0x00575F00
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTimeLineEventNode::GetMetaFileSerialise() const  // 0x00575F10
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTimeLineEventNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00575F20
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

bool SeInstanceTimeLineEventNode::HasStartRecipient()
{
	return m_startNode.Get() != 0;
}

bool SeInstanceTimeLineEventNode::HasEndRecipient()
{
	return m_endNode.Get() != 0;
}

SePtr<SeInstanceNode > SeDefinitionTimelineNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceTimelineNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceTimelineNode>(this, GetName(), m_uid);
	}
	SeInstanceNode* const node = instance.Get();
	InstanceDataAndHeirarchy(node, parent, flags);
	const SePtr<SeGraphNode > above = node->GetParent();
	const bool underStream = above.Get() != 0 && above->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0;
	if (underStream)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	else
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	node->m_editFlags = node->m_nodeFlags;
	return SePtr<SeInstanceNode >(node);
}

void SeInstanceTimelineNode::OnInit()
{
	FindEndTime();
}

// an instance named after the request, or after the definition with its timestamp, then set up
// by the definition
SePtr<SeInstanceNode> SeDefinitionTimeLineEventNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceTimeLineEventNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceTimeLineEventNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceTimeLineEventNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	instance->OnInstance();
	return SePtr<SeInstanceNode>(instance.Get());
}

// a timeline restarts: its clock and times cleared, every event under it reset, then it starts
// again (OnInit)
int SeInstanceTimelineNode::OnReset()
{
	m_endTime = 0.0f;
	m_length = 0.0f;
	m_time = 0.0f;
	SeGraphNode::OnReset();
	Se_TPointerArray<SeGraphNode > events;
	SeGraphNodeFindVisitor visitor = { &events };
	SeGraphNode* const first = m_pFirstChild;
	if (first != 0)
	{
		VisitDecendantsThatDeriveFrom(SeInstanceTimeLineEventNodeBase::m_SE_RTTI, visitor, first);
	}
	for (unsigned int i = 0; i < events.GetSize(); ++i)
	{
		events[i]->OnReset();
	}
	OnInit();
	return 1;
}

// slot 75: a timeline has no bounds
int SeInstanceTimelineNode::GetBoundingBox(SlAABB&)
{
	return 0;
}

// in the editor a timeline event changes: the application is told to refresh its time lines
// (a "RefreshTimeLine" message from the application through the message manager)
void SeDefinitionTimeLineEventBaseNode::OnAddedToGraph()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		return;
	}
	SeMessageBase* const message = static_cast<SeMessageBase*>(SeMessageManager::ms_pSE_RTTI_SINGLETON->AllocMessage(0, 0));
	if (message == 0)
	{
		return;
	}
	message->m_name = "RefreshTimeLine";
	message->m_pSender = SeApp::ms_pSingleton;
	SeMessageManager::ms_pSE_RTTI_SINGLETON->QueueTimed(message);
}
