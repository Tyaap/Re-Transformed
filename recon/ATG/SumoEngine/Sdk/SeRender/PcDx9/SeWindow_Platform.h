#pragma once

class SlRenderContext;

void SeWindowManager_PreInitRenderThread_Task(SlRenderContext& context, void* command);  // 0x00558F20
void SeWindow_BeginFrame(SlRenderContext&);  // 0x00558B40
void SeEventListeners_NotifyPreRender(SlRenderContext& context);  // 0x00558B50
void SeEventListeners_NotifyPostRender(SlRenderContext& context);  // 0x00558B60
void SeWindowManager_Platform_EndRenderTask(SlRenderContext& context);  // 0x00558D90
