#pragma once

struct IDirect3DIndexBuffer9;

class SlIndexStream;
class SlRenderContext;

class SlIndexStream_Platform
{
public:
	// m_lockFlags: the D3D9 lock flags and one bit of its own (Guessed: the name)
	enum
	{
		kLockFlag_DeviceLost = 0x40000000     // set by OnDeviceLost, cleared before the next Lock
	};

	explicit SlIndexStream_Platform(SlIndexStream& owner);
	void Register(SlRenderContext& context);
	void UnRegister();
	void Create(SlRenderContext&, void*);  // 0x00447560
	// newMemory: not in the original (the .cpp)
	void Lock(SlRenderContext&, unsigned int, unsigned int, void*, bool newMemory = false);  // 0x00447600
	void Unlock(SlRenderContext&);  // 0x004476A0
	void Set(SlRenderContext&);  // 0x004476D0
	void CreateFromInitialData(SlRenderContext&);  // 0x004476F0

	SlIndexStream* m_pOwner; // +0x0
	IDirect3DIndexBuffer9* m_pIndexBuffer; // +0x4
	unsigned int m_lockFlags; // +0x8
	void* m_pInitialData; // +0xC
	unsigned int m_usage; // +0x10
	unsigned int m_pool; // +0x14
};
