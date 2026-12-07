#pragma once
// Water13FillParams: the data of the render-thread fill task (hand-written). Water13Simulation
// Properties::UpdateRenderableFill sends it; Water13Renderable::UpdateFill reads it.
//
// Not verified against the running game.

struct Water13FillParams
{
	unsigned int m_debugFlags;  // the properties' debug flags (+0x4C; the renderable's +0x60)
	float m_invSlope;  // 1 / the fill slope
	float m_top;       // the level plus the fill slope
};
