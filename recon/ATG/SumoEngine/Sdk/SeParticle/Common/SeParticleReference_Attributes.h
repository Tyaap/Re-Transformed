#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionParticleReferenceNode : public SeDefinitionTransformNode
{
public:
	int FixupPointers();
	SE_RTTI* GetSE_RTTI() const;  // 0x00516B50
	SeManagerBase* GetManager() const;  // 0x00516B60
	int GetManagerListVisible();  // 0x00516B80
	unsigned int GetMetaFileSerialise() const;  // 0x00516B90
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00516BA0
	virtual ~SeDefinitionParticleReferenceNode();
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EB03F8
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x00516130
	SeDefinitionParticleReferenceNode();  // 0x00516B00
	void SetReferenceSystem(SePtr<SeGraphNode> const&);  // 0x00516BB0
	int OnScheduledForDeletion();  // 0x00516C30
	SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags);  // 0x00517180
	int OnPostLoadResolve();  // 0x00517D90

	SlStringT<char> m_referenceSystemName; // +0xD0
	SePtr<SeGraphNode> m_referenceSystem; // +0xF0
	unsigned int m_hash; // +0xF8
	unsigned int m_padFC; // +0xFC
};
