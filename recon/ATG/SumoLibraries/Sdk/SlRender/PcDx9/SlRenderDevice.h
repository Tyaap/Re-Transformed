#pragma once
// The render device (0x38 bytes from the render allocator, 16-aligned): a block of map nodes and the pool over it, the
// pool's allocator, and the map of device listeners whose nodes come from that pool, keyed by the Direct3D part of each
// resource outside the managed pool. A listener (SlRenderDeviceListener: a virtual destructor and two pure virtuals) is
// told when the device is lost (OnDeviceLost) and when it has been reset (OnDeviceReset); the destructor is called
// without freeing and the render allocator frees the memory. The listeners: textures, vertex streams, index streams,
// the lens flare task (SlLensFlareClasses.h) and the tone mapping task. Guessed: every name.
#include "SlMemory/Common/SlMemory.h"
#include "SlNodePool.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include <map>
#include <new>

class SlRenderContext;
class SlTexture_Platform;
class SlVertexStream_Platform;
class SlIndexStream_Platform;
class SlSceneTonalBloomColourGradingTask;

// a resource's device listener
class SlRenderDeviceListener
{
public:
	virtual ~SlRenderDeviceListener()  // 0x004442A0 (the scalar deleting destructor)
	{
	}
	virtual void OnDeviceReset(SlRenderContext& context) = 0;
	virtual void OnDeviceLost(SlRenderContext& context) = 0;
};

// a texture outside the managed pool
class SlTextureDeviceListener : public SlRenderDeviceListener
{
public:
	explicit SlTextureDeviceListener(SlTexture_Platform* owner)
		: m_pOwner(owner)
	{
	}
	virtual void OnDeviceReset(SlRenderContext& context);  // 0x00445160
	virtual void OnDeviceLost(SlRenderContext& context);  // 0x00445190

	SlTexture_Platform* m_pOwner; // +0x04
};

// a vertex stream's buffer
class SlVertexStreamDeviceListener : public SlRenderDeviceListener
{
public:
	explicit SlVertexStreamDeviceListener(SlVertexStream_Platform* owner)
		: m_pOwner(owner)
	{
	}
	virtual void OnDeviceReset(SlRenderContext& context);  // 0x004474D0
	virtual void OnDeviceLost(SlRenderContext& context);  // 0x00447520

	SlVertexStream_Platform* m_pOwner; // +0x04
};

// an index stream's buffer
class SlIndexStreamDeviceListener : public SlRenderDeviceListener
{
public:
	explicit SlIndexStreamDeviceListener(SlIndexStream_Platform* owner)
		: m_pOwner(owner)
	{
	}
	virtual void OnDeviceReset(SlRenderContext& context);  // 0x004477E0
	virtual void OnDeviceLost(SlRenderContext& context);  // 0x00447840

	SlIndexStream_Platform* m_pOwner; // +0x04
};

// the tone mapping task's read-back surfaces
class SlSceneTonalBloomColourGradingTaskDeviceListener : public SlRenderDeviceListener
{
public:
	explicit SlSceneTonalBloomColourGradingTaskDeviceListener(SlSceneTonalBloomColourGradingTask* owner)
		: m_pOwner(owner)
	{
	}
	virtual void OnDeviceReset(SlRenderContext& context);  // 0x0062ECB0
	virtual void OnDeviceLost(SlRenderContext& context);  // 0x0062ECC0

	SlSceneTonalBloomColourGradingTask* m_pOwner; // +0x04
};

typedef SlNodePoolAllocator<std::pair<const size_t, SlRenderDeviceListener*> > SlRenderDeviceListenerAllocator;
typedef std::map<size_t, SlRenderDeviceListener*, std::less<size_t>, SlRenderDeviceListenerAllocator> SlRenderDeviceListenerMap;

class SlRenderDevice
{
public:
	// the block of nodes (the render allocator's) and the pool over it
	class NodeStorage
	{
	public:
		NodeStorage(unsigned int nodeSize, unsigned int capacity)
		{
			m_pBlock = g_SlRenderAllocator.Alloc(nodeSize * capacity, 16);
			m_pool.Init(m_pBlock, nodeSize, capacity);
		}
		~NodeStorage()
		{
			if (m_pBlock != 0)
			{
				g_SlRenderAllocator.Free(m_pBlock);
			}
		}

		void* m_pBlock; // +0x00
		SlNodePool m_pool; // +0x04
	};

	// a map node: three links, the key and the listener, the colour and nil flags
	static const unsigned int kNodeSize = sizeof(SlTreeNodeLayout<std::pair<const size_t, SlRenderDeviceListener*> >);

	// room for count listeners (and two nodes more)
	explicit SlRenderDevice(unsigned int count)
		: m_nodes(kNodeSize, count + 2),
		m_allocator(&m_nodes.m_pool),
		m_listeners(std::less<size_t>(), m_allocator)
	{
	}

	static void* operator new(size_t size) { return g_SlRenderAllocator.Alloc(size, 16); }
	static void operator delete(void* memory) { g_SlRenderAllocator.Free(memory); }

	NodeStorage m_nodes; // +0x00
	SlRenderDeviceListenerAllocator m_allocator; // +0x20
	SlRenderDeviceListenerMap m_listeners; // +0x24
};

extern SlRenderDevice* g_SlRenderDevice;  // 0x00E9905C

// Not in the original (SlDisplay_Platform.cpp). While the device is lost no resource can be made in the default pool: a
// stream with no buffer is locked to memory that nothing reads, of at least this size and never freed (render thread).
void* SlRenderDevice_GetLostMemory(unsigned int size);
// Nonzero while SART_DEVICELOST has the device count as lost.
unsigned int SlDisplay_Platform_SimulatedLoss();

// a listener made for a Direct3D part (or 0, when the render allocator has no room) and kept in
// the device's map under that part
template <class Listener, class Owner>
inline void SlRenderDevice_AddListener(Owner* owner, const void* key)
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(Listener), 16);
	Listener* const listener = new (memory) Listener(owner);
	g_SlRenderDevice->m_listeners[reinterpret_cast<size_t>(key)] = listener;
}

// the listener kept under a Direct3D part taken out of the map, destroyed and freed
inline void SlRenderDevice_RemoveListener(const void* key)
{
	// the device read again for each use
	const SlRenderDeviceListenerMap::iterator found = g_SlRenderDevice->m_listeners.find(reinterpret_cast<size_t>(key));
	if (found != g_SlRenderDevice->m_listeners.end())
	{
		SlRenderDeviceListener* const listener = found->second;
		if (listener != 0)
		{
			listener->~SlRenderDeviceListener();
			g_SlRenderAllocator.Free(listener);
		}
		g_SlRenderDevice->m_listeners.erase(found);
	}
}
