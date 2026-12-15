#include "SeAudio_WwiseManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeAudio_Wwise_Environment_Node.h"
#include "SeAudio_Event_ParamControl.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlAudio_Wwise/Common/WwiseSdk.h"  // AK_EndOfEvent
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SoundParamCallBack.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"

void SeAudio_Wwise_ParamControl_InstanceNode::SetAudioOutputControllerMask(unsigned int mask)
{
	m_controllerMask = mask;
	if (m_registered != 0)
	{
		SlAudio_Wwise::SetGameObjControllerMask(m_gameObject, mask);
	}
}

int SeAudio_Wwise_ParamControl_InstanceNode::PostEvent(const char* name)
{
	if (m_registered == 0)
	{
		return 0;
	}
	return static_cast<int>(SlAudio_Wwise::PostEvent(name, m_gameObject, 0, 0));
}

int SeAudio_Wwise_ParamControl_InstanceNode::PostEvent(unsigned int id)
{
	if (m_registered == 0)
	{
		return 0;
	}
	return static_cast<int>(SlAudio_Wwise::PostEvent(id, m_gameObject, 0, 0));
}

// whether anything plays on the node's game object
int SeAudio_Wwise_ParamControl_InstanceNode::IsAnyEventPlaying()
{
	if (m_registered == 0)
	{
		return 0;
	}
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, 0);
	return count != 0;
}

void SeAudio_Wwise_ParamControl_InstanceNode::StopAll()
{
	SlAudio_Wwise::StopAll(m_gameObject);
}

int SeAudio_Wwise_ParamControl_InstanceNode::SetParameter(const char* name, float value)
{
	return SlAudio_Wwise::SetRTPCValue(name, value, m_gameObject);
}

int SeAudio_Wwise_ParamControl_InstanceNode::SetParameter(unsigned int id, float value)
{
	return SlAudio_Wwise::SetRTPCValue(id, value, m_gameObject);
}

int SeAudio_Wwise_ParamControl_InstanceNode::SetSwitch(unsigned int group, unsigned int state)
{
	return SlAudio_Wwise::SetSwitch(group, state, m_gameObject);
}

int SeAudio_Wwise_ParamControl_InstanceNode::IsPlaying(int event)
{
	if (m_registered == 0)
	{
		return 0;
	}
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return 0;
	}
	return IsPlaying(GetEvent(event));
}

void SeAudio_Wwise_ParamControl_InstanceNode::SetActiveListeners(unsigned int listeners)
{
	if (m_registered != 0)
	{
		SlAudio_Wwise::SetActiveListeners(m_gameObject, listeners);
	}
}

// A new parameter control: not registered with Wwise, no environment or data, its own callback
// object pointing back at it, no playing IDs, the first listener (mask 1).
SeAudio_Wwise_ParamControl_InstanceNode::SeAudio_Wwise_ParamControl_InstanceNode()
	: m_gameObject(0), m_registered(0),
	m_data(0), m_unknown194(0), m_unknown198(0)
{
	m_pCallBack = new SoundParamCallBack();
	static_cast<SoundParamCallBack*>(m_pCallBack.Get())->m_pNode = this;
	m_unknown170 = 0;
	m_unknown174 = 0;
	m_unknown178 = 0;
	m_unknown17C = 0;
	m_pEnvironment = 0;
	m_controllerMask = 1;
	m_pPlayingIDs = 0;
	m_numPlayingIDs = 0;
}

SE_RTTI* SeAudio_Wwise_ParamControl_InstanceNode::GetSE_RTTI() const  // 0x004FDBF0
{
	return &SeAudio_Wwise_ParamControl_InstanceNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_ParamControl_InstanceNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_ParamControl_InstanceNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_ParamControl_InstanceNode::GetManager() const  // 0x004FDC00
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_ParamControl_InstanceNode::GetManagerListVisible()  // 0x004FDC20
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_ParamControl_InstanceNode::GetMetaFileSerialise() const  // 0x004FDC30
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_ParamControl_InstanceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FDC40
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeAudio_Wwise_ParamControl_InstanceNode::CleanUp()
{
	if (m_pCallBack != 0)
	{
		SlAudio_Wwise::CancelEventCallBack(m_pCallBack);
	}
	if (m_registered != 0)
	{
		if (m_pEnvironment != 0)
		{
			m_pEnvironment->Reset();
			m_pEnvironment->SendValuesToWise();
		}
		m_registered = !SlAudio_Wwise::UnRegisterGameObj(m_gameObject);
	}
	SlAudio_WwiseCallBackObject* const callBack = m_pCallBack;
	if (callBack != 0)
	{
		delete callBack;
		m_pCallBack = 0;
	}
	SeAudio_Wwise_Environment_Object* const environment = m_pEnvironment;
	if (environment != 0)
	{
		delete environment;
		m_pEnvironment = 0;
	}
}

int SeAudio_Wwise_ParamControl_InstanceNode::OnScheduledForDeletion()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && m_pDefinition != 0 &&
		static_cast<const SeAudio_Wwise_ParamControl_DefinitionNode*>(m_pDefinition.Get())->m_environmental != 0
		&& SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->RemoveEnvironmentSubscriber(this);
	}
	CleanUp();
	unsigned int* const playing = m_pPlayingIDs;
	if (playing != 0)
	{
		// the playing IDs are an array, freed through the global allocator
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(playing, 1);
		m_pPlayingIDs = 0;
	}
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

