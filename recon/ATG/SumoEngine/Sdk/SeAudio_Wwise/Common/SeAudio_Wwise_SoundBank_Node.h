#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeAudio_Wwise_SoundBank_DefinitionNode : public SeDefinitionTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;  // 0x004F8550
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA9B78
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F63E0
	SeAudio_Wwise_SoundBank_DefinitionNode();  // 0x004F8430
	SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags);  // 0x004F8C40
};

class SeManagerBase;
class SoundBankCallback;

class SeAudio_Wwise_SoundBank_InstanceNode : public SeInstanceTransformNode
{
public:
	// m_bankFlags. Guessed: the names.
	enum
	{
		kBankFlag_Loaded = 1,
		kBankFlag_LoadOnStart = 4,
		kBankFlag_Prepare = 8
	};

	SE_RTTI* GetSE_RTTI() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	void CleanUp();
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA24B0
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x004F6720
	int OnCreatedObjectFromFile();  // 0x004F6E40
	void OnUnloaded();  // 0x004F8340
	int IsReady();  // 0x004F8370
	SeManagerBase* GetManager() const;  // 0x004F8410
	void StripBankName();  // 0x004F85A0
	SeAudio_Wwise_SoundBank_InstanceNode();  // 0x004F8600
	~SeAudio_Wwise_SoundBank_InstanceNode();  // 0x004F8770
	void OnDelete();  // 0x004F8840
	int OnScheduledForDeletion();  // 0x004F88A0
	void Load();  // 0x004F8900
	void UnLoad();  // 0x004F8990

	int m_state; // +0x160
	SlStringT<char> m_bankName; // +0x164
	SlStringT<char> m_strippedName; // +0x184
	unsigned int m_bankId; // +0x1A4
	unsigned int m_bankFlags; // +0x1A8
	SeWeakPtr<SoundBankCallback> m_pCallback; // +0x1AC
	unsigned int m_unknown1B4; // +0x1B4
	unsigned int m_unknown1B8; // +0x1B8
	unsigned int m_unknown1BC; // +0x1BC
};

class SoundBankCallback : public SlAudio_WwiseCallBackObject
{
public:
	SoundBankCallback() : m_pBank(0) {}
	void OnCallBack(unsigned int bankId, int result, unsigned int*, float*);  // 0x004F8390

	SeAudio_Wwise_SoundBank_InstanceNode* m_pBank; // +0x4
};
