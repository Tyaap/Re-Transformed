#include "CameoBehaviourDropper.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Message.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Entering the dropper behaviour runs the animated hazard's OnEnter and then resets the dropper
// (its virtual Reset).

unsigned int g_CameoDropper_IdleTimeLine = Hash("Idle");                                    // 0x00C50D50 (a hash made at start-up)
unsigned int g_CameoDropper_WarnTimeLine = Hash("ActiveStart");                                    // 0x00C50D54 (a hash made at start-up)
unsigned int g_ActiveIdleHash = Hash("ActiveIdle");                                            // 0x00C50D58
unsigned int g_ActiveEndHash = Hash("ActiveEnd");                                             // 0x00C50D5C
unsigned int g_HitHash_2 = Hash("Hit");                                                 // 0x00C50D60
unsigned int g_CameoDropper_MoveTimeLine = Hash("Move");                                    // 0x00C50D64 (a hash made at start-up)
unsigned int g_ActiveMoveHash = Hash("ActiveMove");                                            // 0x00C50D68
unsigned int g_CameoDropper_DropTimeLine = Hash("Drop");                                    // 0x00C50D6C (a hash made at start-up)
unsigned int g_CameoDropper_MoveAnim = Hash("DropControl");                                        // 0x00C50D70 (a hash made at start-up)

namespace
{
	const int kDropper_MaxDropItems = 0x20;
}

CameoBehaviourDropper::CameoBehaviourDropper()
{
}

CameoBehaviourDropper::~CameoBehaviourDropper()
{
}

void CameoBehaviourDropper::OnEnter()
{
	CameoBehaviourAnimatedHazard::OnEnter();
	Reset();
}

void CameoBehaviourDropper::UpdateSplinePosition()
{
	CameoBehaviourAnimatedHazard::UpdateSplinePosition();
}

