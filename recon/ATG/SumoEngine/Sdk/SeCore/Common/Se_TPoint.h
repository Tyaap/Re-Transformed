#pragma once
// Se_TPoint<T>: the engine's 2D point. Guessed: the member names, the file name and the constructors.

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

	T m_x; // +0x0
	T m_y; // +0x4
};
