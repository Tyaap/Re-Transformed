#pragma once
// Hand-written. The anti-aliasing parameters of an FSAA instance node (SeFSAAInstanceNode, 0x18 bytes):
// copied to the render thread (SlRenderer::QueueTask) by OnRender and OnRemovedFromGraph, where
// SeFSAAInstanceNode::OnUpdateForSceneManagerTask hands them to the window's tone mapping task.
// Guessed: m_pWindow's and m_enabled's names; m_sampleQuality is never read.

class SeWindowNode;

struct SeFSAAParams
{
	SeWindowNode* m_pWindow;          // +0x00 the active window when rendered
	unsigned int m_sampleQuality;           // +0x04
	unsigned int m_fSAASharpnessId;     // +0x08 attribute FSAA_SharpnessId
	float m_fSAASharpnessScale;         // +0x0C attribute FSAA_SharpnessScale
	unsigned int m_fSAAModel;           // +0x10 attribute FSAA_Model
	int m_enabled;                      // +0x14 0 once removed from the graph

	SeFSAAParams();
};
