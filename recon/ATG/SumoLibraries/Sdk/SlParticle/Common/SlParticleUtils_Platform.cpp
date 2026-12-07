#include "SlMemory/Common/SlMemory.h"
#include "SlParticleStyle.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleStyleTypes.h"
#include "SlUtils/Common/SlRamp.h"
#include "SlParticleUtils.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleAffector.h"
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	typedef SlSimdMath::SlVector4 Vec4;
}

void SLP::PerformScaleAndAlphaFade(const SlParticleStyle& style, SlParticleContainerBuffer& buffer, unsigned int first, unsigned int count)
{
	using namespace SlSimdMath;
	if (count == 0 || buffer.m_streams[kStream_Age] == 0)
	{
		return;
	}
	const SlParticleStyleParams& params = style.m_params;
	if (params.m_alphaMode != SlParticleFadeMode_None)
	{
		const int mode = params.m_alphaMode;
		const Vec4* age = buffer.m_streams[kStream_Age] + first;
		Vec4* const end = buffer.m_streams[kStream_ColourScale] + first + count;
		const float inverseLength = 1.0f / params.m_alphaFadeDuration;
		// the fade out modes run from value B to value A
		const float* from;
		const float* to;
		if (mode == SlParticleFadeMode_LinearOut || mode == SlParticleFadeMode_SCurveOut || mode == SlParticleFadeMode_WaveOutIn)
		{
			from = &params.m_alphaFadeValB;
			to = &params.m_alphaFadeValA;
		}
		else
		{
			from = &params.m_alphaFadeValA;
			to = &params.m_alphaFadeValB;
		}
		const float range = *to - *from;
		switch (mode)
		{
		case SlParticleFadeMode_LinearIn:
		case SlParticleFadeMode_LinearOut:
			if ((params.m_flags & 2) != 0)
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X() / age->Y();
					float fade = (time - params.m_alphaFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float value = fade * range + *from;
					(SlVec(1.0f, 1.0f, 1.0f, value) * SlVec(*c)).Store(*c);
				}
			}
			else
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X();
					float fade = (time - params.m_alphaFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float value = fade * range + *from;
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			break;
		case SlParticleFadeMode_SCurveIn:
		case SlParticleFadeMode_SCurveOut:
			if ((params.m_flags & 2) != 0)
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X() / age->Y();
					float t = (time - params.m_alphaFadeStart) * inverseLength;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					else if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float smooth = t * t * 3.0f - 2.0f * pow(t, 3.0f);
					const float value = smooth * range + *from;
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			else
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X();
					float t = (time - params.m_alphaFadeStart) * inverseLength;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					else if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float smooth = t * t * 3.0f - 2.0f * pow(t, 3.0f);
					const float value = smooth * range + *from;
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			break;
		case SlParticleFadeMode_WaveInOut:
		case SlParticleFadeMode_WaveOutIn:
			if ((params.m_flags & 2) != 0)
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X() / age->Y();
					float fade = (time - params.m_alphaFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float angle = fade * kTwoPi;
					const float pulse = (cos(angle) * -0.5f) + 0.5f;
					const float value = pulse * range + *from;
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			else
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X();
					float fade = (time - params.m_alphaFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float angle = fade * kTwoPi;
					const float pulse = (cos(angle) * -0.5f) + 0.5f;
					const float value = pulse * range + *from;
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			break;
		case SlParticleFadeMode_ZeroABZero:
		{
			const float holdEnd = params.m_alphaFadeDuration + params.m_alphaFadeStart;
			if ((params.m_flags & 2) != 0)
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X() / age->Y();
					float fade = (time - params.m_alphaFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					float value = fade * range + *from;
					if (params.m_alphaFadeStart != 0.0f)
					{
						float fadeIn = time / params.m_alphaFadeStart;
						if (fadeIn < 0.0f)
						{
							fadeIn = 0.0f;
						}
						else if (fadeIn > 1.0f)
						{
							fadeIn = 1.0f;
						}
						value = fadeIn * value;
					}
					if (holdEnd < 1.0f)
					{
						float fadeOut = 1.0f - (time - holdEnd) / (1.0f - holdEnd);
						if (fadeOut < 0.0f)
						{
							fadeOut = 0.0f;
						}
						else if (fadeOut > 1.0f)
						{
							fadeOut = 1.0f;
						}
						value = fadeOut * value;
					}
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			else
			{
				for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
				{
					const float time = age->X();
					const float lifetime = age->Y();
					float fade = (time - params.m_alphaFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					float value = fade * range + *from;
					if (params.m_alphaFadeStart != 0.0f)
					{
						float fadeIn = time / params.m_alphaFadeStart;
						if (fadeIn < 0.0f)
						{
							fadeIn = 0.0f;
						}
						else if (fadeIn > 1.0f)
						{
							fadeIn = 1.0f;
						}
						value = fadeIn * value;
					}
					if (holdEnd < lifetime)
					{
						float fadeOut = 1.0f - (time - holdEnd) / (lifetime - holdEnd);
						if (fadeOut < 0.0f)
						{
							fadeOut = 0.0f;
						}
						else if (fadeOut > 1.0f)
						{
							fadeOut = 1.0f;
						}
						value = fadeOut * value;
					}
					SetW(SlVec(*c), SlVec::Splat(value)).Store(*c);
				}
			}
			break;
		}
		default:
			break;
		}
	}
	if (params.m_scaleMode != SlParticleFadeMode_None)
	{
		const int mode = params.m_scaleMode;
		const Vec4* age = buffer.m_streams[kStream_Age] + first;
		Vec4* const end = buffer.m_streams[kStream_Scale] + first + count;
		const float inverseLength = params.m_scaleFadeDuration > 0.0f ? 1.0f / params.m_scaleFadeDuration : 1e-06f;
		const float* from;
		const float* to;
		if (mode == SlParticleFadeMode_LinearOut || mode == SlParticleFadeMode_SCurveOut || mode == SlParticleFadeMode_WaveOutIn)
		{
			from = &params.m_scaleFadeValB;
			to = &params.m_scaleFadeValA;
		}
		else
		{
			from = &params.m_scaleFadeValA;
			to = &params.m_scaleFadeValB;
		}
		const float range = *to - *from;
		switch (mode)
		{
		case SlParticleFadeMode_LinearIn:
		case SlParticleFadeMode_LinearOut:
			if ((params.m_flags & 4) != 0)
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X() / age->Y();
					float fade = (time - params.m_scaleFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float value = fade * range + *from;
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			else
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X();
					float fade = (time - params.m_scaleFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float value = fade * range + *from;
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			break;
		case SlParticleFadeMode_SCurveIn:
		case SlParticleFadeMode_SCurveOut:
			if ((params.m_flags & 4) != 0)
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X() / age->Y();
					float t = (time - params.m_scaleFadeStart) * inverseLength;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					else if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float smooth = t * t * 3.0f - 2.0f * pow(t, 3.0f);
					const float value = smooth * range + *from;
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			else
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X();
					float t = (time - params.m_scaleFadeStart) * inverseLength;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					else if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float smooth = t * t * 3.0f - 2.0f * pow(t, 3.0f);
					const float value = smooth * range + *from;
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			break;
		case SlParticleFadeMode_WaveInOut:
		case SlParticleFadeMode_WaveOutIn:
			if ((params.m_flags & 4) != 0)
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X() / age->Y();
					float fade = (time - params.m_scaleFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float angle = fade * kTwoPi;
					const float pulse = (cos(angle) * -0.5f) + 0.5f;
					const float value = pulse * range + *from;
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			else
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X();
					float fade = (time - params.m_scaleFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					const float angle = fade * kTwoPi;
					const float pulse = (cos(angle) * -0.5f) + 0.5f;
					const float value = pulse * range + *from;
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			break;
		case SlParticleFadeMode_ZeroABZero:
		{
			const float holdEnd = params.m_scaleFadeDuration + params.m_scaleFadeStart;
			if ((params.m_flags & 4) != 0)
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X() / age->Y();
					float fade = (time - params.m_scaleFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					float value = fade * range + *from;
					if (params.m_scaleFadeStart != 0.0f)
					{
						float fadeIn = time / params.m_scaleFadeStart;
						if (fadeIn < 0.0f)
						{
							fadeIn = 0.0f;
						}
						else if (fadeIn > 1.0f)
						{
							fadeIn = 1.0f;
						}
						value = fadeIn * value;
					}
					if (holdEnd < 1.0f)
					{
						float fadeOut = 1.0f - (time - holdEnd) / (1.0f - holdEnd);
						if (fadeOut < 0.0f)
						{
							fadeOut = 0.0f;
						}
						else if (fadeOut > 1.0f)
						{
							fadeOut = 1.0f;
						}
						value = fadeOut * value;
					}
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			else
			{
				for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
				{
					const float time = age->X();
					const float lifetime = age->Y();
					float fade = (time - params.m_scaleFadeStart) * inverseLength;
					if (fade < 0.0f)
					{
						fade = 0.0f;
					}
					else if (fade > 1.0f)
					{
						fade = 1.0f;
					}
					float value = fade * range + *from;
					if (params.m_scaleFadeStart != 0.0f)
					{
						float fadeIn = time / params.m_scaleFadeStart;
						if (fadeIn < 0.0f)
						{
							fadeIn = 0.0f;
						}
						else if (fadeIn > 1.0f)
						{
							fadeIn = 1.0f;
						}
						value = fadeIn * value;
					}
					if (holdEnd < lifetime)
					{
						float fadeOut = 1.0f - (time - holdEnd) / (lifetime - holdEnd);
						if (fadeOut < 0.0f)
						{
							fadeOut = 0.0f;
						}
						else if (fadeOut > 1.0f)
						{
							fadeOut = 1.0f;
						}
						value = fadeOut * value;
					}
					(SlVec::Splat(value) * SlVec(*v)).Store(*v);
				}
			}
			break;
		}
		default:
			break;
		}
	}
}

void SLP::PerformScaleAndAlphaNoise(const SlParticleStyle& style, SlParticleContainerBuffer& buffer, unsigned int first, unsigned int count)
{
	using SlSimdMath::SlVec;
	const SlParticleStyleParams& params = style.m_params;
	if ((params.m_flags & 0x8000000) != 0)
	{
		// the alpha only: (1, 1, 1, base) + (0, 0, 0, range) * noise
		const SlVec base(1.0f, 1.0f, 1.0f, params.m_alphaNoiseBase);
		const SlVec range(0.0f, 0.0f, 0.0f, params.m_alphaNoiseRange);
		const Vec4* age = buffer.m_streams[kStream_Age] + first;
		Vec4* const end = buffer.m_streams[kStream_ColourScale] + first + count;
		for (Vec4* c = buffer.m_streams[kStream_ColourScale] + first; c != end; ++c, ++age)
		{
			__declspec(align(16)) Vec4 times;
			times = *age;
			const float position = params.m_alphaNoiseSpeed * times.X() + times.W();
			const unsigned int index = static_cast<unsigned int>(position);
			const float fraction = position - static_cast<float>(floor(position));
			const float sample = fraction * g_SlParticle_NoiseTable[(index + 1) & 0xFF] + (1.0f - fraction) * g_SlParticle_NoiseTable[index & 0xFF];
			const float noise = sample * 0.5f + 0.5f;
			((SlVec(0.0f, 0.0f, 0.0f, noise) * range + base) * SlVec(*c)).Store(*c);
		}
	}
	if ((params.m_flags & 0x10000000) != 0)
	{
		const SlVec base = SlVec::Splat(params.m_scaleNoiseBase);
		const SlVec range = SlVec::Splat(params.m_scaleNoiseRange);
		const Vec4* age = buffer.m_streams[kStream_Age] + first;
		Vec4* const end = buffer.m_streams[kStream_Scale] + first + count;
		for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
		{
			__declspec(align(16)) Vec4 times;
			times = *age;
			const float position = times.X() * params.m_scaleNoiseSpeed + times.W();
			const unsigned int index = static_cast<unsigned int>(position);
			const float fraction = position - static_cast<float>(floor(position));
			const float sample = fraction * g_SlParticle_NoiseTable[(index + 1) & 0xFF] + (1.0f - fraction) * g_SlParticle_NoiseTable[index & 0xFF];
			const float noise = sample * 0.5f + 0.5f;
			((SlVec::Splat(noise) * range + base) * SlVec(*v)).Store(*v);
		}
	}
}

void SLP::PerformScaleAndAlphaRamps(const SlParticleStyle& style, SlParticleContainerBuffer& buffer, unsigned int first, unsigned int count)
{
	using SlSimdMath::SlVec;
	if (style.m_pColourRamp != 0)
	{
		const Vec4* age = buffer.m_streams[kStream_Age] + first;
		Vec4* const end = buffer.m_streams[kStream_ColourScale] + first + count;
		for (Vec4* v = buffer.m_streams[kStream_ColourScale] + first; v != end; ++v, ++age)
		{
			__declspec(align(16)) Vec4 times;
			times = *age;
			const float ratio = times.X() / times.Y();
			const float life = ratio < 1.0f ? ratio : 1.0f;
			const SlSimdMath::SlVector4 position = SlVec(_mm_set_ss(life));
			__declspec(align(16)) Vec4 value;
			style.m_pColourRamp->GetValue(position, &value);
			(SlVec(*v) * SlVec(value)).Store(*v);
		}
	}
	if (style.m_pScaleRamp != 0)
	{
		const Vec4* age = buffer.m_streams[kStream_Age] + first;
		Vec4* const end = buffer.m_streams[kStream_Scale] + first + count;
		for (Vec4* v = buffer.m_streams[kStream_Scale] + first; v != end; ++v, ++age)
		{
			__declspec(align(16)) Vec4 times;
			times = *age;
			const float ratio = times.X() / times.Y();
			const float life = ratio < 1.0f ? ratio : 1.0f;
			const SlSimdMath::SlVector4 position = SlVec(_mm_set_ss(life));
			__declspec(align(16)) Vec4 value;
			style.m_pScaleRamp->GetValue(position, &value);
			(SlVec(*v) * SlVec(value)).Store(*v);
		}
	}
}
