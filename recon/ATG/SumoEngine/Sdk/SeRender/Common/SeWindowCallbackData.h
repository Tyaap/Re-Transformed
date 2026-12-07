#pragma once
#include "SeCore/Common/SeCallback.h"
// Hand-written: what the window manager passes with its per window callbacks (pre render 1,
// post render 2) as the SeCallback data. Known from the PC callback handlers (ShieldManager
// 0x007FB890, EntityVisibilityManager): the window at +0x0, the render context at +0x4.
// Guessed: the names. Not verified against the running game.

class SeWindowNode;
class SlRenderContext;

struct SeWindowCallbackData
{
	SeWindowNode* m_pWindow;          // +0x00 the window being rendered
	SlRenderContext* m_pContext;      // +0x04
};
