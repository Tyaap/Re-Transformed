// The game's name hash: Bob Jenkins' "lookup2" hash with the golden ratio start value
// 0x9E3779B9 for a and b and 0x04C11DB7 as the initial value, over the bytes of the string.
// Hash returns 0 for a null string.
// mix takes its three references in ECX/EDX/EAX and sumohash takes the data pointer in ECX with
// its constant third argument (the initial value) dropped. Hash itself is a plain
// cdecl function and is exact. The header (Hash_functions.h) declares Hash as taking a
// const char*; this file does not include it.
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Navigation/Game/Source/SumoHash.h"

void mix(unsigned int& a, unsigned int& b, unsigned int& c)
{
	a -= b; a -= c; a ^= (c >> 13);
	b -= c; b -= a; b ^= (a << 8);
	c -= a; c -= b; c ^= (b >> 13);
	a -= b; a -= c; a ^= (c >> 12);
	b -= c; b -= a; b ^= (a << 16);
	c -= a; c -= b; c ^= (b >> 5);
	a -= b; a -= c; a ^= (c >> 3);
	b -= c; b -= a; b ^= (a << 10);
	c -= a; c -= b; c ^= (b >> 15);
}

unsigned int sumohash(const unsigned char* k, unsigned int length, unsigned int initval)
{
	unsigned int a = SumoHash::kGoldenRatio;
	unsigned int b = SumoHash::kGoldenRatio;
	unsigned int c = initval;
	unsigned int len = length;

	while (len >= 12)
	{
		a += SumoHash::Word(k);
		b += SumoHash::Word(k + 4);
		c += SumoHash::Word(k + 8);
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

unsigned int Hash(const char* text)
{
	if (text == 0)
	{
		return 0;
	}

	unsigned int length = 0;
	while (text[length] != 0)
	{
		++length;
	}
	return sumohash(reinterpret_cast<const unsigned char*>(text), length, SumoHash::kInitialValue);
}