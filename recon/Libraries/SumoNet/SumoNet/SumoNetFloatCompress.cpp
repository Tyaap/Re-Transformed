// Quantises a float in [min, max] into `bits` bits (rounded to nearest, clamped) and back.
// Values at or below the minimum compress to 0.
#include "SumoNetFloatCompress.h"

namespace SumoNet
{
	unsigned int NetFloatCompress(unsigned char bits, float value, float minimum, float maximum)
	{
		const unsigned int maxCode = (1u << bits) - 1;
		if (value <= minimum)
		{
			return 0;
		}

		const float scale = static_cast<float>(maxCode);
		const float range = maximum - minimum;
		const float normalised = (value - minimum) / range;
		const float scaled = scale * normalised;
		const float rounded = scaled + 0.5f;
		unsigned int code = static_cast<unsigned int>(rounded);
		if (code >= maxCode)
		{
			code = maxCode;
		}
		return code;
	}

	float NetFloatDecompress(unsigned char bits, unsigned int code, float minimum, float maximum)
	{
		const unsigned int maxCode = (1u << bits) - 1;
		const float range = maximum - minimum;
		const float step = range / static_cast<float>(maxCode);
		return static_cast<float>(code) * step + minimum;
	}
}