void SeAudio_Wwise_ParamControl_InstanceNode::OnUpdate()
{
	// not in the original: needs a slower tick (60 Hz) but for its first update (SeAudio_Wwise_Event_InstanceNode::OnUpdate)
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs == 0 && m_registered != 0)
	{
		return;
	}
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return;
	}
	SeAudio_Wwise_ParamControl_DefinitionNode* const definition = static_cast<SeAudio_Wwise_ParamControl_DefinitionNode*>(m_pDefinition.Get());
	if (m_registered == 0)
	{
		const char* name = GetName();
		m_registered = SlAudio_Wwise::RegisterGameObj(m_gameObject, name);
		m_pEnvironment->SetObject(this);
		SlAudio_Wwise::SetGameObjControllerMask(m_gameObject, m_controllerMask);
	}
	if (definition->m_environmental != 0)
	{
		m_pEnvironment->SendValuesToWise();
	}
	if ((m_nodeFlags & SeNodeBaseFlag_InLimbo) != 0)
	{
		return;
	}
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, 0);
	unsigned int*& playing = m_pPlayingIDs;
	if (count > m_numPlayingIDs)
	{
		if (playing != 0)
		{
			MemFreeTemp(playing);
		}
		playing = new unsigned int[count];
		m_numPlayingIDs = count;
	}
	for (unsigned int i = 0; i < m_numPlayingIDs; ++i)
	{
		playing[i] = 0;
	}
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_gameObject, count, playing);
}

// a registered parameter control moves its game object to the node's world matrix for all
// listeners
void SeAudio_Wwise_ParamControl_InstanceNode::OnUpdateWorldTransform()
{
	if (m_registered != 0)
	{
		SlAudio_Wwise::SetGameObjPosition(m_gameObject, m_world, 0xFFFFFFFFu);
	}
	SeInstanceTransformNode::OnUpdateWorldTransform();
}

int SeAudio_Wwise_ParamControl_InstanceNode::OnReset()
{
	SlAudio_Wwise::CancelEventCallBack(m_pCallBack);
	SlAudio_Wwise::StopAll(m_gameObject);
	return SeInstanceTransformNode::OnReset();
}

// An environment object of its own the first time; nothing is playing yet.
int SeAudio_Wwise_ParamControl_InstanceNode::OnPostLoadResolve()
{
	if (m_pEnvironment == 0)
	{
		m_pEnvironment = new SeAudio_Wwise_Environment_Object();
	}
	m_numPlayingIDs = 0;
	return SeInstanceTransformNode::OnPostLoadResolve();
}

// whether one of the ids the node posted still plays the event
int SeAudio_Wwise_ParamControl_InstanceNode::IsPlaying(Wwise_ControlEvent* event)
{
	if (event == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < m_numPlayingIDs; ++i)
	{
		const unsigned int playingID = m_pPlayingIDs[i];
		if (playingID != 0 && event->m_wwiseID == SlAudio_Wwise::GetEventIDFromPlayingID(playingID))
		{
			return 1;
		}
	}
	return 0;
}

// the definition's event with the index
Wwise_ControlEvent* SeAudio_Wwise_ParamControl_InstanceNode::GetEvent(int index)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return 0;
	}
	SeAudio_Wwise_ParamControl_DefinitionNode* const definition = static_cast<SeAudio_Wwise_ParamControl_DefinitionNode*>(m_pDefinition.Get());
	Wwise_ControlEvent* event = definition->m_events.GetItemPtr(0);
	for (unsigned int i = 0; i < definition->m_events.GetSize(); ++i)
	{
		if (event != 0 && event->m_index == index)
		{
			return event;
		}
		++event;
	}
	return 0;
}

// posts the event unless it already plays (or when forced); 1 when posted
int SeAudio_Wwise_ParamControl_InstanceNode::PlayEvent(int index, unsigned int force)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0 || m_registered == 0)
	{
		return 0;
	}
	Wwise_ControlEvent* const event = GetEvent(index);
	if (event == 0 || (IsPlaying(event) != 0 && force == 0))
	{
		return 0;
	}
	SlAudio_Wwise::PostEvent(event->m_wwiseID, m_gameObject, AK_EndOfEvent,
		m_pCallBack);
	return 1;
}

