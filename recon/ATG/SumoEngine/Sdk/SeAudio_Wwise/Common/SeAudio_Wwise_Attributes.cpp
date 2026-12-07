#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_SoundBank_Node.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeAudio_WwiseManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeAudio_Wwise_ParamControlCallBack.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled. Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).
// The editor attributes of the event definition (its event name, picker, flags and trigger / game
// event choices from the tables of 4 trigger types and 2 game events), the environment instance
// (its volume shape and transition length) and the event volume instance (its shape: sphere radius,
// box half bounds or line end points, and its matrices). Each also files its class under "Audio"
// (in the class information).

class SeMenu;

extern const char* g_SeAudio_GameEventNames[2] = { "kAudioEvent_None", "kSomeGameSpecificEvent" };                 // 0x00AF0008
extern const char* g_SeAudio_TriggerTypeNames[4] = { "kTriggerType_None", "kTriggerType_PlayOnStartUp", "kTriggerType_GameEventTrigger", "kTriggerType_CollisionTrigger" }; // 0x00AF0010

// a loaded event definition starts with its flags and previous combo choice cleared
int SeAudio_Wwise_Event_DefinitionNode::OnCreatedObjectFromFile()
{
	m_prevComboIndex = 0;
	m_comboIndex = 0;
	return 1;
}

int SeAudio_Wwise_Environment_DefinitionNode::OnCreatedObjectFromFile()
{
	OnCreate();
	SetVolumeRTCPFromEnvironmentName();
	return 1;
}

void SeAudio_WwiseManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F63D0
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

// Once loaded, an event (or parameter control) instance makes the callback object Wwise reports
// to (8 bytes: its vtable, the node), hashes its name for the Wwise object (FNV-1, "NoName" for
// none) and makes its environment object (0x48 bytes) bound to the node.
int SeAudio_Wwise_Event_InstanceNode::OnCreatedObjectFromFile()
{
	SeAudio_Wwise_EventCallBack* const callBack = new SeAudio_Wwise_EventCallBack();
	m_pCallBack = callBack;
	static_cast<SeAudio_Wwise_EventCallBack*>(m_pCallBack.Get())->m_pNode = this;
	const char* name = GetName();
	unsigned int hash = kFnvOffsetBasis;
	for (; *name != '\0'; ++name)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*name);
	}
	m_gameObject = hash;
	SeAudio_Wwise_Environment_Object* const environment = new SeAudio_Wwise_Environment_Object();
	m_pEnvironment = environment;
	m_pEnvironment->SetObject(this);
	return 1;
}

// A new event node: not registered with Wwise, no environment, its own event callback pointing
// back at it, no view culling, no attenuation override and none sent yet (-1).

void SeAudio_Wwise_Listener_DefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F6510
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

void SeAudio_Wwise_Listener_InstanceNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F6520
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

void SeAudio_Wwise_ParamControl_DefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F6530
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

int SeAudio_Wwise_ParamControl_InstanceNode::OnCreatedObjectFromFile()
{
	SeAudio_Wwise_ParamControlCallBack* const callBack = new SeAudio_Wwise_ParamControlCallBack();
	m_pCallBack = callBack;
	static_cast<SeAudio_Wwise_ParamControlCallBack*>(m_pCallBack.Get())->m_pNode = this;
	const char* name = GetName();
	unsigned int hash = kFnvOffsetBasis;
	for (; *name != '\0'; ++name)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*name);
	}
	m_gameObject = hash;
	SeAudio_Wwise_Environment_Object* const environment = new SeAudio_Wwise_Environment_Object();
	m_pEnvironment = environment;
	m_pEnvironment->SetObject(this);
	return 1;
}

void SeAudio_Wwise_ParamControl_InstanceNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F6660
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

void SeAudio_Wwise_Event_Volume_DefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F6670
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeAudio_Wwise_Event_Volume_DefinitionNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeAudio_WwiseManager::OnCreatedObjectFromFile()
{
	SoundManagerCallBack* const callBack = new SoundManagerCallBack();
	m_pCallbackObject = callBack;
	callBack->m_pManager = this;
	return 1;
}

void SeAudio_Wwise_SoundBank_InstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
	attributes->AddChild("Bank_Name", SeDataType(0x1000000B, 0, 0x7FFFFFFF), &m_bankName, 1, -1, -1, 0);
	attributes->AddChild("BankFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_bankFlags, 1, -1, -1, 0);
	attributes->AddChild("Initialisation_Bank", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_bankFlags, 1, 1, -1, 0);
	attributes->AddChild("PrepareLoad", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_bankFlags, 1, 3, -1, 0);
}

