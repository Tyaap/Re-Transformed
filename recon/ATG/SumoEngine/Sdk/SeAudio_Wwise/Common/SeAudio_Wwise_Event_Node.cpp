#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeAudio_WwiseManager.h"
#include "SeAudio_Wwise_Environment_Node.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlAudio_Wwise/Common/WwiseSdk.h"  // AK_EndOfEvent
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeAudio_Wwise_Event_Node.h"
#include "SeAudio_Wwise_ParamControlCallBack.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeAudio_Wwise_Listener_Node.h"
#include "SeAudio_Event_ParamControl.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlDebug.h"

// A sound emitter in the scene: its Wwise game object id is the FNV-1 hash of the node's name ("NoName"
// without one), registered on the first update (a field set while registered). The definition holds
// the event name (an SlStringT), whether the position is static, SimultaneousPlay, the attenuation
// scale and whether the emitter is Environmental. The instance has ApplyViewCulling, the callback
// object for events, the environment object, AttenuationScaleOverride (used when not 0) and the
// attenuation scale last sent. A hidden node (flag 0x2000000) or one without a definition does nothing.
// The node's own virtual function sends the world matrix as the game object's position while
// registered. SeAudio_WwiseManager's flag, when set, lets an event that may not play twice be posted
// again while the game object is still playing. every constant name is a guess.

// the definition registered with its manager
int SeAudio_Wwise_Event_DefinitionNode::OnCreate()
{
	m_playingId = 0;
	static_cast<SeAudio_WwiseManager*>(GetManager())->UpdateEventPicker(this);
	return 1;
}

// whether any sound of the event's game object is playing
int SeAudio_Wwise_Event_InstanceNode::IsPlaying()
{
	unsigned int playing = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, playing, 0);
	return playing != 0;
}

// fades out every sound still playing on the game object
void SeAudio_Wwise_Event_InstanceNode::FadeEvent(int fadeTime)
{
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, 0);
	if (count == 0)
	{
		return;
	}
	unsigned int* const playing = new unsigned int[count];
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, playing);
	for (unsigned int i = 0; i < count; ++i)
	{
		SlAudio_Wwise::StopPlayingID(playing[i], fadeTime);
	}
	delete[] playing;
}

// the listeners that hear the emitter, once it is registered
void SeAudio_Wwise_Event_InstanceNode::SetActiveListeners(unsigned int listenerMask)
{
	if (m_registered != 0)
	{
		SlAudio_Wwise::SetActiveListeners(m_gameObject, listenerMask);
	}
}

// Wwise reports on the emitter's events; the end of one (type 1) reaches only an empty function
void SeAudio_Wwise_EventCallBack::OnCallBack(unsigned int gameObject, int type, unsigned int*, float*)
{
}

