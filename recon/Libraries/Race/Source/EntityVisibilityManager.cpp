#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "EntityVisibilityManager.h"
#include "Racer.h"
#include "SlRender/Common/SlRenderer.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeEntity.h"
#include "EntityVisibilityCallback.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "SeRender/Common/SeWindowCallbackData.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlModel/Common/SlModel.h"
#include "SlSceneManager/Common/SlSceneModel.h"
#include "SeCore/Common/SeTArray.h"
#include "EntityVisibilityTypes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include "SeRender/Common/SeWindow.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "SlMemory/Common/SlMemory.h"
#include "VehicleAudioTweaks.h"
#include <intrin.h>
#include <string.h>
#include <new>
#include <stdlib.h>
#include "SeCore/Common/SeTickRate.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kInfoFlag_Fade = 1,
		kInfoFlag_Colour = 2,
		kInfoFlag_TeamHidden = 4,
		kInfoFlag_Callback = 8
	};

	const unsigned int kNumSlots = 5;

	enum FadeState
	{
		kFade_In = 0,
		kFade_Out = 1,
		kFade_Shown = 2,
		kFade_Hidden = 3
	};
}

float g_EntityVisibility_FadeInTime = 1.5f;  // 0x00B68364  (1.5)
float g_EntityVisibility_FadeOutTime = 2.0f;  // 0x00B68424  (2)
float g_EntityVisibility_NearDistance = -200.0f;  // 0x00B68490  (-200)
float g_EntityVisibility_FarDistance = 500.0f;  // 0x00B68494  (500)
// An info (0x138 bytes) watches one entity node placed on the track by its own racing line tracker. It keeps a colour
// and, for up to five racers seen in viewports, a slot (0x2C bytes): two colours (one per buffer), the fade timer, the
// fade state and the racer. Flags: 1 fade by distance, 2 colour by game type, 4 racers in its drive mode never see it,
// 8 tell the callback. It asks for OnInit.
// The fade: within -200 .. 500 m of track distance from the racer it fades in over 1.5 s (state 0 to 2, shown), else out
// over 2 s (state 1 to 3, hidden).
// The manager (count and infos) writes the main thread buffer, toggled each update, and queues a render task that hands
// it to the render side; the render callback pushes the viewport racer's colour to the models (the buffer last pushed
// is kept).
EntityVisibilityManager EntityVisibilityManager::ms_Singleton;  // 0x00B684B4

// not in the original: the tick of the update that wrote the buffer the render side has (SeTickRate::
// FrameOffsetSince: the fades are drawn at the frame's time from it)
static unsigned int g_EntityVisibility_renderTick = 0;

// the render task: the render side takes the buffer the main thread just wrote (the data word; not in the original:
// with the update's tick after it)
void EntityVisibilityManager::OnUpdatedColourMul_Task(SlRenderContext&, void* data)
{
	m_renderBuffer = static_cast<const unsigned int*>(data)[0];
	g_EntityVisibility_renderTick = static_cast<const unsigned int*>(data)[1];
}

// on the render thread: a record for an entity already listed replaces that entity's record
void EntityVisibilityManager::AddEntityTask(SlRenderContext&, void* data)
{
	EntityVisibilityInfo* record = static_cast<EntityVisibilityInfo*>(data);
	if (record == 0)
	{
		return;
	}
	const SlMutexLock lock(m_infosLock);
	for (unsigned int i = 0; i != m_infos.GetSize(); ++i)
	{
		if (m_infos[i]->m_node.Get() == record->m_node.Get())
		{
			m_replaced.push_back(m_infos[i]);  // (the original deleted it and its tracker here)
			m_infos[i] = record;
			return;
		}
	}
	m_infos.Add(record);
}

void EntityVisibilityManager::DeleteReplaced()
{
	std::vector<EntityVisibilityInfo*> replaced;
	{
		const SlMutexLock lock(m_infosLock);
		replaced.swap(m_replaced);
	}
	for (unsigned int i = 0; i < replaced.size(); ++i)
	{
		delete replaced[i]->m_pTracker;
		delete replaced[i];
	}
}

// the default constructor leaves the channels as they are
EntityVisibilityColour::EntityVisibilityColour()
{
}

// A racer's colour reaches the entity's models: a new colour is kept and pushed to the models of
// the collected nodes (SeInstanceEntityNode::SetColourMul); then every node's model instance (the
// model reference of the object) gets its "transparency" constants set to their own values times the
// colour's alpha (the first time, capture, the values are read from the model first) and is marked
// changed.

