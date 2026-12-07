#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SlPrimitive;
class SlRenderContext;

class SeWindowLetterboxWindowTask
{
public:
    void CreatePrimitive_Task(SlRenderContext &context, void *data);
    SeWindowLetterboxWindowTask(float, float, float, float);  // 0x0054D9C0
    ~SeWindowLetterboxWindowTask();  // 0x00517150 (folded with SlResPtr<SlPrimitive>::~SlResPtr)
    void Render(SlRenderContext&);  // 0x0054D9F0 [scored]
    void Exit_Task(SlRenderContext&, void*);  // 0x0054DB80
    void ShutdownRenderable();  // 0x0054DCA0
    // CreatePrimitive_Task(SlRenderContext&, void*);  // 0x0054DCC0
    void QueueCreatePrimitive();  // 0x0054E2D0

    SlResPtr<SlPrimitive> m_primitive; // +0x0
    float m_top; // +0x4
    float m_fittedTop; // +0x8
    float m_height; // +0xC
    float m_innerHeight; // +0x10
};