void SeAudio_Wwise_Event_InstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
	attributes->AddChild("Audio_Properties", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("ApplyViewCulling", SeDataType(773, 0, 0x7FFFFFFF), &m_viewCulling, 1, -1, -1, 0);
	attributes->AddChild("ViewCullingThresh", SeDataType(7, 0, 0x7FFFFFFF), &m_viewCullingThresh, 1, -1, -1, 0);
	attributes->AddChild("AttenuationScaleOverride", SeDataType(7, 0, 0x7FFFFFFF), &m_attenuationOverride, 1, -1, -1, 0);
}

void SeAudio_Wwise_Environment_DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
	attributes->AddChild("Environment Properties", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("EnvName", SeDataType(11, 0, 0x7FFFFFFF), &m_envName, 1, -1, -1, 0);
	attributes->AddChild("VolumeRTCP", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_volumeRtpc, 1, -1, -1, 0);
}

// OnCreatedObjectFromFile: a bank loaded from a file clears its node flags 0x100 and 0x2000 and gets a
// new callback object pointing back at it.
int SeAudio_Wwise_SoundBank_InstanceNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	SoundBankCallback* const callback = new SoundBankCallback();
	m_pCallback = callback;
	m_pCallback->m_pBank = this;
	return 1;
}

void SeAudio_Wwise_Event_DefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
	attributes->AddChild("Audio_Source", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("EventName", SeDataType(11, 0, 0x7FFFFFFF), &m_eventName, 1, -1, -1, 0);
	SeAttribute* const child3 = attributes->AddChild("Event_Picker", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_comboIndex, 1, -1, -1, 0);
	child3->AddEnumValue("None", 0);
	attributes->AddChild("Audio_Properties", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Static", SeDataType(773, 0, 0x7FFFFFFF), &m_static, 1, -1, -1, 0);
	attributes->AddChild("AreaSound", SeDataType(773, 0, 0x7FFFFFFF), &m_areaSound, 1, -1, -1, 0);
	attributes->AddChild("AttenuationScale", SeDataType(7, 0, 0x7FFFFFFF), &m_attenuationScale, 1, -1, -1, 0);
	attributes->AddChild("Environmental", SeDataType(773, 0, 0x7FFFFFFF), &m_environmental, 1, -1, -1, 0);
	attributes->AddChild("SimultaneousPlay", SeDataType(773, 0, 0x7FFFFFFF), &m_simultaneousPlay, 1, -1, -1, 0);
	attributes->AddChild("Triggers", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child11 = attributes->AddChild("TriggerType", SeDataType(1286, 0, 0x7FFFFFFF), &m_triggerType, 1, -1, -1, 0);
	if (child11 != 0)
	{
		for (int i = 0; i < 4; ++i)
		{
			child11->AddEnumValue(g_SeAudio_TriggerTypeNames[i], i);
		}
	}
	SeAttribute* const child12 = attributes->AddChild("GameEvent", SeDataType(1286, 0, 0x7FFFFFFF), &m_gameEvent, 1, -1, -1, 0);
	if (child12 != 0)
	{
		for (int i = 0; i < 2; ++i)
		{
			child12->AddEnumValue(g_SeAudio_GameEventNames[i], i);
		}
	}
	attributes->AddChild("PrevComboIndex", SeDataType(0x30005, 0, 0x7FFFFFFF), &m_prevComboIndex, 1, -1, -1, 0);
	attributes->AddChild("ComboIndex", SeDataType(0x30005, 0, 0x7FFFFFFF), &m_comboIndex, 1, -1, -1, 0);
}

void SeAudio_Wwise_Environment_InstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
	attributes->AddChild("Volume Properties", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child2 = attributes->AddChild("GameEvent", SeDataType(1286, 0, 0x7FFFFFFF), &m_shape, 1, -1, -1, 0);
	if (child2 != 0)
	{
		child2->AddEnumValue("Sphere", 0);
		child2->AddEnumValue("Box", 1);
	}
	attributes->AddChild("Radius", SeDataType(7, 0, 0x7FFFFFFF), &m_radius, 1, -1, -1, 0);
	attributes->AddChild("Width", SeDataType(7, 0, 0x7FFFFFFF), &m_width, 1, -1, -1, 0);
	attributes->AddChild("Height", SeDataType(7, 0, 0x7FFFFFFF), &m_height, 1, -1, -1, 0);
	attributes->AddChild("Length", SeDataType(7, 0, 0x7FFFFFFF), &m_length, 1, -1, -1, 0);
	attributes->AddChild("Environment Properties", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("TransitionLength", SeDataType(7, 0, 0x7FFFFFFF), &m_fade, 1, -1, -1, 0);
}

void SeAudio_Wwise_Event_Volume_InstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
	attributes->AddChild("Shape Properties", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child2 = attributes->AddChild("VolumeShape", SeDataType(1286, 0, 0x7FFFFFFF), &m_shape, 1, -1, -1, 0);
	if (child2 != 0)
	{
		child2->AddEnumValue("Sphere", 0);
		child2->AddEnumValue("Box", 1);
		child2->AddEnumValue("Line", 2);
	}
	attributes->AddChild("MinimumDistanceFromListener", SeDataType(7, 0, 0x7FFFFFFF), &m_minimumDistanceFromListener, 1, -1, -1, 0);
	attributes->AddChild("Sphere", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Radius", SeDataType(7, 0, 0x7FFFFFFF), &m_radius, 1, -1, -1, 0);
	attributes->AddChild("Pad0", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_pad0, 1, -1, -1, 0);
	attributes->AddChild("Box", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("HalfBounds", SeDataType(16, 0, 0x7FFFFFFF), &m_halfBounds, 1, -1, -1, 0);
	attributes->AddChild("Line (Points are offset from center)", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("EndPoint_1", SeDataType(16, 0, 0x7FFFFFFF), &m_endPoint1, 1, -1, -1, 0);
	attributes->AddChild("EndPoint_2", SeDataType(16, 0, 0x7FFFFFFF), &m_endPoint2, 1, -1, -1, 0);
	attributes->AddChild("WorldToLocal", SeDataType(0x2000D, 0, 0x7FFFFFFF), &m_inverseWorld, 1, -1, -1, 0);
	attributes->AddChild("EmitterMat", SeDataType(0x2000D, 0, 0x7FFFFFFF), &m_position, 1, -1, -1, 0);
	attributes->AddChild("Pad2[0]", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_pad2_0, 1, -1, -1, 0);
	attributes->AddChild("Pad2[1]", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_pad2_1, 1, -1, -1, 0);
}

SeAudio_Wwise_Event_Volume_DefinitionNode::SeAudio_Wwise_Event_Volume_DefinitionNode()
{
}

SE_RTTI* SeAudio_Wwise_Event_Volume_DefinitionNode::GetSE_RTTI() const  // 0x004FAB70
{
	return &SeAudio_Wwise_Event_Volume_DefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Event_Volume_DefinitionNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Event_Volume_DefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Event_Volume_DefinitionNode::GetManager() const  // 0x004FAB80
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Event_Volume_DefinitionNode::GetManagerListVisible()  // 0x004FABA0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Event_Volume_DefinitionNode::GetMetaFileSerialise() const  // 0x004FABB0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Event_Volume_DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FABC0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeAudio_Wwise_Event_Volume_InstanceNode::GetSE_RTTI() const  // 0x004FABD0
{
	return &SeAudio_Wwise_Event_Volume_InstanceNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Event_Volume_InstanceNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Event_Volume_InstanceNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Event_Volume_InstanceNode::GetManager() const  // 0x004FABE0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Event_Volume_InstanceNode::GetManagerListVisible()  // 0x004FAC00
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Event_Volume_InstanceNode::GetMetaFileSerialise() const  // 0x004FAC10
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Event_Volume_InstanceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FAC20
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeAudio_Wwise_Listener_InstanceNode::SeAudio_Wwise_Listener_InstanceNode()
{
	m_speakerVolumes.m_frontLeft = 0.0f;
	m_speakerVolumes.m_frontRight = 0.0f;
	m_speakerVolumes.m_centre = 0.0f;
	m_speakerVolumes.m_rearLeft = 0.0f;
	m_speakerVolumes.m_rearRight = 0.0f;
	m_speakerVolumes.m_sideLeft = 0.0f;
	m_speakerVolumes.m_sideRight = 0.0f;
	m_speakerVolumes.m_lfe = 0.0f;
	m_listenerIndex = 0;
	m_pAttached = 0;
	m_spatialized = 0;
	m_audioEnabled = 0;
	m_motionEnabled = 0;
}
