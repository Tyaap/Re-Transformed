#pragma once
// The 18 shader constants of a screen splash (ScreenSplashSgNode keeps the values it animates and the copy the render
// side reads; their meaning depends on the effect type, see ScreenSplashSgNode::Trigger / OnUpdate). Copied as a whole.

struct ScreenSplashParams
{
	float m_values[18];
};
