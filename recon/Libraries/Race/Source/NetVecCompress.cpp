// Compression of vectors and quaternions for the network: a component in -scale..scale is stored
// with a square root curve (more precision near zero); Get4DVectorOrder sorts a 4 vector by
// magnitude into one of 24 orders (returns the order index, outputs w first then the others in
// the order of the smallest-three scheme) and Set4DVectorOrder applies an order back. The
// compressed direction packs a 3 bit axis order, a sign bit and two components.
// The generated header declares these free functions
// with void returns, so they are declared here with the real types and that header is not
// included. A comparison written `a < b != (a == b)` in the pseudo-C is `a <= b`. The square
// root arguments of Net3DVectorDecompress are read from the inverse of the encoder: 1 - a*a - b*b for
// the dropped component.
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/NetVecCompress.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>

float NetVectorComponentDecompress(unsigned char bits, unsigned int value, float scale)
{
	float f = static_cast<float>(value);
	f = f / static_cast<float>((1 << bits) - 1);
	f = (f + f) - 1.0f;
	if (f < 0.0f)
	{
		f = f + 1.0f;
		f = f * f;
		f = f - 1.0f;
	}
	else
	{
		f = 1.0f - f;
		f = f * f;
		f = 1.0f - f;
	}
	return f * scale;
}

int NetVectorComponentCompress(unsigned int bits, float value, float scale)
{
	const int maxCode = (1 << bits) - 1;
	if (value <= -scale)
	{
		return 0;
	}
	if (scale <= value)
	{
		return maxCode;
	}
	const float ratio = value / scale;
	float f;
	if (ratio < 0.0f)
	{
		f = sqrtf(1.0f + ratio) - 1.0f;
	}
	else
	{
		f = 1.0f - sqrtf(1.0f - ratio);
	}
	const float top = static_cast<float>(maxCode);
	f = (f + 1.0f) * 0.5f;
	f = top * f;
	f = f + 0.5f;
	if (!(f >= top))
	{
		return static_cast<int>(static_cast<unsigned int>(f));
	}
	return maxCode;
}

namespace
{
	// the component orders: the components by magnitude, largest first (Get4DVectorOrder / Set4DVectorOrder:
	// w x y z of the outputs; the 3 bit order of a compressed direction: the largest, then the two stored).
	// Guessed: the names.
	enum
	{
		k4DOrder_WXYZ = 0,
		k4DOrder_WXZY = 1,
		k4DOrder_WZXY = 2,
		k4DOrder_WYXZ = 3,
		k4DOrder_WYZX = 4,
		k4DOrder_WZYX = 5,
		k4DOrder_ZXYW = 6,
		k4DOrder_ZXWY = 7,
		k4DOrder_ZWXY = 8,
		k4DOrder_ZYXW = 9,
		k4DOrder_ZYWX = 10,
		k4DOrder_ZWYX = 11,
		k4DOrder_YXWZ = 12,
		k4DOrder_YXZW = 13,
		k4DOrder_YZXW = 14,
		k4DOrder_YWXZ = 15,
		k4DOrder_YWZX = 16,
		k4DOrder_YZWX = 17,
		k4DOrder_XYWZ = 18,
		k4DOrder_XYZW = 19,
		k4DOrder_XZYW = 20,
		k4DOrder_XWYZ = 21,
		k4DOrder_XWZY = 22,
		k4DOrder_XZWY = 23,
	};

	enum
	{
		k3DOrder_XYZ = 0,
		k3DOrder_XZY = 1,
		k3DOrder_ZXY = 2,
		k3DOrder_YXZ = 3,
		k3DOrder_YZX = 4,
		k3DOrder_ZYX = 5,
	};
}

