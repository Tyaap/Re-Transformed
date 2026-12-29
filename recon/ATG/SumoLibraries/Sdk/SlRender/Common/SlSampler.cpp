#include "SlSampler.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlTexture.h"
#include "SlResourceCounter.h"
#include "SlMaterial2.h"

class SlRenderContext;

// replaces the bits selected by the masks of the state with its values
void SlSampler::SetSamplerState(SlRenderContext&, const SlSamplerState& state)
{
	m_state.m_values[0] &= ~state.m_masks[0];
	m_state.m_values[1] &= ~state.m_masks[1];
	m_state.m_values[0] |= state.m_values[0] & state.m_masks[0];
	m_state.m_values[1] |= state.m_values[1] & state.m_masks[1];
}

SlSampler::~SlSampler()
{
	InterlockedDecrement(&g_SlSamplerCounter.m_count);
}

// a sampler takes over the hash, the texture (counted) and the state of another
SlSampler& __stdcall SlSampler_CopyFrom(SlSampler& sampler, const SlResPtr<SlSampler>& source)
{
	sampler.m_nameHash = source->m_nameHash;
	sampler.m_texture = source->m_texture;
	sampler.m_stage = source->m_stage;
	sampler.m_state.m_values[0] = source->m_state.m_values[0];
	sampler.m_state.m_values[1] = source->m_state.m_values[1];
	return sampler;
}

void SlSampler::SetTexture(SlRenderContext&, const SlResPtr<SlTexture>& texture)
{
	if (texture.Get() == 0)
	{
		m_state.m_bits.m_depthCompare = 0;
	}
	else
	{
		m_state.m_bits.m_depthCompare = 1;
	}
	m_texture = texture;
}