void EntityVisibilityInfo::UpdateColourMul(SlRenderContext& context, const EntityVisibilityColour& colour, bool capture)
{
	if (m_colour[0] != colour[0] || m_colour[1] != colour[1] || m_colour[2] != colour[2] || m_colour[3] != colour[3])
	{
		m_colour = colour;
		SeInstanceEntityNode::SetColourMul(context, m_nodes, m_colour, 1);
	}
	const float alpha = m_colour[3];
	// not in the original: the first draw reads them whichever buffer it is (it would have written zeros)
	capture = capture || m_captured == 0;
	for (unsigned int node = 0; node != m_nodes.GetSize(); ++node)
	{
		SlModel* const instance = static_cast<SeInstanceEntityNode*>(m_nodes[node])->m_pSceneEntity->GetModel().Get();
		if (instance != 0)
		{
			m_captured = 1;
			++instance->m_frame;
			float* const constants = instance->m_pBoneFloats;
			for (unsigned int i = 0; i != m_constants.size(); ++i)
			{
				if (capture)
				{
					m_constants[i].m_value = constants[m_constants[i].m_index];
				}
				if (m_constants[i].m_index < instance->m_pResource->m_userFloatCount)
				{
					constants[m_constants[i].m_index] = m_constants[i].m_value * alpha;
				}
			}
		}
	}
}

void EntityVisibilityManager::OnSeCallback(SeCallback callback, void* data)
{
	if (RaceHandler::m_pWorld == 0 || callback != SeCallback_PreRender)
	{
		return;
	}
	const SeWindowCallbackData* const windowData = static_cast<const SeWindowCallbackData*>(data);
	const SeWindowNode* const window = windowData->m_pWindow;
	if (window == 0)
	{
		return;
	}
	const Racer* const racer = RaceHandler::m_pWorld->m_pCameraManager->GetRacerForViewport(window);
	if (racer == 0)
	{
		return;
	}
	const int view = static_cast<int>(racer->m_view);
	// Not in the original: a fading slot's alpha is drawn at the frame's time: the update's alpha moved on along its
	// fade by how far the frame is past the update (the fades are linear timers), so it changes every display frame
	// without lagging.
	float offset = SeTickRate::FrameOffsetSince(g_EntityVisibility_renderTick);
	offset = SeTickRate::ClampFrameOffset(offset);
	for (unsigned int i = 0; i != m_infos.GetSize(); ++i)
	{
		EntityVisibilityInfo* const info = m_infos[i];
		// not in the original: the test (the main thread is still filling the record's lists)
		if (info->m_initPending != 0)
		{
			continue;
		}
		const EntityVisibilityColour& pushed = info->m_slots[view].m_colours[m_renderBuffer];
		const float rate = info->m_alphaRate[view][m_renderBuffer & 1];
		if (rate == 0.0f || offset == 0.0f)
		{
			info->UpdateColourMul(*windowData->m_pContext, pushed, m_pushedBuffer != m_renderBuffer);
			continue;
		}
		EntityVisibilityColour colour;
		colour = pushed;
		const float alpha = pushed[3] + rate * offset;
		colour[3] = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
		++SeTickRate::g_statVisibilityBlends;
		info->UpdateColourMul(*windowData->m_pContext, colour, m_pushedBuffer != m_renderBuffer);
	}
	m_pushedBuffer = m_renderBuffer;
}

EntityVisibilityInfo::EntityVisibilityInfo()
	: m_colour(SlColourStatic<SlColourfRGBA>::WHITE)
{
	m_node = static_cast<SeGraphNode*>(0);
	m_initPending = 1;
	m_captured = 0;
	m_flags = kInfoFlag_Fade;
	m_driveMode = eDriveMode_Any;
	m_pTracker = 0;
	m_pCallback = 0;
	memset(m_alphaRate, 0, sizeof(m_alphaRate));  // not in the original
}

EntityVisibilityInfo::~EntityVisibilityInfo()
{
	m_node = static_cast<SeGraphNode*>(0);
	m_animator = static_cast<SeNodeBase*>(0);
	m_constants.clear();
}

EntityVisibilityManager::~EntityVisibilityManager()
{
	DeleteReplaced();
	for (unsigned int i = 0; i < m_infos.GetSize(); ++i)
	{
		NavRacingLineTracker* const tracker = m_infos[i]->m_pTracker;
		if (tracker != 0)
		{
			delete tracker;
			m_infos[i]->m_pTracker = 0;
		}
	}
	m_infos.DeleteAll();
}

