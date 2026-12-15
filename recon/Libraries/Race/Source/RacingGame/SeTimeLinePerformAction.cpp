#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLinePerformAction.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeCore/Common/SePtrBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SlMaths/Common/SlSimd.h"
#include "CameoObject.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "CameoBehaviourBase.h"
#include "Message.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeTimeLineManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

class SeMenu;

// Created from a file, the action resolves its links at once (virtual OnPostLoadResolve).
int SeDefinitionTimeLinePerformAction::OnCreatedObjectFromFile()
{
	OnPostLoadResolve();
	return 1;
}

// an event's start and duration; the end follows
void SeInstanceTimeLineEventNodeBase::SetStartTime(float start)
{
	m_activation = start;
	m_end = start + m_duration;
}

void SeInstanceTimeLineEventNodeBase::SetDuration(float duration)
{
	m_duration = duration;
	m_end = duration + m_activation;
}

SE_RTTI* SeDefinitionTimeLinePerformAction::GetSE_RTTI() const
{
	return &SeDefinitionTimeLinePerformAction::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTimeLinePerformAction::GetSE_RTTIPtr() const
{
	return &SeDefinitionTimeLinePerformAction::m_SE_RTTI;
}

void SeDefinitionTimeLinePerformAction::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

int SeDefinitionTimeLinePerformAction::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTimeLinePerformAction::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTimeLinePerformAction::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeDefinitionTimeLinePerformAction::OnPostLoadResolve()
{
	return SeGraphNode::OnPostLoadResolve() & 1;
}

SeManagerBase* SeDefinitionTimeLinePerformAction::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeDefinitionTimeLinePerformAction::SeDefinitionTimeLinePerformAction()
{
}

SeDefinitionTimeLinePerformAction::~SeDefinitionTimeLinePerformAction()
{
}

// The perform action's recipients: the start recipient and the end recipient are looked up by uid through SeApp when loading
// or when first needed; starting or ending performs the action on its recipient. Resetting resets a recipient that is neither
// a cameo nor one of the action's ancestors. While playing without single-stepping, the "UpdateMonkeyBallRoll" update action
// (6) feeds the roll speed of a Wwise event recipient (its distance moved per second, over 45) to RTPC 0x38 on its game object
// and keeps its matrix.
int SeInstanceTimeLinePerformAction::OnReset()
{
	if (m_startRecipient.Get() != 0 && !(m_startRecipient.Get()->DerivesFrom(CameoObjectInstanceNode::m_SE_RTTI) != 0) && RecipientIsAncestor(m_startRecipient.Get()) == 0)
	{
		m_startRecipient.Get()->OnReset();
	}
	if (m_endRecipient.Get() != 0 && !(m_endRecipient.Get()->DerivesFrom(CameoObjectInstanceNode::m_SE_RTTI) != 0) && RecipientIsAncestor(m_endRecipient.Get()) == 0)
	{
		m_endRecipient.Get()->OnReset();
	}
	return SeInstanceTimeLineEventNodeBase::OnReset();
}

void SeInstanceTimeLinePerformAction::OnUpdate()
{
	SeInstanceTimeLineEventNodeBase::OnUpdate();
	if (m_fired == 0 || m_updateAction != Action_UpdateMonkeyBallRoll)
	{
		return;
	}
	// not in the original: the event starts and ends at the tick it is due (Cache::UpdateNodes); the roll's speed needs
	// a slower tick (60 Hz), as Wwise takes it in its own frames (about 21 ms)
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs == 0)
	{
		return;
	}
	if (SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode != 0 && SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested != 1)
	{
		return;
	}
	SeAudio_Wwise_Event_InstanceNode* const recipient = static_cast<SeAudio_Wwise_Event_InstanceNode*>(m_startRecipient.Get());
	if (recipient == 0 || !(recipient->DerivesFrom(SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI) != 0))
	{
		return;
	}
	const float step = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
	if (step > 0.0f)
	{
		using namespace SlSimdMath;
		const SlVec velocity = (SlVec(recipient->m_world.row[3]) - SlVec(m_lastRecipientWorld.row[3])) / SlVec::Splat(step);
		const float speed = Sqrt(LengthSq3(velocity)).X() / 45.0f;
		SlAudio_Wwise::SetRTPCValue(AudioGameSyncs::GetRTCP(AudioRTCP_MonkeyBallRollSpeed), speed, recipient->m_gameObject);
	}
	SlSimdMath::CopyMatrix(m_lastRecipientWorld, recipient->m_world);
}

// Scheduled for deletion: the action's two nodes let go, then the
// timeline event's own handling.
int SeInstanceTimeLinePerformAction::OnScheduledForDeletion()
{
	m_startRecipient = static_cast<SeNodeBase*>(0);
	m_endRecipient = static_cast<SeNodeBase*>(0);
	return SeInstanceTimeLineEventNodeBase::OnScheduledForDeletion();
}

