#pragma once
// Hand-written: the platform part of a window, a part of SeWindowNode (a class
// of the original: SeWindowNode_Platform(SeWindowNode&), a vtable, ~SeWindowNode_Platform, BeginWindowTask /
// EndWindowTask(SlRenderContext&)).
// Known: the constructor (only a virtual destructor; a handle word set to -1, the window
// in the next word), BeginWindowTask (an empty function) and EndWindowTask (presents to the handle when it is a window of
// its own).
// Guessed: the member names; the handle word holds a window handle (compared with SeAppPlatform's render window and presented
// to). Not verified against the running game.
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"

class SeWindowNode;
class SlRenderContext;
class SlTexture;

// one of the window's render targets to make (SeWindowNode_Platform::CreateRenderTextures)
struct SeWindowRenderTextureDesc
{
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_format;
};

class SeWindowNode_Platform
{
public:
	explicit SeWindowNode_Platform(SeWindowNode& window);                   // 0x00558B70
	virtual ~SeWindowNode_Platform();                                       // 0x005861C0 (folded)

	// before the display list; empty on PC
	void BeginWindowTask(SlRenderContext& context);                        // 0x0068CB30 (folded: empty)
	// after the display list: presents to the window's own handle (none: -1, or the render window)
	void EndWindowTask(SlRenderContext& context);                          // 0x00558C40
	// the size of the window's target; 1280x720 when it has none
	void GetTargetSize(SlRenderContext& context, unsigned int* width, unsigned int* height);   // 0x00558EB0
	// a render-target texture of the given size and format (the last argument is not read)
	SlResPtr<SlTexture> CreateRenderTexture(SlRenderContext& context, unsigned int width, unsigned int height, unsigned int format, unsigned int);   // 0x00558DE0

	// count render-target textures from descs into textures (the last argument is not read)
	void CreateRenderTextures(SlRenderContext& context, unsigned int count, const SeWindowRenderTextureDesc* descs, SlResPtr<SlTexture>* textures, unsigned int);   // 0x00558C90

	// the platform's part of the window set-up (UpdateTargets_Task); empty on PC
	void OnUpdateTargets(SlRenderContext& context, void* data);           // 0x0079C370 (folded: empty)

	void* m_hWnd;                   // +0x04 the window presented to (-1: none)
	SeWindowNode* m_pWindow;      // +0x08
};
