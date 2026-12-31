// OpenEXR's half (half::convert, half::overflow, half::_eLut, half::_toFloat): the out of line members and
// the tables. The constructor is the header's inline one (SlMaths/Common/SlSoftwareHalf.h).
#include "SlSoftwareHalf.h"

const unsigned short half::_eLut[1 << 9] =
{
	#include "eLut.h"
}; // 0x00A622E0

// OpenEXR's half::overflow: squaring a large float until it overflows raises the floating-point
// overflow flag
float half::overflow()
{
	volatile float f = 1e10f;
	for (int i = 0; i < 10; ++i)
	{
		f *= f;
	}
	return f;
}

// The slow conversion of the float's bits: subnormals and zero, infinity and not-a-number, and the
// rounding overflow. The loop's multiplication by itself raises the floating point overflow.
short half::convert(int bits)
{
	const int s = (bits >> 16) & 0x00008000;
	int e = ((bits >> 23) & 0x000000FF) - (127 - 15);
	int m = bits & 0x007FFFFF;
	if (e <= 0)
	{
		if (e < -10)
		{
			return static_cast<short>(s);
		}
		m = m | 0x00800000;
		const int t = 14 - e;
		const int a = (1 << (t - 1)) - 1;
		const int b = (m >> t) & 1;
		m = (m + a + b) >> t;
		return static_cast<short>(s | m);
	}
	if (e == 0xFF - (127 - 15))
	{
		if (m == 0)
		{
			return static_cast<short>(s | 0x7C00);
		}
		m >>= 13;
		return static_cast<short>(s | 0x7C00 | m | (m == 0));
	}
	m = m + 0x00000FFF + ((m >> 13) & 1);
	if ((m & 0x00800000) != 0)
	{
		m = 0;
		e += 1;
	}
	if (e > 30)
	{
		overflow();
		return static_cast<short>(s | 0x7C00);
	}
	return static_cast<short>(s | (e << 10) | (m >> 13));
}

// every half's float by the half's bits: OpenEXR's generated table (its toFloat.h; the
// halfToFloat conversion of each of the 65536 halves)
const half::uif half::_toFloat[1 << 16] =
{
	#include "toFloat.h"
};    // 0x00A626E0