void EntityVisibilityInfo::OnInit()
{
	SeGraphNode* const node = m_node.Get();
	if (node == 0 || Siff::NavData::Navigation::s_pNavigation == 0 || m_pTracker == 0)
	{
		return;
	}
	m_nodes.Add(node);
	SeGraphNodeFindVisitor visitor = { &m_nodes };
	m_node->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	SlSimdMath::SlVector4 location = static_cast<SeInstanceTransformNode*>(m_node.Get())->m_world.row[3];
	const SePtr<SeNodeBase > trackLocation = m_node->FindChildWithTag("TrackLocation");
	if (trackLocation.Get() != 0)
	{
		location = SlSimdMath::SlVector4(static_cast<SeInstanceTransformNode*>(trackLocation.Get())->m_world.row[3]);
	}
	if ((m_flags & kInfoFlag_TeamHidden) == 0 && m_driveMode != eDriveMode_Any)
	{
		const eDriveMode mode = m_driveMode;
		FindRacingLineParams params;
		params.m_position = location;
		unsigned int lines;
		if (mode == eDriveMode_Plane)
		{
			lines = 8;
		}
		else
		{
			lines = 32;
			if (mode != eDriveMode_Boat)
			{
				lines = 16;
			}
		}
		params.m_lineMaskPicked = lines;
		params.m_lineMask = lines;
		m_pTracker->PickRandomSafeRacingLine(params);
	}
	m_pTracker->UpdatePosition(location, 0);
	m_animator = SePtr<SeNodeBase>(m_node->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI));
	const SlSkeletonPose* const pose = m_animator.Get() != 0 ? static_cast<SeInstanceAnimatorNode*>(m_animator.Get())->m_pAnim : 0;
	if (pose != 0)
	{
		const SlSkeleton* const skeleton = pose->m_pSkeleton;
		if (skeleton != 0)
		{
			for (unsigned int track = 0; track != skeleton->GetChannelCount(); ++track)
			{
				if (strcmp(skeleton->m_pChannelAttributeNames[track], "transparency") == 0)
				{
					EntityVisibilityConstant constant;
					constant.m_value = 0.0f;
					constant.m_index = track;
					m_constants.push_back(constant);
				}
			}
		}
	}
	int slot = 0;
	for (unsigned int viewport = 0; viewport != RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse; ++viewport)
	{
		Racer* const racer = RaceHandler::m_pWorld->m_pCameraManager->GetRacerForViewport(
			RaceHandler::m_pWorld->m_pCameraManager->GetViewportWindow(viewport).Get());
		if (racer != 0 && slot < 5)
		{
			m_slots[slot].m_pRacer = racer;
			++slot;
		}
	}
	// Not in the original: last (it was cleared before the constants were listed), for the render thread leaves the
	// record alone until then.
	_InterlockedExchange(&m_initPending, 0);
}

void EntityVisibilityManager::Attach_Task(SlRenderContext& context, void*)
{
	if (SeWindowManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeWindowManager::ms_pSE_RTTI_SINGLETON->AddWindowCallback(context, 0, this);
		SeWindowManager::ms_pSE_RTTI_SINGLETON->AddWindowCallback(context, 1, this);
		m_attached = 1;
	}
}

// the manager attaches itself to the windows first (once, on the render thread); a new visibility record holds the entity,
// its drive mode, its flags, its own racing-line tracker and its callback, and joins the list on the render thread.
void EntityVisibilityManager::AddEntity(SeNodeBase* entity, int driveMode, unsigned int flags, EntityVisibilityCallback* callback)
{
	if (m_attached == 0)
	{
		SlRenderer::AddRenderTask(this, &EntityVisibilityManager::Attach_Task, 0, 0);
	}
	EntityVisibilityInfo* const record = new (16) EntityVisibilityInfo();
	if (record == 0)
	{
		return;
	}
	record->m_node = static_cast<SeGraphNode*>(entity);
	record->m_flags = flags;
	record->m_driveMode = static_cast<eDriveMode>(driveMode);
	record->m_pTracker = new (16) NavRacingLineTracker();
	record->m_pCallback = callback;
	SlRenderer::AddRenderTask(this, &EntityVisibilityManager::AddEntityTask, record, 0);
}

void EntityVisibilityInfo::UpdateCallbacks(unsigned int buffer)
{
	if (m_initPending != 0)
	{
		OnInit();
	}
	if (m_pCallback == 0)
	{
		return;
	}
	for (unsigned int i = 0; i != kNumSlots; ++i)
	{
		if (m_slots[i].m_pRacer != 0)
		{
			m_pCallback->UpdateVisibility(static_cast<SeInstanceEntityNode*>(m_node.Get()), m_slots[i].m_colours[buffer]);
		}
	}
}