SE_RTTI* SeAudio_Wwise_Event_DefinitionNode::GetSE_RTTI() const  // 0x004FC600
{
	return &SeAudio_Wwise_Event_DefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Event_DefinitionNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Event_DefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Event_DefinitionNode::GetManager() const  // 0x004FC610
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Event_DefinitionNode::GetManagerListVisible()  // 0x004FC630
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Event_DefinitionNode::GetMetaFileSerialise() const  // 0x004FC640
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Event_DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FC650
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeOnGameResult SeAudio_Wwise_Event_DefinitionNode::OnGameStop(unsigned int)
{
	m_triggered = 0;
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

SeAudio_Wwise_Event_InstanceNode::SeAudio_Wwise_Event_InstanceNode()
	: m_registered(0), m_gameObject(0), m_unknown168(0)
{
	m_pCallBack = new SeAudio_Wwise_EventCallBack();
	static_cast<SeAudio_Wwise_EventCallBack*>(m_pCallBack.Get())->m_pNode = this;
	m_viewCullingThresh = 0.0f;
	m_viewCulling = 0;
	m_pEnvironment = 0;
	m_attenuationOverride = 0.0f;
	m_unknown18C = 0;
	m_attenuationSent = -1.0f;
}

SE_RTTI* SeAudio_Wwise_Event_InstanceNode::GetSE_RTTI() const  // 0x004FC780
{
	return &SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Event_InstanceNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Event_InstanceNode::GetManager() const  // 0x004FC790
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Event_InstanceNode::GetManagerListVisible()  // 0x004FC7B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Event_InstanceNode::GetMetaFileSerialise() const  // 0x004FC7C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Event_InstanceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FC7D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeAudio_Wwise_Event_InstanceNode::OnDelete()
{
	unsigned long hash = kFnvOffsetBasis;
	for (const char* c = GetName(); *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<long>(*c);
	}
	m_gameObject = hash;
	SeInstanceNode::OnDelete();
}

void SeAudio_Wwise_Event_InstanceNode::CleanUp()
{
	if (m_pCallBack != 0)
	{
		SlAudio_Wwise::CancelEventCallBack(m_pCallBack);
	}
	if (m_registered != 0)
	{
		SlAudio_Wwise::StopAll(m_gameObject);
		m_registered = !SlAudio_Wwise::UnRegisterGameObj(m_gameObject);
		if (m_pEnvironment != 0)
		{
			m_pEnvironment->Reset();
			m_pEnvironment->SendValuesToWise();
		}
	}
	SeAudio_Wwise_Environment_Object* const environment = m_pEnvironment;
	if (environment != 0)
	{
		delete environment;
		m_pEnvironment = 0;
	}
	SlAudio_WwiseCallBackObject* const callBack = m_pCallBack;
	if (callBack != 0)
	{
		delete callBack;
		m_pCallBack = 0;
	}
}

int SeAudio_Wwise_Event_InstanceNode::OnScheduledForDeletion()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && m_pDefinition != 0
		&& static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get())->m_environmental != 0 && SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->RemoveEnvironmentSubscriber(this);
	}
	CleanUp();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

SeOnGameResult SeAudio_Wwise_Event_InstanceNode::OnGameStart(unsigned int type)
{
	SeOnGameResult result;
	if (type == 0)
	{
		if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
		{
			SlDebugPrintfNoLevel("/n SeAudio_Wwise_Event_InstanceNode: OnGameStart failed because instance has no definition, returning SeOnGameResult::Wait");
			result.m_flags = SeOnGameResult::Wait;
			return result;
		}
		if (static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get())->m_triggerType == kTriggerType_PlayOnStartUp &&
			(m_nodeFlags & SeNodeBaseFlag_UpdateActive) != 0)
		{
			OnTrigger();
		}
	}
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

void SeAudio_Wwise_Event_InstanceNode::OnStopTrigger()
{
	FadeEvent(100);
}

void SeAudio_Wwise_Event_InstanceNode::UpdatePosition(unsigned int)
{
	if (m_registered != 0)
	{
		SlAudio_Wwise::SetGameObjPosition(m_gameObject, m_world, 0xFFFFFFFF);
	}
}

// a static emitter only sends its position while the editor runs
void SeAudio_Wwise_Event_InstanceNode::OnUpdateWorldTransform()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return;
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0 || static_cast<SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get())->m_static == 0)
	{
		UpdatePosition(0);
	}
	SeInstanceTransformNode::OnUpdateWorldTransform();
}

// posts the definition's event; with a callback the callback object hears of its end
int SeAudio_Wwise_Event_InstanceNode::PostEventFromDef(unsigned int withCallBack)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return 0;
	}
	const SeAudio_Wwise_Event_DefinitionNode* const definition = static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get());
	const int allowRetrigger = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_allowRetrigger;
	if (definition->m_simultaneousPlay == 0)
	{
		unsigned int playing = 0;
		SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, playing, 0);
		if (playing != 0 && allowRetrigger == 0)
		{
			return 0;
		}
	}
	const SlStringT<char>& eventName = definition->m_eventName;
	if (eventName.m_pData == 0 || eventName.m_pData[0] == '\0')
	{
		return 0;
	}
	if (withCallBack == 0)
	{
		return static_cast<int>(SlAudio_Wwise::PostEvent(eventName.AsChar(), m_gameObject, 0, 0));
	}
	return static_cast<int>(SlAudio_Wwise::PostEvent(eventName.AsChar(), m_gameObject, AK_EndOfEvent,
		m_pCallBack));
}

int SeAudio_Wwise_Event_InstanceNode::PostEvent(unsigned int eventID, unsigned int withCallBack)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return 0;
	}
	if (static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get())->m_simultaneousPlay == 0)
	{
		unsigned int playing = 0;
		SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, playing, 0);
		if (playing != 0)
		{
			return 0;
		}
	}
	if (withCallBack != 0)
	{
		return static_cast<int>(SlAudio_Wwise::PostEvent(eventID, m_gameObject, AK_EndOfEvent,
			m_pCallBack));
	}
	return static_cast<int>(SlAudio_Wwise::PostEvent(eventID, m_gameObject, 0, 0));
}

