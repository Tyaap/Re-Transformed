#pragma once

class SlRenderContext;

class SlSceneManager_Platform
{
public:
	void InitShaders(SlRenderContext& context);  // 0x0064DBF0
	void KillShaders(SlRenderContext& context);  // 0x0064DE80

	char m_unknown0[0x8]; // up to the class size 0x8
};
