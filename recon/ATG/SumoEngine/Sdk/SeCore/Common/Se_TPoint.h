#pragma once
// Se_TPoint<T>: the engine's 2D point (hand-written).
// Known from the original's symbols (Wii U): the name, and GetX / GetY reading +0x0 / +0x4 of
// Se_TPoint<float>; the debug renderer's text extents are returned through one.
// Guessed: the member names, the file name and the constructors.

template <class T>
class Se_TPoint
{
public:
	Se_TPoint()
	{
	}

	Se_TPoint(T x, T y)
		: m_x(x), m_y(y)
	{
	}

	T GetX() const
	{
		return m_x;
	}

	T GetY() const
	{
		return m_y;
	}

	T m_x;                                                              // +0x0
	T m_y;                                                              // +0x4
};
