#pragma once
// Hand-written. The Sumo library's quick 32-bit random number generator: a xorshift (13, 17, 5) of one state word. The
// class and Seed / genrand_f32 are the console build's names (Seed__13SlQuickRand32FUi and
// genrand_f32__13SlQuickRand32Fv); genrand_u32 and the two ranged forms are guessed. Everything is inline here.
// The game's generators are Libraries/Race/Source/SuMTRand.cpp's RandGame / RandDraw / RandNet (SuMTRand.h).

class SlQuickRand32
{
public:
	SlQuickRand32()
		: m_state(0x12345678)
	{
	}

	// a zero state would stay zero
	void Seed(unsigned int seed)
	{
		if (seed == 0)
		{
			seed = 1;
		}
		m_state = seed;
	}

	unsigned int genrand_u32()
	{
		unsigned int x = m_state;
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		m_state = x;
		return x;
	}

	// 0 .. range - 1
	unsigned int genrand_u32(unsigned int range)
	{
		return genrand_u32() % range;
	}

	// 0 .. 1, from the low 23 bits (the PC copies divide by a double)
	float genrand_f32()
	{
		return static_cast<float>(genrand_u32() & 0x7FFFFF) / 8388607.0f;
	}

	float genrand_f32(float minimum, float maximum)
	{
		return (maximum - minimum) * genrand_f32() + minimum;
	}

	unsigned int m_state;               // +0x00
};
