#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlPackFileTOCEntry.h"
#include "SlFileSystem.h"

class SlFileHandle;

class SlFileSystemPackFile : public SlFileSystem
{
public:
	virtual ~SlFileSystemPackFile(); // 0x008F49C0
	virtual const char* GetName() const override; // 0x008F49B0
	virtual bool IsReady() override; // 0x008F4C60
	virtual bool CanRemoveWithHandlesLive() const { return false; } // 0x005D77E0
	virtual SlFileHandle* CreateFileHandle(const SlStringT<char>&, unsigned int) override; // 0x008F5160
	virtual void GetDirectoryNamesInDirectory(std::vector<SlStringT<char>>*, const SlStringT<char>&) const override; // 0x008F5420
	virtual void GetFileNamesInDirectory(std::vector<SlStringT<char>>*, const SlStringT<char>&) const override; // 0x008F5440
	virtual bool DoesDirectoryExist(const SlStringT<char>&) const override; // 0x008F5460
	virtual bool DoesFileExist(const SlStringT<char>&) const override; // 0x008F5490
	virtual bool GetFileSize(unsigned int&, const SlStringT<char>&) const override; // 0x008F5200

	static void MaybeUnmungeTOCData(void* data, unsigned int size);  // 0x008F4870
	void Construct(const SlStringT<char>& name, const SlStringT<char>& mountPath);
	const SlPackFileTOCEntry* FindTOCEntryByName(const SlStringT<char>& name, bool listMountPart, std::vector<SlStringT<char>>* names) const;  // 0x008F4F60
	void GetThingNamesInDirectory(std::vector<SlStringT<char>>* names, const SlStringT<char>& path, bool directories) const;  // 0x008F5240

	SlFileSystemPackFile(const SlStringT<char>& name, const SlStringT<char>& mountPath, bool ownsPackHandles);  // 0x008F4A00
	SlFileSystemPackFile(const SlStringT<char>& name, const SlStringT<char>& mountPath, const void* toc, unsigned int tocSize, SlFileHandle** packHandles,
		bool ownsPackHandles);  // 0x008F4AD0

	int m_state; // +0x4
	SlStringT<char> m_name; // +0x8
	SlFileHandle* m_pTOCHandle; // +0x28
	SlPackFileHeader* m_pTOC; // +0x2C
	unsigned int m_tocSize; // +0x30
	SlFileHandle** m_ppPackHandles; // +0x34
	SlStringT<char> m_mountPath; // +0x38
	bool m_ownsPackHandles; // +0x58
};
