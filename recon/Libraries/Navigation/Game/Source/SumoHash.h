#pragma once
// Hand-written: the game's name hash (SumoTool Hash.cpp): Bob Jenkins' "lookup2" over a byte
// string, with the golden ratio 0x9E3779B9 for a and b and 0x04C11DB7 as the initial value. The
// hash has two copies (Hash.cpp's sumohash and Navigation.cpp's); both call the one mix.

void mix(unsigned int& a, unsigned int& b, unsigned int& c);   // 0x004932B0

namespace SumoHash
{
	const unsigned int kGoldenRatio = 0x9E3779B9;
	const unsigned int kInitialValue = 0x04C11DB7;

	inline unsigned int Word(const unsigned char* k)
	{
		return k[0] + (static_cast<unsigned int>(k[1]) << 8) + (static_cast<unsigned int>(k[2]) << 16) +
			(static_cast<unsigned int>(k[3]) << 24);
	}

	inline unsigned int Bytes(const unsigned char* k, unsigned int length)
	{
		unsigned int a = kGoldenRatio;
		unsigned int b = kGoldenRatio;
		unsigned int c = kInitialValue;
		unsigned int len = length;

		while (len >= 12)
		{
			a += Word(k);
			b += Word(k + 4);
			c += Word(k + 8);
			mix(a, b, c);
			k += 12;
			len -= 12;
		}

		c += length;
		switch (len)
		{
		case 11: c += static_cast<unsigned int>(k[10]) << 24;
		case 10: c += static_cast<unsigned int>(k[9]) << 16;
		case 9:  c += static_cast<unsigned int>(k[8]) << 8;
		case 8:  b += static_cast<unsigned int>(k[7]) << 24;
		case 7:  b += static_cast<unsigned int>(k[6]) << 16;
		case 6:  b += static_cast<unsigned int>(k[5]) << 8;
		case 5:  b += k[4];
		case 4:  a += static_cast<unsigned int>(k[3]) << 24;
		case 3:  a += static_cast<unsigned int>(k[2]) << 16;
		case 2:  a += static_cast<unsigned int>(k[1]) << 8;
		case 1:  a += k[0];
		default: break;
		}
		mix(a, b, c);
		return c;
	}
}
