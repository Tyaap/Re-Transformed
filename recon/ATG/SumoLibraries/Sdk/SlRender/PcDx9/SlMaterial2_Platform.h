#pragma once

class SlMaterial2;
class SlRenderContext;

class SlMaterial2_Platform
{
public:
	static void Set(SlRenderContext& context, SlMaterial2_Platform* platform, unsigned int technique, unsigned int pass, bool setConstants);  // 0x00449BA0

	SlMaterial2* m_pMaterial; // +0x0
};
