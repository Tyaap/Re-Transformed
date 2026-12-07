#pragma once
// SlColour<R, G, B, A>: the engine's 8-bit-per-channel colour (hand-written).
//
// Known from the original's symbols (SlColour<0, 1, 2, 3> in the debug renderer's line and rect calls,
// with a default constructor): four bytes, the template arguments giving where red, green, blue
// and alpha are stored (as SlColourf). The PC vehicle lights read the channels as single bytes and
// copy the colour as one word, which the union keeps.
//
// Guessed: the member names, the packed word and its constructor. Not verified against the running game.

template <int R, int G, int B, int A>
class SlColour
{
public:
	SlColour()
	{
	}

	// the colour from its packed word
	explicit SlColour(unsigned int packed)
	{
		m_packed = packed;
	}

	// the colour from its four channels (guessed; the minimap callback builds its vertex colour
	// from four bytes converted right to left)
	SlColour(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
	{
		m_v[R] = red;
		m_v[G] = green;
		m_v[B] = blue;
		m_v[A] = alpha;
	}

	unsigned char Red() const
	{
		return m_v[R];
	}

	unsigned char Green() const
	{
		return m_v[G];
	}

	unsigned char Blue() const
	{
		return m_v[B];
	}

	unsigned char Alpha() const
	{
		return m_v[A];
	}

	union
	{
		unsigned char m_v[4];
		unsigned int m_packed;
	};
};

typedef SlColour<0, 1, 2, 3> SlColourRGBA;
typedef SlColour<2, 1, 0, 3> SlColourBGRA;

void SlColour_Lerp(unsigned char* colour, const unsigned char* to, float t);  // 0x0049DE20
