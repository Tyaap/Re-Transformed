#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SlPrimitive;
class SlRenderContext;

class SeWindowLetterboxWindowTask
{
public:
	void Init_Task(SlRenderContext& context, void* data);  // 0x0054DCC0
	SeWindowLetterboxWindowTask(float top, float fittedTop, float height, float fittedHeight);  // 0x0054D9C0
	~SeWindowLetterboxWindowTask();  // 0x00517150
	void Render(SlRenderContext& context);  // 0x0054D9F0
	void Exit_Task(SlRenderContext&, void*);  // 0x0054DB80
	void ShutdownRenderable();  // 0x0054DCA0
	void Init();  // 0x0054E2D0

	SlResPtr<SlPrimitive> m_primitive; // +0x0
	float m_top; // +0x4
	float m_fittedTop; // +0x8
	float m_height; // +0xC
	float m_innerHeight; // +0x10
};
