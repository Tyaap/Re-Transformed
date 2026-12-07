#pragma once

namespace SumoNet
{
	unsigned int NetFloatCompress(unsigned char bits, float value, float minimum, float maximum);
	float NetFloatDecompress(unsigned char bits, unsigned int code, float minimum, float maximum);
}