void SeAudio_Wwise_Event_InstanceNode::PostEvent(const char* eventName, unsigned int withCallBack)
{
	PostEvent(static_cast<unsigned int>(SlAudio_Wwise::GetIDFromString(eventName)), withCallBack);
}

int SeAudio_Wwise_Event_InstanceNode::OnReset()
{
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, 0);
	unsigned int* const playing = new unsigned int[count];
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, playing);
	for (unsigned int i = 0; i < count; ++i)
	{
		SlAudio_Wwise::CancelEventCallBack(playing[i]);
	}
	delete[] playing;
	SlAudio_Wwise::StopAll(m_gameObject);
	SlAudio_Wwise::CancelEventCallBack(m_pCallBack);
	return SeInstanceTransformNode::OnReset();
}

// an event instance has its environment object from when it is loaded
int SeAudio_Wwise_Event_InstanceNode::OnPostLoadResolve()
{
	if (m_pEnvironment == 0)
	{
		m_pEnvironment = new SeAudio_Wwise_Environment_Object();
	}
	return SeInstanceTransformNode::OnPostLoadResolve();
}

void SeAudio_Wwise_Event_InstanceNode::OnActivateUpdate()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const SeAudio_Wwise_Event_DefinitionNode* const definition = static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0)
	{
		return;
	}
	if (!IsPlaying() && definition->m_triggerType == kTriggerType_PlayOnStartUp)
	{
		OnTrigger();
	}
}

void SeAudio_Wwise_Event_InstanceNode::OnDeactivateUpdate()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const SeAudio_Wwise_Event_DefinitionNode* const definition = static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0)
	{
		return;
	}
	if (IsPlaying() && definition->m_triggerType == kTriggerType_PlayOnStartUp)
	{
		OnStopTrigger();
	}
}

SeAudio_Wwise_Event_DefinitionNode::SeAudio_Wwise_Event_DefinitionNode()
{
	m_static = 0;
	m_triggered = 0;
	m_unknownD0 = 0;
	m_comboIndex = 0;
	m_prevComboIndex = 0;
	m_triggerType = kTriggerType_None;
	m_simultaneousPlay = 0;
	m_areaSound = 1;
	m_gameEvent = 0;
	m_eventName.Clear();
	m_unknown10C = 0.0f;
	m_playingId = 0;
	m_attenuationScale = 1.0f;
	m_environmental = 0;
}

// the emitter's Wwise object and callback dropped before the transform node goes
SeAudio_Wwise_Event_InstanceNode::~SeAudio_Wwise_Event_InstanceNode()
{
	CleanUp();
}

// A resolved event answers the trigger messages by posting (or, for 0x2E, fading out); what it
// does not take goes on to the base.
void SeAudio_Wwise_Event_InstanceNode::OnMessage(SeMessageBase* message)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return;
	}
	const SeAudio_Wwise_Event_DefinitionNode* const definition =
		static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get());
	switch (message->m_kind)
	{
	case SeMessageKind_CollisionTrigger:
		if (definition->m_triggerType == kTriggerType_CollisionTrigger)
		{
			SlAudio_Wwise::SetGameObjControllerMask(m_gameObject, message->m_id);
			PostEventFromDef(0);
			return;
		}
		break;
	case SeMessageKind_GameEvent:
		if (message->m_value == definition->m_gameEvent)
		{
			PostEventFromDef(1);
			return;
		}
		break;
	case SeMessageKind_PlayAudio:
		PostEventFromDef(0);
		break;
	case SeMessageKind_FadeAudio:
		FadeEvent(100);
		break;
	}
	SeInstanceNode::OnMessage(message);
}

// SeAudio_Wwise_Event_InstanceNode::OnTrigger: a resolved event (a definition and no pending definition,
// flag 0x2000000) updates, is told it plays and posts its event.
void SeAudio_Wwise_Event_InstanceNode::OnTrigger()
{
	if (GetDefinitionPtr() != 0)
	{
		OnUpdate();
		UpdatePosition(1);
		PostEventFromDef(1);
	}
}

// clears flag 0x2000 and takes the hash of the node's name as the game object id
int SeAudio_Wwise_Event_InstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	unsigned long hash = kFnvOffsetBasis;
	for (const char* c = GetName(); *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<long>(*c);
	}
	m_gameObject = hash;
	return 1;
}

