#pragma once
#include "vector"

class SlRenderContext;
struct SlRtPrimitive;

class SlPrimitivePool
{
public:
	~SlPrimitivePool();  // 0x00629D20
	void Initialise(unsigned int count);  // 0x006298F0
	void Next();  // 0x006288B0
	void Reset(bool flag);  // 0x00629590
	void Render(SlRenderContext& context, unsigned int view, int includeUnkeyed);  // 0x0055EB50
	SlPrimitivePool();  // 0x00629010

	int m_current; // +0x0
	std::vector<struct SlRtPrimitive*>* m_pPrimitives; // +0x4
};

#include "SlRuntimePrimStreams.h"
#include "SlRender/Common/SlRenderBuffer.h"

class SlRuntimePrimRenderBuffer : public ISlRenderBufferCB
{
public:
	virtual void cb_EndWrite(unsigned int);  // 0x00629050
	virtual void cb_Present_DeviceReset(SlRenderContext&);  // 0x00629020
	SlRuntimePrimRenderBuffer();  // 0x00629E10
	virtual ~SlRuntimePrimRenderBuffer();  // 0x00629EA0
	virtual void cb_Init(SlRenderContext& context, void*);  // 0x006299E0
	virtual void cb_BeginWrite();  // 0x00629750
	virtual void cb_ReadComplete(SlRenderContext& context);  // 0x00629810
	virtual void cb_RT_Lock(SlRenderContext& context);  // 0x006290E0
	virtual void cb_RT_Unlock(SlRenderContext& context);  // 0x00629110

	SlPrimitivePool m_pools[2]; // +0x30
	SlRuntimePrimStreamPair m_posCol; // +0x40
	SlRuntimePrimStreamPair m_posColTex; // +0x5C
	int m_bLost; // +0x78
};
