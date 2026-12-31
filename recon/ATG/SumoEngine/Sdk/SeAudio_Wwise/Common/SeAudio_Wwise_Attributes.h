#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeAudio_Wwise_Event_Node.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeAudio_Wwise_Event_Volume_DefinitionNode : public SeAudio_Wwise_Event_DefinitionNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x004FAB70
	SeManagerBase* GetManager() const;  // 0x004FAB80
	int GetManagerListVisible();  // 0x004FABA0
	unsigned int GetMetaFileSerialise() const;  // 0x004FABB0
	void SetMetaFileSerialise(unsigned int serialise);  // 0x004FABC0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EAFCD8
	int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6670
	SeAudio_Wwise_Event_Volume_DefinitionNode();  // 0x004FAB40
	SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags);  // 0x004FB930
};

#include "SlMaths/Common/SlMatrix4.h"

class SeManagerBase;
namespace SlSimdMath { class SlVector4; }

class SeAudio_Wwise_Event_Volume_InstanceNode : public SeAudio_Wwise_Event_InstanceNode
{
public:
	// m_shape values; enumerator names from the VolumeShape attribute enum strings, type name guessed
	enum EVolumeShape
	{
		VolumeShape_Sphere, VolumeShape_Box, VolumeShape_Line
	};
	virtual ~SeAudio_Wwise_Event_Volume_InstanceNode(); // 0x004FACF0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F7B50
	virtual int OnCreate() override; // 0x004FB540
	virtual void OnUpdate() override; // 0x004FAD90
	virtual int OnReset() override; // 0x004FAB60
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x004FABD0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x004FABD0
	virtual SeManagerBase* GetManager() const; // 0x004FABE0
	virtual int GetManagerListVisible(); // 0x004FAC00
	virtual unsigned int GetMetaFileSerialise() const; // 0x004FAC10
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x004FAC20
	virtual void UpdatePosition(unsigned int) override; // 0x004FB580

	static SE_RTTI m_SE_RTTI;  // 0x00EA4F78

	SeAudio_Wwise_Event_Volume_InstanceNode();  // 0x004FAC70
	void SetNewPosition(const SlSimdMath::SlVector4& position);  // 0x004FAD30

	unsigned int m_shape; // +0x190
	float m_minimumDistanceFromListener; // +0x194
	float m_radius; // +0x198
	unsigned int m_pad0; // +0x19C
	SlSimdMath::SlVector4 m_halfBounds; // +0x1A0
	SlSimdMath::SlVector4 m_endPoint1; // +0x1B0
	SlSimdMath::SlVector4 m_endPoint2; // +0x1C0
	SlSimdMath::SlMatrix4 m_inverseWorld; // +0x1D0
	SlSimdMath::SlMatrix4 m_position; // +0x210
	unsigned int m_moved; // +0x250
	int m_followListener; // +0x254
	unsigned int m_pad2_0; // +0x258
	unsigned int m_pad2_1; // +0x25C
};

#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"
