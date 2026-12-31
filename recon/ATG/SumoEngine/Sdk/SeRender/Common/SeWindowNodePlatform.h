#pragma once
// The platform part of a window, a part of SeWindowNode. It presents the frame to the window's own handle when it has one.
// Guessed: the member names; the handle word holds a window handle (compared with SeApp_Platform's render window and presented
// to).
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"

class SeWindowNode;
class SlRenderContext;
class SlTexture;

// one of the window's render targets to make (SeWindowNode_Platform::CreateRenderTargets)
struct SeWindowRenderTextureDesc
{
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_format;
};

class SeWindowNode_Platform
{
public:
	explicit SeWindowNode_Platform(SeWindowNode& window);  // 0x00558B70
	virtual ~SeWindowNode_Platform();  // 0x005861C0 (folded)

	// before the display list; empty
	void BeginWindowTask(SlRenderContext& context);  // 0x0068CB30 (folded: empty)
	// after the display list: presents to the window's own handle (none: -1, or the render window)
	void EndWindowTask(SlRenderContext& context);  // 0x00558C40
	// the size of the window's target; 1280x720 when it has none
	void GetForwardRenderTargetDimensions(SlRenderContext& context, unsigned int* width, unsigned int* height);  // 0x00558EB0
	// a render-target texture of the given size and format (the last argument is not read)
	SlResPtr<SlTexture> CreateRenderTarget(SlRenderContext& context, unsigned int width, unsigned int height, unsigned int format, unsigned int);  // 0x00558DE0

	// count render-target textures from descs into textures (the last argument is not read)
	void CreateRenderTargets(SlRenderContext& context, unsigned int count, const SeWindowRenderTextureDesc* descs, SlResPtr<SlTexture>* textures, unsigned int);  // 0x00558C90

	// the platform's part of the window set-up (OnCreateWindowTask); empty
	void OnUpdateTargets(SlRenderContext& context, void* data);  // 0x0079C370 (folded: empty)

	void* m_hWnd; // +0x04 the window presented to (-1: none)
	SeWindowNode* m_pWindow; // +0x08
};
