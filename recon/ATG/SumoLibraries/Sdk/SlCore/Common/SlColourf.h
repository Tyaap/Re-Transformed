#pragma once
// SlColourf<R, G, B, A>: the engine's floating point colour (hand-written).
//
// Known from the original's symbols (SlColourf<0, 1, 2, 3> in every use: GetEntityColour,
// SetColourMul / SetColourAdd, UpdateVisibility, ForceUpdateLightColour): four floats, the
// template arguments giving where red, green, blue and alpha are stored. It has a default
// constructor, one taking the four channels, operator[] (by reference and by value) and an
// assignment from a colour of another channel order.
//
// Not verified against the running game.

template <int R, int G, int B, int A>
class SlColourf
{
public:
	SlColourf()
	{
	}

	SlColourf(float r, float g, float b, float a)
	{
		m_v[R] = r;
		m_v[G] = g;
		m_v[B] = b;
		m_v[A] = a;
	}

	float& operator[](int index)
	{
		return m_v[index];
	}

	float operator[](int index) const
	{
		return m_v[index];
	}

	template <int R2, int G2, int B2, int A2>
	SlColourf& operator=(const SlColourf<R2, G2, B2, A2>& other)
	{
		m_v[R] = other[R2];
		m_v[G] = other[G2];
		m_v[B] = other[B2];
		m_v[A] = other[A2];
		return *this;
	}

	float m_v[4];
};

typedef SlColourf<0, 1, 2, 3> SlColourfRGBA;
