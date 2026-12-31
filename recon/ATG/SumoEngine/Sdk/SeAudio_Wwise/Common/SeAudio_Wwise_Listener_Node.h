#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeAudio_Wwise_Listener_DefinitionNode : public SeDefinitionTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EAF358
	void OnUpdate();  // 0x0075B850 (vtable slot 19)
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6510
	SeAudio_Wwise_Listener_DefinitionNode();  // 0x004FBD00
	SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags);  // 0x004FC350
};

#include "SlAudio_Wwise/Common/SpeakerVolumes.h"

class SeInstanceCameraNode;
class SeManagerBase;
namespace SlSimdMath { class SlVector4; }

class SeAudio_Wwise_Listener_InstanceNode : public SeInstanceTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA4858
	int OnReset();  // 0x0052CCC0 (vtable slot 20)
	int OnPostLoadResolve();  // 0x0065AC90 (vtable slot 38)
	int OnCreatedObjectFromFile();  // 0x0052CCC0 (vtable slot 44)
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6520
	SeAudio_Wwise_Listener_InstanceNode();  // 0x004FBAB0
	void SetWindow(SeWindowNode* window);  // 0x004FBB20
	void SetListenerIndex(unsigned int index);  // 0x004FBB30
	SlSimdMath::SlVector4* GetPosition();  // 0x004FBB50
	unsigned int GetViewportIndex() const;  // 0x004FBB60
	void SetSpatialized(int spatialized);  // 0x004FBB70
	void SetSpeakerVolumes(const SpeakerVolumes& volumes);  // 0x004FBBA0
	void SetActiveSound(int enabled);  // 0x004FBC00
	void SetActiveMotion(int enabled);  // 0x004FBC40
	SeInstanceCameraNode* GetSourceCamera() const;  // 0x004FBCE0
	int OnCreate();  // 0x004FBDB0
	void OnRender();  // 0x004FBE50

	SeWindowNode* m_pAttached; // +0x160
	unsigned int m_listenerIndex; // +0x164
	int m_spatialized; // +0x168
	SpeakerVolumes m_speakerVolumes; // +0x16C
	int m_audioEnabled; // +0x18C
	int m_motionEnabled; // +0x190
};
