#pragma once
#include "SeCore/Common/SeCallback.h"

// What the window manager passes with its per window callbacks (pre render 1, post render 2) as the SeCallback data.
// Guessed: the names.

class SeWindowNode;
class SlRenderContext;

struct SeWindowCallbackData
{
	SeWindowNode* m_pWindow; // +0x00 the window being rendered
	SlRenderContext* m_pContext; // +0x04
};
