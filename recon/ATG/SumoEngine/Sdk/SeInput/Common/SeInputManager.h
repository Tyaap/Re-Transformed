#pragma once
#include "SeInputManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeInputManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x005157D0
	SeManagerBase* GetManager() const;  // 0x005157E0
	int GetManagerListVisible();  // 0x00515800
	unsigned int GetMetaFileSerialise() const;  // 0x00515810
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00515820
	virtual ~SeInputManager();
	SE_RTTI* GetSE_RTTIPtr() const;
	static SeManagerBase* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3BC
	static SE_RTTI m_SE_RTTI;  // 0x00EAB7F8
	void OnDeleteObjects();  // 0x0075B850 (vtable slot 62)
	void OnClose();  // 0x005157B0
	void OnPreUpdate();  // 0x005157C0
	SeInputManager();  // 0x00515830
	int OnOpen();  // 0x00515950
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00515CF0

	SeInputManager_Platform m_tPlatform; // +0xD0
};