// fades out every id the node posted that plays the event
int SeAudio_Wwise_ParamControl_InstanceNode::FadeEvent(int index, int fadeTime)
{
	const Wwise_ControlEvent* const event = GetEvent(index);
	if (event == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < m_numPlayingIDs; ++i)
	{
		const unsigned int playingID = m_pPlayingIDs[i];
		if (playingID != 0 && event->m_wwiseID == SlAudio_Wwise::GetEventIDFromPlayingID(playingID))
		{
			SlAudio_Wwise::StopPlayingID(m_pPlayingIDs[i], fadeTime);
		}
	}
	return 0;
}

// The instance's destructor cleans up its sounds and game object; the transform node's destructor
// runs after it.
SeAudio_Wwise_ParamControl_InstanceNode::~SeAudio_Wwise_ParamControl_InstanceNode()
{
	CleanUp();
}

// clears flag 0x2000 and takes the FNV-1 hash of the node name ("NoName" without one) as the
// game object id
int SeAudio_Wwise_ParamControl_InstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	const char* name = GetName();
	unsigned long hash = kFnvOffsetBasis;
	for (; *name != '\0'; ++name)
	{
		hash = hash * kFnvPrime ^ static_cast<long>(*name);
	}
	m_gameObject = hash;
	return 1;
}

// play (0x2B) and fade (0x2E) messages name an event index; a play that posts its event is
// handled here, everything else goes to the instance node
void SeAudio_Wwise_ParamControl_InstanceNode::OnMessage(SeMessageBase* message)
{
	if (message->m_kind == SeMessageKind_PlayEvent)
	{
		if (PlayEvent(message->m_value, 0) != 0)
		{
			return;
		}
	}
	else if (message->m_kind == SeMessageKind_FadeAudio)
	{
		if (FadeEvent(message->m_value, message->m_value) != 0)
		{
			return;
		}
	}
	SeInstanceNode::OnMessage(message);
}

// An instance made from the definition, and subscribed to the environments when it asks.
SePtr<SeInstanceNode> SeAudio_Wwise_ParamControl_DefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeAudio_Wwise_ParamControl_InstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeAudio_Wwise_ParamControl_InstanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeAudio_Wwise_ParamControl_InstanceNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	SeAudio_Wwise_ParamControl_InstanceNode* const node = instance.Get();
	InstanceData(node);
	if (m_environmental != 0 && node != 0 && SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->AddEnvironmentSubscriber(node);
	}
	return SePtr<SeInstanceNode>(instance.Get());
}

// the first instance whose data is the value, or none
SeAudio_Wwise_ParamControl_InstanceNode* SeAudio_Wwise_ParamControl_DefinitionNode::GetInstanceFromData(int data)
{
	for (unsigned int i = 0; i < GetInstances()->GetSize(); ++i)
	{
		const SePtr<SeAudio_Wwise_ParamControl_InstanceNode> instance = GetInstance(i);
		if (instance.Get() != 0 && instance->m_data == data)
		{
			return instance.Get();
		}
	}
	return 0;
}

SeAudio_Wwise_ParamControl_DefinitionNode::SeAudio_Wwise_ParamControl_DefinitionNode()
{
	m_events.DestroyAll();
	m_environmental = 0;
}

SE_RTTI* SeAudio_Wwise_ParamControl_DefinitionNode::GetSE_RTTI() const  // 0x004FE820
{
	return &SeAudio_Wwise_ParamControl_DefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_ParamControl_DefinitionNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_ParamControl_DefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_ParamControl_DefinitionNode::GetManager() const  // 0x004FE830
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_ParamControl_DefinitionNode::GetManagerListVisible()  // 0x004FE850
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_ParamControl_DefinitionNode::GetMetaFileSerialise() const  // 0x004FE860
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_ParamControl_DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FE870
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 19; the class's own override)
void SeAudio_Wwise_ParamControl_DefinitionNode::OnUpdate()
{
}

SeAudio_Wwise_ParamControl_DefinitionNode::~SeAudio_Wwise_ParamControl_DefinitionNode()
{
}

// A control event joins the list under its index, with the Wwise id of its name.
void SeAudio_Wwise_ParamControl_DefinitionNode::AddEvent(const SlStringT<char>& name, int index)
{
	Wwise_ControlEvent event;
	event.m_index = 0;
	event.m_wwiseID = 0;
	event.m_name.Clear();
	event.m_name = name;
	event.m_index = index;
	event.m_wwiseID = SlAudio_Wwise::GetIDFromString(name.AsChar());
	m_events.Add(event);
}