SeInstanceTimeLinePerformAction::SeInstanceTimeLinePerformAction()
{
	m_startAction = 0;
	m_endAction = 0;
	m_startRecipient = static_cast<SeNodeBase*>(0);
	m_startUid = 0;
	m_endUid = 0;
	m_endRecipient = static_cast<SeNodeBase*>(0);
	m_updateAction = 0;
	m_unknownC8 = 0;
	m_unknownCC = 0;
	m_bitIndex = 0;
}

SE_RTTI* SeInstanceTimeLinePerformAction::GetSE_RTTI() const
{
	return &SeInstanceTimeLinePerformAction::m_SE_RTTI;
}

SE_RTTI* SeInstanceTimeLinePerformAction::GetSE_RTTIPtr() const
{
	return &SeInstanceTimeLinePerformAction::m_SE_RTTI;
}

int SeInstanceTimeLinePerformAction::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTimeLinePerformAction::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTimeLinePerformAction::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeInstanceTimeLinePerformAction::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

bool SeInstanceTimeLinePerformAction::HasStartRecipient()
{
	return m_startRecipient.Get() != 0;
}

bool SeInstanceTimeLinePerformAction::HasEndRecipient()
{
	return m_endRecipient.Get() != 0;
}

void SeInstanceTimeLinePerformAction::OnEventStart()
{
	if (m_startUid != 0 && m_startRecipient.Get() == 0)
	{
		m_startRecipient = SeApp::ms_pSingleton->FindNodeByUid(m_startUid, 1, 1);
	}
	PerformAction(SePtr<SeNodeBase>(m_startRecipient.Get()), m_startAction);
}

void SeInstanceTimeLinePerformAction::OnEventEnd()
{
	if (m_endUid != 0 && m_endRecipient.Get() == 0)
	{
		m_endRecipient = SeApp::ms_pSingleton->FindNodeByUid(m_endUid, 1, 1);
	}
	PerformAction(SePtr<SeNodeBase>(m_endRecipient.Get()), m_endAction);
}

int SeInstanceTimeLinePerformAction::OnPostLoadResolve()
{
	int resolved = 1;
	if (m_startUid != 0 && m_startRecipient.Get() == 0)
	{
		m_startRecipient = SeApp::ms_pSingleton->FindNodeByUid(m_startUid, 1, 1);
		resolved &= m_startRecipient.Get() != 0;
	}
	if (m_endUid != 0 && m_endRecipient.Get() == 0)
	{
		m_endRecipient = SeApp::ms_pSingleton->FindNodeByUid(m_endUid, 1, 1);
		resolved &= m_endRecipient.Get() != 0;
	}
	return SeInstanceNode::OnPostLoadResolve() & resolved;
}

SePtr<SeInstanceNode> SeDefinitionTimeLinePerformAction::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceTimeLinePerformAction>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceTimeLinePerformAction>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode>(instance.Get());
}

SeInstanceTimeLinePerformAction::~SeInstanceTimeLinePerformAction()
{
	// (the recipients' destructors)
}

// PerformAction applies the action's kind to a target node: 1 stop, 2 play (through the race handler, which tells the network),
// 3 pause an animation stream; 4 / 5 trigger / stop triggering the node; 7 / 8 send the behaviour of the cameo object the
// action sits under (or the target, when it is a cameo object) the play-drop-animation / drop-item message; 9 / 10 set / clear
// the cameo flag numbered (below 32) on that cameo object; 11 / 12 enable / disable the node (EnableNode / DisableNode).
void SeInstanceTimeLinePerformAction::PerformAction(SePtr<SeNodeBase> target, unsigned int action)
{
	SeNodeBase* const node = target.Get();
	switch (action)
	{
	case Action_StopAnim:
		if (node != 0 && node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI))
		{
			static_cast<SeInstanceAnimationStreamNode*>(node)->Stop();
		}
		break;
	case Action_PlayAnim:
		if (node != 0 && node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI))
		{
			RaceHandler_TriggerAnimationStream(SePtr<SeNodeBase>(node));
		}
		break;
	case Action_PauseAnim:
		if (node != 0 && node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI))
		{
			static_cast<SeInstanceAnimationStreamNode*>(node)->Pause();
		}
		break;
	case Action_OnTrigger:
		if (node != 0)
		{
			node->OnTrigger();
		}
		break;
	case Action_StopTrigger:
		if (node != 0)
		{
			node->OnStopTrigger();
		}
		break;
	case Action_PlayCameoDropAnim:
	case Action_CameoSpawnDropItem:
	{
		CameoObjectInstanceNode* cameo = static_cast<CameoObjectInstanceNode*>(
			FindAncestorThatDerivesFrom(CameoObjectInstanceNode::m_SE_RTTI));
		if (cameo == 0)
		{
			if (node == 0 || !node->DerivesFrom(CameoObjectInstanceNode::m_SE_RTTI))
			{
				break;
			}
			cameo = static_cast<CameoObjectInstanceNode*>(node);
		}
		CameoBehaviourBase* const behaviour = cameo->GetBehaviour();
		if (behaviour != 0)
		{
			Message message;
			message.m_id = action != 7 ? MSG_CAMEO_DROP_ITEM : MSG_CAMEO_PLAY_DROP_ANIM;
			static_cast<StateBase*>(behaviour)->OnMsg(&message);
		}
		break;
	}
	case Action_SetCameoFlag:
	case Action_UnSetCameoFlag:
	{
		CameoObjectInstanceNode* cameo = static_cast<CameoObjectInstanceNode*>(
			FindAncestorThatDerivesFrom(CameoObjectInstanceNode::m_SE_RTTI));
		if (cameo == 0)
		{
			if (node == 0 || !node->DerivesFrom(CameoObjectInstanceNode::m_SE_RTTI))
			{
				break;
			}
			cameo = static_cast<CameoObjectInstanceNode*>(node);
		}
		if (m_bitIndex >= 32)
		{
			break;
		}
		const unsigned int bit = 1u << m_bitIndex;
		if (action == Action_SetCameoFlag)
		{
			cameo->m_cameoFlags |= bit;
		}
		else
		{
			cameo->m_cameoFlags &= ~bit;
		}
		break;
	}
	case Action_Enable:
		if (node != 0)
		{
			EnableNode(SePtr<SeNodeBase>(node));
		}
		break;
	case Action_Disable:
		if (node != 0)
		{
			DisableNode(SePtr<SeNodeBase>(node));
		}
		break;
	}
}

