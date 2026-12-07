#pragma once
#include "SlRender/Common/SlRenderer.h"
// Hand-written. The renderer's plain statics that more than one file uses: the size of the render
// target set, the device reset flag and the GPU blocks' allocator (SlRenderer::Init copies it from the
// init command's heap allocator).

extern unsigned int g_SlRenderer_targetWidth;                                   // 0x00E9A908 the width of the render target set
extern unsigned int g_SlRenderer_targetHeight;                                  // 0x00E9A90C its height
extern unsigned int g_SlDisplay_Platform_resetting;                             // 0x00E9A904 the device could not be reset this time
extern void* (*g_SlRenderer_gpuAllocLow)(unsigned int size, unsigned int alignment);    // 0x00EBEF18
extern void* (*g_SlRenderer_gpuAllocHigh)(unsigned int size, unsigned int alignment);   // 0x00EBEF1C
extern void (*g_SlRenderer_gpuFree)(void* memory);                              // 0x00EBEF20
extern int g_SlDisplay_isWidescreen;                                        // 0x00BC1334 the display is 16:9 (1 until the device is made)
extern int g_SlRenderer_deferredShading;                                    // 0x00BC1340 deferred shading in use (0 without the depth format it needs)
