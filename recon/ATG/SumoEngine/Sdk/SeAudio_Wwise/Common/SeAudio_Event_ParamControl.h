#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "Wwise_ControlEvent.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeAudio_Wwise_ParamControl_InstanceNode;
class SeInstanceNode;
class SeMenu;

class SeAudio_Wwise_ParamControl_DefinitionNode : public SeDefinitionTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EAA4F8
	void OnUpdate();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 19)
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6530
	SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags);  // 0x004FE500
	SeAudio_Wwise_ParamControl_InstanceNode* GetInstanceFromData(int data);  // 0x004FE600
	SeAudio_Wwise_ParamControl_DefinitionNode();  // 0x004FE760
	~SeAudio_Wwise_ParamControl_DefinitionNode();  // 0x004FE880
	void AddEvent(const SlStringT<char>& name, int index);  // 0x004FE9C0

	Se_TDataArray<Wwise_ControlEvent> m_events; // +0xD0
	char m_unknownE8[0x8];
	int m_environmental; // +0xF0
};

#include "SlCore/Common/SeWeakPtr.h"

class SeAudio_Wwise_Environment_Object;
class SeManagerBase;
class SeMessageBase;
class SlAudio_WwiseCallBackObject;
class Wwise_ControlEvent;

class SeAudio_Wwise_ParamControl_InstanceNode : public SeInstanceTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	int IsAnyEventPlaying();  // 0x004FD9F0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EAD6D8
	int OnCreatedObjectFromFile();  // 0x004F6540
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6660
	void SetAudioOutputControllerMask(unsigned int mask);  // 0x004FD900
	int PostEvent(const char* name);  // 0x004FD930
	int PostEvent(unsigned int id);  // 0x004FD960
	int IsPlaying(Wwise_ControlEvent* event);  // 0x004FD990
	void StopAll();  // 0x004FDA30
	int SetParameter(const char* name, float value);  // 0x004FDA40
	int SetParameter(unsigned int id, float value);  // 0x004FDA70
	int SetSwitch(unsigned int group, unsigned int state);  // 0x004FDAA0
	void SetListenerMask(unsigned int listeners);  // 0x004FDAC0
	SeAudio_Wwise_ParamControl_InstanceNode();  // 0x004FDAE0
	void CleanUp();  // 0x004FDC50
	int OnScheduledForDeletion();  // 0x004FDD10
	void OnUpdate();  // 0x004FDD80
	void OnUpdateWorldTransform();  // 0x004FDEE0
	int OnReset();  // 0x004FDF10
	int OnPostLoadResolve();  // 0x004FDF40
	Wwise_ControlEvent* GetEvent(int index);  // 0x004FDFF0
	int PlayEvent(int index, unsigned int force);  // 0x004FE040
	int IsPlaying(int event);  // 0x004FE0C0
	int FadeEvent(int index, int fadeTime);  // 0x004FE100
	~SeAudio_Wwise_ParamControl_InstanceNode();  // 0x004FE370
	int OnCreate();  // 0x004FE400
	void OnMessage(SeMessageBase* message);  // 0x004FE470

	unsigned int m_gameObject; // +0x160
	int m_registered; // +0x164
	unsigned int* m_pPlayingIDs; // +0x168
	unsigned int m_numPlayingIDs; // +0x16C
	unsigned int m_unknown170; // +0x170
	unsigned int m_unknown174; // +0x174
	unsigned int m_unknown178; // +0x178
	unsigned int m_unknown17C; // +0x17C
	SeWeakPtr<SlAudio_WwiseCallBackObject> m_pCallBack; // +0x180
	SeWeakPtr<SeAudio_Wwise_Environment_Object> m_pEnvironment; // +0x188
	int m_data; // +0x190
	unsigned int m_unknown194; // +0x194
	unsigned int m_unknown198; // +0x198
	unsigned int m_controllerMask; // +0x19C
};