int Get4DVectorOrder(const SlSimdMath::SlVector4& v, float& a, float& b, float& c, float& d)
{
	const float absX = fabsf(v[0]);
	const float absY = fabsf(v[1]);
	const float absZ = fabsf(v[2]);
	const float absW = fabsf(v[3]);
	if (absX <= absW && absY <= absX && absZ <= absY)
	{
		a = v[3];
		b = v[0];
		c = v[1];
		d = v[2];
		return k4DOrder_WXYZ;
	}
	if (absX <= absW && absZ <= absX && absY <= absZ)
	{
		a = v[3];
		b = v[0];
		c = v[2];
		d = v[1];
		return k4DOrder_WXZY;
	}
	if (absZ <= absW && absX <= absZ && absY <= absX)
	{
		a = v[3];
		b = v[2];
		c = v[0];
		d = v[1];
		return k4DOrder_WZXY;
	}
	if (absY <= absW && absX <= absY && absZ <= absX)
	{
		a = v[3];
		b = v[1];
		c = v[0];
		d = v[2];
		return k4DOrder_WYXZ;
	}
	if (absY <= absW && absZ <= absY && absX <= absZ)
	{
		a = v[3];
		b = v[1];
		c = v[2];
		d = v[0];
		return k4DOrder_WYZX;
	}
	if (absZ <= absW && absY <= absZ && absX <= absY)
	{
		a = v[3];
		b = v[2];
		c = v[1];
		d = v[0];
		return k4DOrder_WZYX;
	}
	if (absX <= absZ && absY <= absX && absW <= absY)
	{
		a = v[2];
		b = v[0];
		c = v[1];
		d = v[3];
		return k4DOrder_ZXYW;
	}
	if (absX <= absZ && absW <= absX && absY <= absW)
	{
		a = v[2];
		b = v[0];
		c = v[3];
		d = v[1];
		return k4DOrder_ZXWY;
	}
	if (absW <= absZ && absX <= absW && absY <= absX)
	{
		a = v[2];
		b = v[3];
		c = v[0];
		d = v[1];
		return k4DOrder_ZWXY;
	}
	if (absY <= absZ && absW <= absY && absX <= absW)
	{
		a = v[2];
		b = v[1];
		c = v[3];
		d = v[0];
		return k4DOrder_ZYWX;
	}
	if (absY <= absZ && absX <= absY && absW <= absX)
	{
		a = v[2];
		b = v[1];
		c = v[0];
		d = v[3];
		return k4DOrder_ZYXW;
	}
	if (absW <= absZ && absY <= absW && absX <= absY)
	{
		a = v[2];
		b = v[3];
		c = v[1];
		d = v[0];
		return k4DOrder_ZWYX;
	}
	if (absX <= absY && absW <= absX && absZ <= absW)
	{
		a = v[1];
		b = v[0];
		c = v[3];
		d = v[2];
		return k4DOrder_YXWZ;
	}
	if (absX <= absY && absZ <= absX && absW <= absZ)
	{
		a = v[1];
		b = v[0];
		c = v[2];
		d = v[3];
		return k4DOrder_YXZW;
	}
	if (absZ <= absY && absX <= absZ && absW <= absX)
	{
		a = v[1];
		b = v[2];
		c = v[0];
		d = v[3];
		return k4DOrder_YZXW;
	}
	if (absW <= absY && absX <= absW && absZ <= absX)
	{
		a = v[1];
		b = v[3];
		c = v[0];
		d = v[2];
		return k4DOrder_YWXZ;
	}
	if (absW <= absY && absZ <= absW && absX <= absZ)
	{
		a = v[1];
		b = v[3];
		c = v[2];
		d = v[0];
		return k4DOrder_YWZX;
	}
	if (absZ <= absY && absW <= absZ && absX <= absW)
	{
		a = v[1];
		b = v[2];
		c = v[3];
		d = v[0];
		return k4DOrder_YZWX;
	}
	if (absY <= absX && absW <= absY && absZ <= absW)
	{
		a = v[0];
		b = v[1];
		c = v[3];
		d = v[2];
		return k4DOrder_XYWZ;
	}
	if (absY <= absX && absZ <= absY && absW <= absZ)
	{
		a = v[0];
		b = v[1];
		c = v[2];
		d = v[3];
		return k4DOrder_XYZW;
	}
	if (absZ <= absX && absY <= absZ && absW <= absY)
	{
		a = v[0];
		b = v[2];
		c = v[1];
		d = v[3];
		return k4DOrder_XZYW;
	}
	if (absW <= absX && absY <= absW && absZ <= absY)
	{
		a = v[0];
		b = v[3];
		c = v[1];
		d = v[2];
		return k4DOrder_XWYZ;
	}
	if (absW <= absX && absZ <= absW && absY <= absZ)
	{
		a = v[0];
		b = v[3];
		c = v[2];
		d = v[1];
		return k4DOrder_XWZY;
	}
	a = v[0];
	b = v[2];
	c = v[3];
	d = v[1];
	return k4DOrder_XZWY;
}

