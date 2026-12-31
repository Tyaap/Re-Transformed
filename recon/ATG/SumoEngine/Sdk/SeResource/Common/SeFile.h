#pragma once
#include "SeCore/Common/SeNodeRefArray.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeBinaryFileJob.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeFile : public SeDefinitionNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA3090
	void OnDelete();  // 0x005638B0
	int OnScheduledForDeletion();  // 0x00563B40
	SeFile();  // 0x005641C0
	int Register(SeNodeBase* node, unsigned int);  // 0x00564290
	~SeFile();  // 0x005644D0
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00564900

	SeNodeRefArray m_definitions; // +0x80
	SeNodeRefArray m_instances; // +0x90
};

class SeBinaryFile : public SeFile
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	static void DestroyBinfileResourcesRenderTask(SlRenderContext&, void*);
	virtual ~SeBinaryFile() {}
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00E9E828
	static void RegisterResourcesRenderTask(SlRenderContext& context, void* data);  // 0x00563910
	static void DoneRegisterResourcesRenderTask(SlRenderContext&, void* data);  // 0x005639C0
	static void UnRegisterResourcesRenderTask(SlRenderContext&, void* data);  // 0x00563A00
	static void DoneUnRegisterResourcesRenderTask(SlRenderContext&, void* data);  // 0x00563A40
	void RegisterResources();  // 0x00563A50
	void UnRegisterResources();  // 0x00563A90
	void OnDelete();  // 0x005640F0
	int OnScheduledForDeletion();  // 0x00564140
	SeBinaryFile();  // 0x00564730
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00564920

	unsigned int m_deleteAttempts; // +0xA0
	SeBinaryFileJob* m_pJob; // +0xA4
};