void SeInstanceTimeLinePerformAction::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	const char* actionNames[13] =
	{
		"Action None", "Action Stop Anim", "Action Play Anim", "Action Pause Anim", "Action On Trigger",
		"Action Stop Trigger", "Action UpdateMonkeyBallRoll", "Action_PlayCameoDropAnim",
		"Action_CameoSpawnDropItem", "Action_SetCameoFlag", "Action_UnSetCameoFlag", "Action_Enable",
		"Action_Disable",
	};
	attributes->AddChild("Activation Action", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const startAction = attributes->AddChild("StartAction", SeDataType(0x506, 0, 0x7FFFFFFF), &m_startAction, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 13; ++i)
	{
		startAction->AddEnumValue(actionNames[i], static_cast<int>(i));
	}
	attributes->AddChild("StartRecipient", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_startRecipient, 1, -1, -1, 0);
	attributes->AddChild("StartUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_startUid, 1, -1, -1, 0);
	attributes->AddChild("Deactivation Action", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const endAction = attributes->AddChild("EndAction", SeDataType(0x506, 0, 0x7FFFFFFF), &m_endAction, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 13; ++i)
	{
		endAction->AddEnumValue(actionNames[i], static_cast<int>(i));
	}
	attributes->AddChild("EndRecipient", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_endRecipient, 1, -1, -1, 0);
	attributes->AddChild("EndUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_endUid, 1, -1, -1, 0);
	attributes->AddChild("Update Action", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const updateAction = attributes->AddChild("UpdateAction", SeDataType(0x506, 0, 0x7FFFFFFF), &m_updateAction, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 13; ++i)
	{
		updateAction->AddEnumValue(actionNames[i], static_cast<int>(i));
	}
	attributes->AddChild("Cameo flag to set", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const flag = attributes->AddChild("CameoFlag", SeDataType(0x506, 0, 0x7FFFFFFF), &m_bitIndex, 1, -1, -1, 0);
	const char* flagNames[32] =
	{
		"CameoFlag_RespawnAtEndOfSpline", "CameoFlag_AddRemainingTimeToSpawnTime", "CameoFlag_NeverRespawn",
		"CameoFlag_SplineTrackLeaderSpeed", "CameoFlag_DontMoveOnSplineInIdle", "CameoFlag_SplineMovementDisabled",
		"CameoFlag_UseSplineRollValue", "CameoFlag_AttackActive", "CameoFlag_Spare6", "CameoFlag_Spare7",
		"CameoFlag_Spare8", "CameoFlag_Spare9", "CameoFlag_Spare10", "CameoFlag_Spare11", "CameoFlag_Spare12",
		"CameoFlag_Spare13", "CameoFlag_Spare14", "CameoFlag_Spare15", "CameoFlag_Spare16", "CameoFlag_Spare17",
		"CameoFlag_Spare18", "CameoFlag_Spare19", "CameoFlag_Spare20", "CameoFlag_Spare21", "CameoFlag_Spare22",
		"CameoFlag_Spare23", "CameoFlag_Spare24", "CameoFlag_Spare25", "CameoFlag_Spare26", "CameoFlag_Spare27",
		"CameoFlag_Spare28", "CameoFlag_Spare29",
	};
	for (unsigned int i = 0; i < 32; ++i)
	{
		flag->AddEnumValue(flagNames[i], static_cast<int>(i));
	}
}