// The smallest-three packing: the first of the three components (bits / 3 + 1 bits, in
// -1/sqrt2..1/sqrt2), the second (bits / 3, limited by what the first leaves: |first|, or
// sqrt(1.001 - 2 first^2) once |first| passes 1/sqrt3) and the third (bits / 3 - 1, limited by
// sqrt(1.001 - 2 first^2 - second^2) or |second| when that is smaller); each limit is taken from
// the decompressed value so both ends agree. Pack returns the packed word it also stores.
// Net3DVectorCompress stores the axis order (3 bits: which component is the largest and the order
// of the other two), the largest component's sign (bit 3) and the two smaller components (from
// bit 4). NetQuaternionDecompress rebuilds the dropped component as sqrt(1 - a^2 - b^2 - c^2) and
// reorders by the order bits (5 bits above the packed components).
void Pack4DSmallest(unsigned int bits, float a, float b, float c, int& out)
{
	const unsigned int small = bits / 3;
	const unsigned int large = small + 1;
	const unsigned int packedA = NetVectorComponentCompress(large, a, 0.70710677f);
	out = static_cast<int>(packedA);
	const float first = NetVectorComponentDecompress(static_cast<unsigned char>(large), packedA, 0.70710677f);
	float limit = fabsf(first);
	if (limit > 0.57735026f)
	{
		const float rest = 1.001f - (first * first + first * first);
		limit = rest < 0.0f ? 0.0f : sqrtf(rest);
	}
	const unsigned int packedB = NetVectorComponentCompress(small, b, limit);
	out |= static_cast<int>(packedB << large);
	const float second = NetVectorComponentDecompress(static_cast<unsigned char>(small), packedB, limit);
	float thirdLimit = 0.0f;
	const float thirdRest = 1.001f - (first * first + first * first) - second * second;
	if (!(thirdRest < 0.0f))
	{
		const float root = sqrtf(thirdRest);
		thirdLimit = fabsf(second) < root ? fabsf(second) : root;
	}
	out |= (NetVectorComponentCompress(small - 1, c, thirdLimit) << (large + small));
}

void Unpack4DSmallest(unsigned int bits, int packed, float& a, float& b, float& c)
{
	const unsigned int large = bits / 3 + 1;
	const unsigned int small = large - 1;
	const unsigned int last = small - 1;
	const unsigned int smallMask = (1u << small) - 1u;
	const unsigned int lastMask = (1u << last) - 1u;
	const unsigned int largeMask = (1u << large) - 1u;
	a = NetVectorComponentDecompress(large, largeMask & static_cast<unsigned int>(packed), 0.70710677f);
	float limit = fabsf(a);
	if (limit > 0.57735026f)
	{
		const float rest = static_cast<float>(1.001f - (a * a + a * a));
		limit = rest < 0.0f ? 0.0f : sqrtf(rest);
	}
	b = NetVectorComponentDecompress(small, static_cast<unsigned int>(packed >> large) & smallMask, limit);
	float thirdLimit = 0.0f;
	const float thirdRest = static_cast<float>(1.001f - (a * a + a * a)) - b * b;
	if (!(thirdRest < 0.0f))
	{
		const float root = sqrtf(thirdRest);
		thirdLimit = root > fabsf(b) ? fabsf(b) : root;
	}
	c = NetVectorComponentDecompress(last, static_cast<unsigned int>(packed >> (large + small)) & lastMask, thirdLimit);
}

