#pragma once
// Hand-written (docs/Overrides.csv: hand). The fog instance node's parameters (0x30 bytes), copied whole to
// the render thread (SeFogInstanceNode::OnUpdateForSceneManagerTask) and mixed by the light set blend
// (BlendItem::BlendFog).
// Known: the offsets and the defaults (the constructor), how the render thread uses them (the fog range,
// colour and ground fog of the model library). Assumed: the class and member names.
class SeFogInstanceParams
{
public:
	SeFogInstanceParams();                  // 0x0052AEA0

	float m_colour[4];                      // +0x00 white
	float m_intensity;                      // +0x10 0.3 (the colour is scaled by it)
	int m_enabled;                          // +0x14 0 (the density applies only while set)
	float m_near;                           // +0x18 150
	float m_far;                            // +0x1C 2000
	float m_density;                        // +0x20 0.5
	float m_groundFog[3];                   // +0x24 the ground fog: 0, -500, 0
};
