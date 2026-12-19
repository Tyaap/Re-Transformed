#pragma once

class SlRenderContext;
struct WaterSimulationBatch;

// Not in the original game: the scene reflected in the water ("reflections" in settings.xml, SART_REFLECTIONS). The water is
// drawn again over itself with a program of our own on the water shader's vertices: a ray from each pixel, reflected by the
// same ripples, is followed over the screen until it passes behind something, whose colour is blended in softly,
// as a streaked glow rather than a mirror's picture: hardly at all looking down at the water, more towards the horizon.
// Where nothing is found (the sky, or off the screen) the cube map stays.
namespace WaterReflections
{
	// the water shader the pass goes with, by its materials' names; kind_Four's pass without a flow map is its own
	enum Kind { kind_None = 0, kind_Two = 2, kind_Three = 3, kind_Four = 4, kind_FourStill = 5, kind_Afterburner = 6, kind_Count };

	extern unsigned int s_level;

	// the water shader just set on the device (each sets its own)
	void SetKind(Kind kind);

	// the batch drawn again with the kind set since the last call, after the water's own draw and with its state still set
	void Draw(SlRenderContext& context, const WaterSimulationBatch* batch);
}
