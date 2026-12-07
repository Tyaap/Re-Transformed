#pragma once
// Hand-written: OpenEXR's half, under its original name (half::half(float), half::convert, half::overflow, half::_eLut,
// half::_toFloat). The constructor is the header's inline one: used in SlScenePSSMMaskTask::Init, and out of line where it is
// not (between SlIndexStream.cpp and SlXml.cpp). The rest is SlMaths/Common/SlSoftwareHalf.cpp. Not verified against the
// running game.

class half
{
public:
	// a float's bits and the float
	union uif
	{
		unsigned int i;
		float f;
	};

	half(float f);
	half& operator=(float f);

	unsigned short m_bits;

	static short convert(int bits);    // 0x0041C930
	static float overflow();

	static const uif _toFloat[1 << 16];             // every half's float by the half's bits
	static const unsigned short _eLut[1 << 9];      // 0x00A622E0
};

// OpenEXR's float assignment: a half made from the float, copied (the float parameter goes through a slot)
inline half& half::operator=(float f)
{
	*this = half(f);
	return *this;
}

inline half::half(float f)
{
	uif x;
	x.f = f;
	if (f == 0)
	{
		// zero keeps its sign
		m_bits = (x.i >> 16);
	}
	else
	{
		int e = (x.i >> 23) & 0x000001ff;
		e = _eLut[e];
		if (e)
		{
			// a normal half: the mantissa rounded to nearest even
			int m = x.i & 0x007fffff;
			m_bits = e + ((m + 0x00000fff + ((m >> 13) & 1)) >> 13);
		}
		else
		{
			// subnormals, infinity, not-a-number and the rounding overflow
			m_bits = convert(x.i);
		}
	}
}
