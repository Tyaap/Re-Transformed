#pragma once
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeWorkspace : public SeDefinitionNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x00578F40
	SeManagerBase* GetManager() const;  // 0x00578F50
	int GetManagerListVisible();  // 0x00578F70
	unsigned int GetMetaFileSerialise() const;  // 0x00578F80
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00578F90
	int Register(SeNodeBase* node, unsigned int flags);  // 0x00578B40
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA18D0
	int OnScheduledForDeletion();  // 0x00578C70
	SeWorkspace();  // 0x00578EF0
	~SeWorkspace();  // 0x00578FA0
	int UnRegister(SeNodeBase* node, unsigned int);  // 0x00579100
	int OnCreatedObjectFromFile();  // 0x00579180
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x005791B0

	Se_TRefCountPtrArray<SeNodeBase> m_nodes; // +0x80
	char m_unknown8C[0x4]; // up to the class size 0x90
};
