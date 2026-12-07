#pragma once
// Hand-written. The 18 shader constants of a screen splash (ScreenSplashSgNode keeps the values it
// animates at +0x98 and the copy the render side reads at +0xE0; their meaning depends on the
// effect type, see ScreenSplashSgNode::Trigger / OnUpdate). Copied as a whole (rep movsd).
// Not verified against the running game. The names are assumed.

struct ScreenSplashParams
{
	float m_values[18];
};