// BeginMovement shows the node of the dropper's moving animation and goes to the moving state (5).
void CameoBehaviourDropper::BeginMovement()
{
	const int rows = static_cast<int>(m_timeLines.size());
	for (int i = 0; i != rows; ++i)
	{
		if (m_timeLines[i].m_hash != g_CameoDropper_MoveAnim)
		{
			continue;
		}
		const CameoTimeLine* const row = &m_timeLines[i];
		if (row != 0)
		{
			SeInstanceTimelineNode* const node = row->m_node.Get();
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		break;
	}
	m_hazardState = kState_Moving;
}

// OnUpdate: while the cameo object is live the closest racers are updated and, outside the idle
// states (0, 6, and 1 / 3 when the object hides them, flag 0x10), the spline position too. The
// states: 0 shows the parts and plays the idle time line, or the move one and moves; 1 waits for a
// racer near enough, then plays the warning (2) or moves; 2 moves when its time line ends; 5 drops
// again (state 12) past the full time when the object repeats (flag 4); 7 goes back to 5 when the
// time line ends; 12 starts over when it no longer repeats.
void CameoBehaviourDropper::OnUpdate()
{
	StateBase::OnUpdate();
	if (m_object->m_animator.Get() == 0)
	{
		return;
	}
	UpdateClosestRacers();
	if (m_hazardState != kState_Exploded && m_hazardState != kState_Start && ((m_object->m_cameoFlags & 0x10) == 0 || (m_hazardState != kState_Idle && m_hazardState != kState_ActiveIdle)))
	{
		UpdateSplinePosition();
	}
	switch (m_hazardState)
	{
	case kState_Start:
		m_timer = 0.0f;
		for (unsigned int i = 0; i < m_triggers.GetSize(); ++i)
		{
			SeGraphNode* const part = m_triggers[i];
			part->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
		}
		if (PlayTimeLine(g_CameoDropper_IdleTimeLine, 1, -1.0f) == 0 && PlayTimeLine(g_CameoDropper_MoveTimeLine, 1, -1.0f) != 0)
		{
			BeginMovement();
			return;
		}
		m_hazardState = kState_Idle;
		break;
	case kState_Idle:
		if (IsRacerWithinActivateRadius(0) != 0)
		{
			if (PlayTimeLine(g_CameoDropper_WarnTimeLine, 0, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveStart;
				return;
			}
			PlayTimeLine(g_CameoDropper_MoveTimeLine, 1, -1.0f);
			BeginMovement();
			return;
		}
		break;
	case kState_ActiveStart:
	{
		const SeInstanceAnimationStreamNode* const timeLine = m_animation;
		if (timeLine == 0 || timeLine->m_playing == 0)
		{
			PlayTimeLine(g_CameoDropper_MoveTimeLine, 1, -1.0f);
			BeginMovement();
			return;
		}
		break;
	}
	case kState_Moving:
		if ((m_object->m_cameoFlags & 4) != 0 && m_splinePosition >= 1.0f)
		{
			PlayTimeLine(g_CameoDropper_IdleTimeLine, 1, -1.0f);
			m_hazardState = kState_Waiting;
			return;
		}
		break;
	case kState_Dropping:
	{
		const SeInstanceAnimationStreamNode* const timeLine = m_animation;
		if (timeLine == 0 || timeLine->m_playing == 0)
		{
			PlayTimeLine(g_CameoDropper_MoveTimeLine, 1, -1.0f);
			m_hazardState = kState_Moving;
			return;
		}
		break;
	}
	case kState_Waiting:
		if ((m_object->m_cameoFlags & 4) == 0)
		{
			m_hazardState = kState_Start;
			return;
		}
		break;
	}
}

// DropItem: the next weapon pod of the drop cache is switched on, placed on the ground found by a
// ray along the object's up axis (or at the object when there is none), and given its pod hash.
void CameoBehaviourDropper::DropItem()
{
	using namespace SlSimdMath;
	if (m_nextDropItem < kDropper_MaxDropItems)
	{
		const SePtr<WeaponPodInstanceNode> item = m_object->GetDropItem(m_nextDropItem);
		WeaponPodInstanceNode* const pod = item.Get();
		if (pod != 0 && pod->DerivesFrom(WeaponPodInstanceNode::m_SE_RTTI) != 0)
		{
			pod->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			const CameoObjectInstanceNode* const object = m_object.Get();
			const SlVector4 direction = SlVec(object->m_world.row[1]) * SlVec::Splat(-5.0f);
			if (m_ray.RayCast(object->m_world.row[3], direction, CollisionTypes_World, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
			{
				const SlCollisionRayCastResult* const hit = m_ray.m_pResults;
				const SlVec up(hit->m_normal);
				const SlVec forward(m_object->m_world.row[2]);
				SlMatN(Cross3(forward, up), up, forward, SlVec(hit->m_point)).Store(pod->m_local);
				pod->m_bLocalChanged = 1;
				pod->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(pod->m_initialMatrix, pod->m_local);
				}
			}
			else
			{
				SlSimdMath::CopyMatrix(pod->m_local, m_object->m_world);
				pod->m_bLocalChanged = 1;
				pod->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(pod->m_initialMatrix, pod->m_local);
				}
			}
			pod->SetWeaponPodHash(0x54D8412F);
			pod->OnUpdateWorldTransform();
		}
		++m_nextDropItem;
	}
	else
	{
		SlDebugPrintfNoLevel("\n CameoBehaviourDropper::DropItem(), Ran out of items in the drop cache");
	}
}

// Reset: the drop counters cleared and every drop item of the cameo object switched off (flag 1 of
// its node flags cleared).
void CameoBehaviourDropper::Reset()
{
	m_nextDropItem = 0;
	m_resumeState = 0;
	for (int i = 0; i < kDropper_MaxDropItems; ++i)
	{
		const SePtr<WeaponPodInstanceNode> item = m_object->GetDropItem(i);
		WeaponPodInstanceNode* const node = item.Get();
		if (node == 0)
		{
			continue;
		}
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// OnMsg: message 0x30 starts the drop time line of a moving dropper (state 5, then 7); message
// 0x31 drops the item.
void CameoBehaviourDropper::OnMsg(Message* message)
{
	switch (message->m_id)
	{
	case MSG_CAMEO_PLAY_DROP_ANIM:
		if (m_hazardState == kState_Moving)
		{
			PlayTimeLine(g_CameoDropper_DropTimeLine, 0, -1.0f);
			m_hazardState = kState_Dropping;
		}
		break;
	case MSG_CAMEO_DROP_ITEM:
		DropItem();
		break;
	}
}
