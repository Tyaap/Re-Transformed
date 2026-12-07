#pragma once
// Hand-written. The SLP helpers (SlParticleUtils_Platform.cpp; the original build
// names them SLP::Perform...). The helpers are in a namespace, which the header generator would
// turn into a class, so they are declared here. The frame buffer is in SlParticleContainerTypes.h.
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleContainerTypes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SlParticleStyle;

namespace SLP
{
	// the alpha (stream 3 w) and scale (stream 5) of new particles by their age
	void PerformScaleAndAlphaFade(const SlParticleStyle& style, SlParticleContainerBuffer& buffer, unsigned int first, unsigned int count);
	//... with noise from the shared table
	void PerformScaleAndAlphaNoise(const SlParticleStyle& style, SlParticleContainerBuffer& buffer, unsigned int first, unsigned int count);
	//... by the style's colour and scale ramps over the life
	void PerformScaleAndAlphaRamps(const SlParticleStyle& style, SlParticleContainerBuffer& buffer, unsigned int first, unsigned int count);
}
