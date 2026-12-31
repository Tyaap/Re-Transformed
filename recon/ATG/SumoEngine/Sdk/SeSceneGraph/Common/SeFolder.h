#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionFolderNode;
class SeMenu;

class SeFolderManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x005689D0
	SeManagerBase* GetManager() const;  // 0x005689E0
	int GetManagerListVisible();  // 0x00568A00
	unsigned int GetMetaFileSerialise() const;  // 0x00568A10
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00568A20
	SE_RTTI* GetSE_RTTIPtr() const;
	static SeManagerBase* ms_pSE_RTTI_SINGLETON;  // 0x00E9A374
	static SE_RTTI m_SE_RTTI;  // 0x00EB99C0
	int OnOpen();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59)
	void OnDeleteObjects();  // 0x00654060 folded into ScreenSplashManager::DeleteSplashObject on PC (vtable slot 62)
	void OnClose();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63)
	SeFolderManager();  // 0x005689B0
	int OnCreateObjects();  // 0x00568A30
	~SeFolderManager();  // 0x00568AA0
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00568C20

	SePtr<SeDefinitionFolderNode> m_pDefaultFolder; // +0xD0
};
