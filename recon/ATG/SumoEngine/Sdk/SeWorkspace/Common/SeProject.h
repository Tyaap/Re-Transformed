#pragma once
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeProject : public SeDefinitionNode
{
public:
	virtual ~SeProject(); // 0x0057A8B0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0057A930
	virtual int OnScheduledForDeletion() override; // 0x00579A10
	virtual void OnDelete() override; // 0x0069E110
	virtual int Register(SeNodeBase*, unsigned int) override; // 0x005799C0
	virtual int UnRegister(SeNodeBase*, unsigned int) override; // 0x0057A860
	virtual int OnCreatedObjectFromFile() override; // 0x0057A8F0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0057A2B0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0057A2B0
	virtual SeManagerBase* GetManager() const; // 0x0057A2C0
	virtual int GetManagerListVisible(); // 0x0057A2E0
	virtual unsigned int GetMetaFileSerialise() const; // 0x0057A2F0
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0057A300

	static SE_RTTI m_SE_RTTI;  // 0x00EB7D30

	void RegisterNodeWithProject(SeNodeBase* node);  // 0x005792A0
	void RegisterChildrenWithProject(SeGraphNode* first);  // 0x005795D0
	SeProject();  // 0x0057A200
	void UnRegisterNodeWithProject(SeNodeBase* node);  // 0x0057A680
	void UnRegisterChildrenWithProject(SeGraphNode* first);  // 0x0057A760

	Se_TRefCountPtrArray<SeNodeBase> m_files; // +0x80
	char m_unknown8C[0x4];
	Se_TRefCountPtrArray<SeNodeBase> m_definitions; // +0x90
	char m_unknown9C[0x4];
	Se_TRefCountPtrArray<SeNodeBase> m_instances; // +0xA0
	char m_unknownAC[0x4];
	int m_masterProject; // +0xB0
	// The fields are the attributes "Dirty", "Saveable" and "Edit state".
	union
	{
		unsigned int m_projectFlags; // +0xB4
		struct
		{
			unsigned int m_dirty : 1;
			unsigned int m_saveable : 1;
			unsigned int m_editState : 4;
			unsigned int : 26;
		};
	};
	char m_unknownB8[0x8];
};
