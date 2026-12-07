#pragma once
// Hand-written: the original's ISlRenderEventCallback, kept
// by the renderer in singly linked lists, one per event (SlRenderer::ms_pEventCallbacks). The second
// callback is called with the render context and the callback itself. Assumed: the name
// of the link. Not verified against the running game.

class SlRenderContext;

class ISlRenderEventCallback
{
public:
	virtual ~ISlRenderEventCallback() {}
	virtual void ExecuteRenderEvent(SlRenderContext& context, void* data) = 0;

	ISlRenderEventCallback* m_pNext;        // +0x04
};

// SlRenderer::SlRenderEvent (the values' names are descriptive): the lists of
// SlRenderer::ms_pEventCallbacks, one per event
enum SlRenderEvent
{
	kSlRenderEvent_BeginScene = 0,      // SlDisplay::BeginScene
	kSlRenderEvent_EndScene = 1,        // SlDisplay::EndScene
	kSlRenderEvent_PrePresent = 2,      // SlDisplay::Present, before the platform present
	kSlRenderEvent_PostPresent = 3,     // SlDisplay::Present, after it
	kSlRenderEvent_SetViewport = 4,     // the end of SlRenderer::SetViewport
	kSlRenderEvent_Sync = 5,            // the render thread's side of the frame handshake
	kSlRenderEvent_PreRender = 6,       // before the windows are rendered
	kSlRenderEvent_PostRender = 7,      // after them
	kSlRenderEvent_Unknown8 = 8,               // (no trigger found)
	kSlRenderEvent_Count = 9
};
