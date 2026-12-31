#pragma once

class SlFileSystemEntry;

class SlFileHandle_Platform
{
public:
	SlFileHandle_Platform();  // 0x0060BCF0
	~SlFileHandle_Platform();  // 0x0060BD00
	bool IsFileOpen();  // 0x0060BD10
	unsigned int Read(void* buffer, unsigned int size, const char*);  // 0x0060BD20
	unsigned int Write(const void* buffer, unsigned int size, const char*);  // 0x0060BD60
	unsigned int Seek(unsigned int position, const char*);  // 0x0060BDA0
	unsigned int Close(const char*);  // 0x0060BDF0
	unsigned int Open(const SlFileSystemEntry& entry, unsigned int flags);  // 0x0060C550

	void* m_hFile; // +0x0
};