SePtr<SeInstanceNode> SeAudio_Wwise_Event_DefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeAudio_Wwise_Event_InstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeAudio_Wwise_Event_InstanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeAudio_Wwise_Event_InstanceNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	SeAudio_Wwise_Event_InstanceNode* const node = instance.Get();
	InstanceData(node);
	if (m_environmental != 0 && node != 0 && SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->AddEnvironmentSubscriber(node);
	}
	return SePtr<SeInstanceNode>(instance.Get());
}

// The definition remembers the trigger and passes it to its instances.
void SeAudio_Wwise_Event_DefinitionNode::OnTrigger()
{
	m_triggered = 1;
	for (unsigned int i = 0; i < GetInstances()->GetSize(); ++i)
	{
		const SePtr<SeAudio_Wwise_Event_InstanceNode> instance = GetInstance(i);
		instance->OnTrigger();
	}
}

// a message for the definition goes to each of its instances first
void SeAudio_Wwise_Event_DefinitionNode::OnMessage(SeMessageBase* message)
{
	for (unsigned int i = 0; i < GetInstances()->GetSize(); ++i)
	{
		const SePtr<SeInstanceNode> instance(GetInstance(i).Get());
		instance->OnMessage(message);
	}
	SeDefinitionNode::OnMessage(message);
}

SeAudio_Wwise_Event_DefinitionNode::~SeAudio_Wwise_Event_DefinitionNode()
{
}

// Behind any plane of the first listener's camera the emitter is occluded: fully, or in proportion
// to how far behind over the threshold when there is one.
void SeAudio_Wwise_Event_InstanceNode::UpdateAudioViewCulling()
{
	const SeAudio_WwiseManager* const manager = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	if (manager->m_pListenerDefinition.Get() == 0 || manager->m_pListenerDefinition->GetInstances()->GetSize() == 0 ||
		manager->m_pListenerDefinition->GetInstance(0).Get() == 0)
	{
		return;
	}
	const SeAudio_Wwise_Listener_InstanceNode* const listener =
		static_cast<const SeAudio_Wwise_Listener_InstanceNode*>(manager->m_pListenerDefinition->GetInstance(0).Get());
	if (listener->GetAttachedCamera() == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4& position = m_world.row[3];
	for (int i = 0; i < 6; ++i)
	{
		const SeCameraPlane plane = listener->GetAttachedCamera()->m_frustumPlanes[i];
		const float distance = plane.DistanceTo(position);
		if (distance < 0.0f)
		{
			float occlusion = 1.0f;
			if (m_viewCullingThresh != 0.0f)
			{
				const float behind = -distance;
				if (behind / m_viewCullingThresh < 0.0f)
				{
					occlusion = 0.0f;
				}
				else
				{
					occlusion = behind / m_viewCullingThresh > 1.0f ? 1.0f : behind / m_viewCullingThresh;
				}
			}
			SlAudio_Wwise::SetObjectObstructionAndOcclusion(m_gameObject, 0, occlusion, 0.0f);
			return;
		}
	}
	SlAudio_Wwise::SetObjectObstructionAndOcclusion(m_gameObject, 0, 0.0f, 0.0f);
}

void SeAudio_Wwise_Event_InstanceNode::OnUpdate()
{
	// not in the original: held to the 60 Hz tick, as Wwise takes what it sends in its own frames (about 21 ms); but for
	// the first, which registers the object: the race's code calls it on a new sound, at any fast tick, to use it at once
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs == 0 && m_registered != 0)
	{
		return;
	}
	if (m_registered == 0)
	{
		m_registered = SlAudio_Wwise::RegisterGameObj(m_gameObject, GetName());
		m_pEnvironment->SetObject(this);
	}
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const SeAudio_Wwise_Event_DefinitionNode* const definition = static_cast<const SeAudio_Wwise_Event_DefinitionNode*>(m_pDefinition.Get());
	if (definition == 0)
	{
		return;
	}
	const float scale = m_attenuationOverride != 0.0f ? m_attenuationOverride
		: definition->m_attenuationScale;
	if (scale != m_attenuationSent)
	{
		SlAudio_Wwise::SetGameObjAttenuationScale(m_gameObject, scale);
		m_attenuationSent = scale;
	}
	if (m_viewCulling != 0)
	{
		UpdateAudioViewCulling();
	}
	if (definition->m_environmental != 0)
	{
		m_pEnvironment->SendValuesToWise();
	}
}
