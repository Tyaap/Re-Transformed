#pragma once

class SlRenderContext;

void SeApp_RenderInitCallback(SlRenderContext& context, void* command);  // 0x00558F20
void SeWindow_BeginFrame(SlRenderContext&);                              // 0x00558B40
void SeEventListeners_NotifyPreRender(SlRenderContext& context);         // 0x00558B50
void SeEventListeners_NotifyPostRender(SlRenderContext& context);        // 0x00558B60
void SeWindow_PresentRenderWindow(SlRenderContext& context);             // 0x00558D90
