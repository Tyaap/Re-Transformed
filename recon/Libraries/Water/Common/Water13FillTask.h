#pragma once
// Water13FillParams: the data of the render-thread fill task. Water13Simulation
// Properties::UpdateRenderableFill sends it; Water13Renderable::UpdateFill reads it.

struct Water13FillParams
{
	unsigned int m_debugFlags;  // the properties' debug flags
	float m_invSlope;  // 1 / the fill slope
	float m_top;       // the level plus the fill slope
	unsigned int m_unknownC;  // never written
};
