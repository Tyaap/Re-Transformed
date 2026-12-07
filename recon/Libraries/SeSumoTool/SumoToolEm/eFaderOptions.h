#pragma once
// Hand-written. Which of EmSumoToolNode's two full screen faders (EmSumoToolNode::FadeScreen,
// RenderFader: the index of the g_Fader_* arrays). SumoToolRenderNode::OnRender draws
// fader 1 before the Sumo Tool (2D) scene lists and fader 0 after them, so 0 covers everything and
// 1 only the 3D view.
// Known: the values. Assumed: the enumerator names.
enum eFaderOptions
{
	eFaderOptions_OverEverything = 0,
	eFaderOptions_Under2D = 1,
};