void EntityVisibilityInfo::UpdateMainThreadColour(unsigned int buffer)
{
	if (m_initPending != 0)
	{
		OnInit();
	}
	Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
	for (unsigned int i = 0; i != kNumSlots; ++i)
	{
		if (m_slots[i].m_pRacer == 0 || m_slots[i].m_pRacer->m_lineTracker.m_location.m_pLine == 0 || gameType == 0)
		{
			continue;
		}
		if (gameType->GetEntityColour(m_slots[i].m_colours[buffer], SePtr<SeInstanceEntityNode>(static_cast<SeInstanceEntityNode*>(m_node.Get())), i) != 0)
		{
			m_alphaRate[i][buffer & 1] = 0.0f;  // not in the original: the game type's colour is drawn as it is
		}
	}
}

void EntityVisibilityInfo::UpdateMainThreadAlpha(unsigned int buffer)
{
	if (m_initPending != 0)
	{
		OnInit();
	}
	const SeGraphNode* const node = m_node.Get();
	if (node != 0 && (node->m_nodeFlags & SeNodeBaseFlag_Enabled) == 0)
	{
		memset(m_alphaRate, 0, sizeof(m_alphaRate));  // not in the original: nothing fades
		return;
	}
	for (unsigned int i = 0; i < kNumSlots; ++i)
	{
		EntityVisibilitySlot& slot = m_slots[i];
		const Racer* const racer = slot.m_pRacer;
		if (racer == 0 || racer->m_lineTracker.m_location.m_pLine == 0)
		{
			m_alphaRate[i][0] = m_alphaRate[i][1] = 0.0f;  // not in the original
			continue;
		}
		// the alpha of the other buffer's colour
		float alpha = slot.m_colours[buffer ^ 1][3];
		const float distance = racer->m_lineTracker.GetTrackDistToMetres(&m_pTracker->m_location);
		bool inRange = g_EntityVisibility_NearDistance < distance && distance < g_EntityVisibility_FarDistance;
		if (racer->m_driveMode == m_driveMode && (m_flags & kInfoFlag_TeamHidden) != 0)
		{
			inRange = false;
		}
		float& timer = slot.m_fadeTime;
		int& state = slot.m_state;
		switch (state)
		{
		case kFade_In:
			timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + timer;
			alpha = timer / g_EntityVisibility_FadeInTime;
			if (!(alpha < 1.0f))
			{
				alpha = 1.0f;
			}
			if (g_EntityVisibility_FadeInTime < timer)
			{
				state = kFade_Shown;
			}
			break;
		case kFade_Out:
			timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + timer;
			alpha = timer / g_EntityVisibility_FadeOutTime;
			if (!(alpha < 1.0f))
			{
				alpha = 1.0f;
			}
			alpha = 1.0f - alpha;
			if (g_EntityVisibility_FadeOutTime < timer)
			{
				state = kFade_Hidden;
			}
			break;
		case kFade_Shown:
			if (!inRange)
			{
				state = kFade_Out;
				timer = 0.0f;
			}
			break;
		case kFade_Hidden:
			if (inRange)
			{
				state = kFade_In;
				timer = 0.0f;
			}
			break;
		}
		slot.m_colours[buffer][3] = alpha;
		// not in the original: the fade's speed from the update on (a fade switched on here starts at this update)
		m_alphaRate[i][buffer & 1] = state == kFade_In ? 1.0f / g_EntityVisibility_FadeInTime
			: (state == kFade_Out ? -1.0f / g_EntityVisibility_FadeOutTime : 0.0f);
	}
}

void EntityVisibilityManager::OnMainThreadUpdate()
{
	if (RaceHandler::m_pWorld == 0 || Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return;
	}
	DeleteReplaced();
	m_updating.clear();
	{
		const SlMutexLock lock(m_infosLock);
		for (unsigned int i = 0; i != m_infos.GetSize(); ++i)
		{
			m_updating.push_back(m_infos[i]);
		}
	}
	for (unsigned int i = 0; i != m_updating.size(); ++i)
	{
		EntityVisibilityInfo* const info = m_updating[i];
		if ((info->m_flags & kInfoFlag_Fade) != 0)
		{
			info->UpdateMainThreadAlpha(m_mainBuffer);
		}
		if ((info->m_flags & kInfoFlag_Colour) != 0)
		{
			info->UpdateMainThreadColour(m_mainBuffer);
		}
		if ((info->m_flags & kInfoFlag_Callback) != 0)
		{
			info->UpdateCallbacks(m_mainBuffer);
		}
	}
	const unsigned int handed[2] = { static_cast<unsigned int>(m_mainBuffer), SeTickRate::g_simTick };
	SlRenderer::AddRenderTask(this, &EntityVisibilityManager::OnUpdatedColourMul_Task, handed, sizeof(handed));
	m_mainBuffer ^= 1;
}
