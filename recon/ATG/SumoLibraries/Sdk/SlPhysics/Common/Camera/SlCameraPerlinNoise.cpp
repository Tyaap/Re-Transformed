// One-dimensional Perlin noise for camera shakes: a pseudo random value per integer, smoothed with
// its neighbours and cosine-interpolated between integers, summed over at most six octaves.
// The instance walks a time back and forth over 0..100 and reads the noise at three offsets, one per
// axis, each blended with its value of the last update by the definition's smoothing.
//
// Guessed: the instance's member names.
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlCameraPerlinNoise.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

// The file's own helpers, in an anonymous namespace.
namespace
{
	inline float Noise(int n)
	{
		n = (n << 13) ^ n;
		return static_cast<float>(1.0 - ((n * (n * n * 15731 + 789221) - 0x2DF722F3) & 0x7FFFFFFF) / static_cast<double>(1.0737418e9f));
	}

	float SmoothedNoise(float x)
	{
		const int centre = static_cast<int>(x);
		const int below = static_cast<int>(x - 1.0f);
		const int above = static_cast<int>(x + 1.0f);
		return static_cast<float>(Noise(below) * 0.25 + Noise(centre) * 0.5 + Noise(above) * 0.25);
	}

	float InterpolatedNoise(float x)
	{
		const float whole = static_cast<float>(static_cast<int>(x));
		const float fraction = x - whole;
		const float step = x < 0.0f ? -1.0f : 1.0f;
		const float angle = static_cast<float>(fraction * static_cast<double>(kPi));
		const float cosine = cosf(angle);
		const float blend = static_cast<float>((1.0f - cosine) * 0.5);
		const float next = whole + step;
		return static_cast<float>(SmoothedNoise(next) * static_cast<double>(blend) + SmoothedNoise(whole) * (1.0f - blend));
	}
}

float SlCameraPerlinNoise::GetPerlinNoise(float x, float persistence, int octaves)
{
	float total = 0.0f;
	int count = octaves - 1;
	if (count < 0)
	{
		count = 0;
	}
	else if (count > 6)
	{
		count = 6;
	}
	for (int i = 0; i < count; ++i)
	{
		const float octave = static_cast<float>(i);
		const float frequency = pow(2.0f, octave);
		const float value = InterpolatedNoise(static_cast<float>(static_cast<int>(frequency)) * x);
		total += pow(persistence, octave) * value;
	}
	return total;
}

void SlCameraShakePerlinNoiseInstance::Update(const SlCameraPerlinNoise& def, float dt, float scale, float& yaw, float& pitch, float& roll, float n)
{
	const float time = m_time + dt * m_direction;
	m_time = time;
	if (time > 100.0)
	{
		m_direction = -1.0f;
	}
	else if (time < 0.0f)
	{
		m_direction = 1.0f;
	}
	const int octaves = def.m_uPerlinOctaves;
	pitch = static_cast<float>(SlCameraPerlinNoise::GetPerlinNoise(static_cast<float>(m_time + 20.0), def.m_fPerlinPersistence, octaves) * (def.m_fPitchScale * scale));
	// Not in the original: the noise clock moves by dt a call, which callers give per 60 Hz step; one that runs at another
	// step passes it scaled (rate * n) and n, and the smoothing is that step's share (SeTickRate)
	const float smooth = n == 1.0f ? def.m_fSmooth : SeTickRate::Fraction(def.m_fSmooth, n);
	const float keep = 1.0f - smooth;
	const float smoothedPitch = m_previousPitch * keep + smooth * pitch;
	pitch = smoothedPitch;
	const float yawNoise = static_cast<float>(SlCameraPerlinNoise::GetPerlinNoise(static_cast<float>(m_time + 40.0),
		def.m_fPerlinPersistence, octaves) * (def.m_fYawScale * scale));
	yaw = yawNoise * smooth + m_previousYaw * keep;
	const float rollNoise = static_cast<float>(SlCameraPerlinNoise::GetPerlinNoise(static_cast<float>(m_time + 60.0),
		def.m_fPerlinPersistence, octaves) * (def.m_fRollScale * scale));
	roll = rollNoise * smooth + m_previousRoll * keep;
	m_previousPitch = smoothedPitch;
	m_previousYaw = yaw;
	m_previousRoll = roll;
}
