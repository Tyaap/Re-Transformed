#pragma once
// Water13FillParams: the data of the render-thread fill task. Water13Simulation
// Properties::UpdateRenderableFill sends it; Water13Renderable::UpdateFill reads it.

struct Water13FillParams
{
	unsigned int m_debugFlags;  // the properties' debug flags
	float m_invSlope;  // 1 / the fill slope
	float m_top;       // the level plus the fill slope
	float m_rate;      // not in the original: how fast the level is moving after the step (per second, + filling)
};

// Not in the original: the fill speed of a renderable's last fill task (0 if none), for drawing the fill at the frame's time
float Water13Renderable_FillRate(const void* renderable);
void Water13Renderable_SetFillRate(const void* renderable, float rate);
