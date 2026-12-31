#pragma once
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionParticleSystemNode : public SeDefinitionTransformNode
{
public:
	// m_flags. Guessed: the names.
	enum
	{
		kSystemFlag_WorldSpace = 1,
		kSystemFlag_NoMaxClipSize = 2,
		kSystemFlag_ForceOpaque = 0x40  // drawn in the opaque pass
	};

	virtual ~SeDefinitionParticleSystemNode() {} // 0x00524DF0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005244B0
	virtual int OnCreate() override; // 0x00524E30
	virtual void OnDelete() override; // 0x00525360
	virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
	virtual SE_RTTI* GetSE_RTTI() const; // 0x00524DA0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x00524DA0
	virtual SeManagerBase* GetManager() const; // 0x00524DB0
	virtual int GetManagerListVisible(); // 0x00524DD0
	virtual unsigned int GetMetaFileSerialise() const; // 0x00524DE0
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x00524450
	virtual SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags); // 0x00526860

	static SE_RTTI m_SE_RTTI;  // 0x00E9F668

	SeDefinitionParticleSystemNode();  // 0x00524D60

	unsigned int m_flags; // +0xD0
	SeWeakPtr<SlDefinitionParticleSystem> m_pSystem; // +0xD4
	float m_maxClipSize; // +0xDC
};