void Set4DVectorOrder(int mode, float w, float x, float y, float z, SlSimdMath::SlVector4& vector)
{
	SlSimdMath::SlVector4& out = vector;
	switch (mode) {
	case k4DOrder_WXYZ:
		out[3] = w;
		out[0] = x;
		out[1] = y;
		out[2] = z;
		return;
	case k4DOrder_WXZY:
		out[3] = w;
		out[0] = x;
		out[2] = y;
		out[1] = z;
		return;
	case k4DOrder_WZXY:
		out[3] = w;
		out[2] = x;
		out[0] = y;
		out[1] = z;
		return;
	case k4DOrder_WYXZ:
		out[3] = w;
		out[1] = x;
		out[0] = y;
		out[2] = z;
		return;
	case k4DOrder_WYZX:
		out[3] = w;
		out[1] = x;
		out[2] = y;
		out[0] = z;
		return;
	case k4DOrder_WZYX:
		out[3] = w;
		out[2] = x;
		out[1] = y;
		out[0] = z;
		return;
	case k4DOrder_ZXYW:
		out[2] = w;
		out[0] = x;
		out[1] = y;
		out[3] = z;
		return;
	case k4DOrder_ZXWY:
		out[2] = w;
		out[0] = x;
		out[3] = y;
		out[1] = z;
		return;
	case k4DOrder_ZWXY:
		out[2] = w;
		out[3] = x;
		out[0] = y;
		out[1] = z;
		return;
	case k4DOrder_ZYXW:
		out[2] = w;
		out[1] = x;
		out[0] = y;
		out[3] = z;
		return;
	case k4DOrder_ZYWX:
		out[2] = w;
		out[1] = x;
		out[3] = y;
		out[0] = z;
		return;
	case k4DOrder_ZWYX:
		out[2] = w;
		out[3] = x;
		out[1] = y;
		out[0] = z;
		return;
	case k4DOrder_YXWZ:
		out[1] = w;
		out[0] = x;
		out[3] = y;
		out[2] = z;
		return;
	case k4DOrder_YXZW:
		out[1] = w;
		out[0] = x;
		out[2] = y;
		out[3] = z;
		return;
	case k4DOrder_YZXW:
		out[1] = w;
		out[2] = x;
		out[0] = y;
		out[3] = z;
		return;
	case k4DOrder_YWXZ:
		out[1] = w;
		out[3] = x;
		out[0] = y;
		out[2] = z;
		return;
	case k4DOrder_YWZX:
		out[1] = w;
		out[3] = x;
		out[2] = y;
		out[0] = z;
		return;
	case k4DOrder_YZWX:
		out[1] = w;
		out[2] = x;
		out[3] = y;
		out[0] = z;
		return;
	case k4DOrder_XYWZ:
		out[0] = w;
		out[1] = x;
		out[3] = y;
		out[2] = z;
		return;
	case k4DOrder_XYZW:
		out[0] = w;
		out[1] = x;
		out[2] = y;
		out[3] = z;
		return;
	case k4DOrder_XZYW:
		out[0] = w;
		out[2] = x;
		out[1] = y;
		out[3] = z;
		return;
	case k4DOrder_XWYZ:
		out[0] = w;
		out[3] = x;
		out[1] = y;
		out[2] = z;
		return;
	case k4DOrder_XWZY:
		out[0] = w;
		out[3] = x;
		out[2] = y;
		out[1] = z;
		return;
	default:
		out[0] = w;
		out[2] = x;
		out[3] = y;
		out[1] = z;
		return;
	}
}

void Net3DVectorCompress(unsigned int bits, const SlSimdMath::SlVector4& vector, int& out)
{
	unsigned int smallBits;
	unsigned int largeBits;
	if ((bits & 1) == 0)
	{
		smallBits = (bits - 4) >> 1;
		largeBits = smallBits;
	}
	else
	{
		smallBits = (bits - 5) >> 1;
		largeBits = smallBits + 1;
	}
	const SlSimdMath::SlVector4& v = vector;
	const float ax = fabsf(v[0]);
	const float ay = fabsf(v[1]);
	const float az = fabsf(v[2]);
	float largest;
	float first;
	float second;
	if (!(ax > ay))
	{
		if (!(ay > az))
		{
			out = k3DOrder_ZYX;
			largest = v[2];
			first = v[1];
			second = v[0];
		}
		else if (az < ax)
		{
			out = k3DOrder_YXZ;
			largest = v[1];
			first = v[0];
			second = v[2];
		}
		else
		{
			out = k3DOrder_YZX;
			largest = v[1];
			first = v[2];
			second = v[0];
		}
	}
	else if (!(ay > az))
	{
		if (!(ax > az))
		{
			out = k3DOrder_ZXY;
			largest = v[2];
			first = v[0];
			second = v[1];
		}
		else
		{
			out = k3DOrder_XZY;
			largest = v[0];
			first = v[2];
			second = v[1];
		}
	}
	else
	{
		out = k3DOrder_XYZ;
		largest = v[0];
		first = v[1];
		second = v[2];
	}
	if (largest < 0.0f)
	{
		out |= 8;
	}
	const unsigned int packedFirst = NetVectorComponentCompress(largeBits, first, 0.70710677f);
	out |= static_cast<int>(packedFirst << 4);
	const int lower = out;
	const float decoded = NetVectorComponentDecompress(static_cast<unsigned char>(largeBits), packedFirst, 0.70710677f);
	float limit = fabsf(decoded);
	if (limit > 0.57735026f)
	{
		const float rest = 1.0f - (decoded * decoded + decoded * decoded);
		limit = rest < 0.0f ? 0.0f : sqrtf(rest);
	}
	const unsigned int packedSecond = NetVectorComponentCompress(smallBits, second, limit);
	out = static_cast<int>(packedSecond << (largeBits + 4)) | lower;
}

