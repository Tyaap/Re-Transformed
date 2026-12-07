#pragma once
// Hand-written. The ambient occlusion settings (0x40 bytes, all floats): the tone mapping reference
// node edits them (SeToneMappingRefParams +0xD8, its attributes "Radius_1" ... "TintColour") and
// copies them each frame into the window's SSAO task (SlSceneSSAOTask +0x108,
// SeToneMappingRefInstanceNode::OnUpdateToneMapRefParams), whose Init gives the task's defaults.
// The near and far distances are the camera's planes (written into the node's copy before it goes
// to the task). The tint colour is red, green, blue and alpha (SeDataType 0x11).
// Guessed: the names without an attribute; m_unknown18 and m_unknown24 are only ever cleared.

struct SlSSAOSettings
{
	float m_radius1;            // +0x00 "Radius_1"
	float m_falloffMul1;        // +0x04 "Falloff_Mul_1"
	float m_radius2;            // +0x08 "Radius_2"
	float m_falloffMul2;        // +0x0C "Falloff_Mul_2"
	float m_nearDistance;       // +0x10 the camera's near plane (default 0.2)
	float m_farDistance;        // +0x14 the camera's far plane (default 12000)
	float m_unknown18[2];       // +0x18
	float m_range;              // +0x20 "Range"
	float m_unknown24[3];       // +0x24
	float m_tintColour[4];      // +0x30 "TintColour"
};
