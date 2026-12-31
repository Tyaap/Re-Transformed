#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeDefinitionTextureNode : public SeDefinitionNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x005370D0
	SeManagerBase* GetManager() const;  // 0x005370E0
	int GetManagerListVisible();  // 0x00537100
	unsigned int GetMetaFileSerialise() const;  // 0x00537110
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00537120
	void SetTexture(const SlResPtr<SlTexture>& texture);
	void OnCopyDataRuntimeTextureTask(SlRenderContext& context, void* data);  // 0x0054D130
	void SetTexture(SlTexture* texture);
	SE_RTTI* GetSE_RTTIPtr() const;
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override {};  // 0x0079C370
	static SE_RTTI m_SE_RTTI;  // 0x00E9D068
	SlResPtr<SlTexture> GetTexture() const;  // 0x004548A0
	SeDefinitionTextureNode();  // 0x005370A0
	int OnScheduledForDeletion();  // 0x00537170
	~SeDefinitionTextureNode();  // 0x00537390
	int OnCreatedObjectFromFile();  // 0x00537520

	SlResPtr<SlTexture> m_texture; // +0x80
	char m_unknown84[0x4];
	unsigned int m_pad88; // +0x88
	unsigned int m_pad8C; // +0x8C
};