void Net3DVectorDecompress(unsigned int bits, const int& packed, SlSimdMath::SlVector4& vector)
{
	unsigned char smallBits;
	unsigned char largeBits;
	if ((bits & 1) == 0)
	{
		smallBits = static_cast<unsigned char>((bits - 4) >> 1);
		largeBits = smallBits;
	}
	else
	{
		smallBits = static_cast<unsigned char>((bits - 5) >> 1);
		largeBits = smallBits + 1;
	}

	const unsigned int value = packed;
	const float first = NetVectorComponentDecompress(
		largeBits, (static_cast<int>(value) >> 4) & ((1u << largeBits) - 1u), 0.70710677f);

	float limit = fabsf(first);
	if (limit > 0.57735026f)
	{
		const float rest = 1.0f - (limit * limit + limit * limit);
		limit = rest < 0.0f ? 0.0f : sqrtf(rest);
	}

	const float second = NetVectorComponentDecompress(
		smallBits, (static_cast<int>(value) >> (largeBits + 4)) & ((1u << smallBits) - 1u), limit);

	const float sign = (value & 8) == 0 ? 1.0f : -1.0f;
	const float largest = sqrtf(1.0f - first * first - second * second) * sign;

	SlSimdMath::SlVector4& out = vector;
	switch (value & 7)
	{
	case k3DOrder_XYZ: out[0] = largest; out[1] = first; out[2] = second; break;
	case k3DOrder_XZY: out[0] = largest; out[2] = first; out[1] = second; break;
	case k3DOrder_ZXY: out[2] = largest; out[0] = first; out[1] = second; break;
	case k3DOrder_YXZ: out[1] = largest; out[0] = first; out[2] = second; break;
	case k3DOrder_YZX: out[1] = largest; out[2] = first; out[0] = second; break;
	default: out[2] = largest; out[1] = first; out[0] = second; break;
	}

	SlSimdMath::ClearW(SlSimdMath::SlVec(vector)).Store(vector);
}

void NetQuaternionCompress(unsigned int bits, const SlSimdMath::SlQuaternion& quaternion, int& out)
{
	float w, x, y, z;
	const int order = Get4DVectorOrder(quaternion, w, x, y, z);
	if (w < 0.0f)
	{
		x = x * -1.0f;
		y = y * -1.0f;
		z = z * -1.0f;
	}
	Pack4DSmallest(bits - 5, x, y, z, out);
	out = out | (order << (bits - 5));
}

void NetQuaternionDecompress(unsigned int bits, const int& packed, SlSimdMath::SlQuaternion& quaternion)
{
	const int value = packed;
	float a;
	float b;
	float c;
	Unpack4DSmallest(bits - 5, value, a, b, c);
	float w = 1.0f - a * a;
	w = w - b * b;
	w = w - c * c;
	w = sqrtf(w);
	SlSimdMath::SlVector4 out;
	Set4DVectorOrder((value >> ((bits - 5) & 0x1F)) & 0x1F, w, a, b, c, out);
	quaternion = SlSimdMath::SlVec(out[0], out[1], out[2], out[3]);
}
