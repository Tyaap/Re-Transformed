#pragma once
// Hand-written. The scene library's heap allocator: the scene objects, tasks and
// counted references are allocated through it. SlRenderer_SetAllocators copies the
// engine's scene allocator into it; until then it holds the C runtime heap wrappers
// (SlSceneManagerAllocator.cpp).
#include "SlFile/Common/SlHeapAllocator.h"

extern SlAllocator::HeapAllocator g_SlSceneAllocator;   // 0x00B192DC
