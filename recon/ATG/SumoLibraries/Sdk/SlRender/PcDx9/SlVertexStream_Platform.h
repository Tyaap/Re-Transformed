#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

struct IDirect3DVertexBuffer9;

class SlRenderContext;
class SlVertexDeclaration;
class SlVertexStream;

class SlVertexStream_Platform
{
public:
	// m_lockFlags: the D3D9 lock flags and one bit of its own (Guessed: the name)
	enum
	{
		kLockFlag_DeviceLost = 0x40000000     // set by OnDeviceLost, cleared before the next Lock
	};

	explicit SlVertexStream_Platform(SlVertexStream& owner);
	void Set(SlRenderContext& context, unsigned int stream, const SlResPtr<SlVertexDeclaration>&, unsigned int first);  // 0x00447430
	void Create(SlRenderContext& context, void* creationParams);  // 0x004472D0
	// newMemory: not in the original (the .cpp)
	void Lock(SlRenderContext& context, unsigned int offset, unsigned int size, void* lockResult, bool newMemory = false);  // 0x00447360
	void Unlock(SlRenderContext&);  // 0x00447400
	void CreateFromInitialData(SlRenderContext& context);  // 0x00447460

	SlVertexStream* m_pOwner; // +0x0
	IDirect3DVertexBuffer9* m_pVertexBuffer; // +0x4
	unsigned int m_lockFlags; // +0x8
	void* m_pInitialData; // +0xC
	unsigned int m_usage; // +0x10
	unsigned int m_pool; // +0x14
};
