#pragma once
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceParticleParamsNode : public SeInstanceNode
{
public:
	// m_flags: handed to the particle manager's "MaxClipParticleDisabled".
	enum
	{
		kFlag_MaxClipParticleDisabled = 1
	};

	virtual ~SeInstanceParticleParamsNode(); // 0x00402800
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
	virtual int OnCreate() override; // 0x00687920
	virtual void OnUpdate() override; // 0x005298A0
	virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x004027A0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x004027A0
	virtual SeManagerBase* GetManager() const override; // 0x004027B0
	virtual int GetManagerListVisible() override; // 0x004027D0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x004027E0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x004027F0

	SeInstanceParticleParamsNode()
	{
		m_scale = 1.0f;
		m_flags = 0;
		m_pad88 = 0xADADADAD;
		m_pad8C = 0xADADADAD;
	}
	static SE_RTTI m_SE_RTTI;  // 0x00EA2710

	float m_scale; // +0x80
	unsigned int m_flags; // +0x84
	unsigned int m_pad88; // +0x88
	unsigned int m_pad8C; // +0x8C
};
