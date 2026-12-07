#pragma once
// Se_TRect<T>: the engine's rectangle (hand-written).
// Known from the original's symbols (Wii U): the name, and GetLeft / GetTop / GetWidth / GetHeight
// reading +0x0 / +0x4 / +0x8 / +0xC of Se_TRect<float>; the debug renderer's 2D rect calls take one
// by const reference. The PC callers build it as left, top, width, height.
// Guessed: the member names, the file name and the constructors.

template <class T>
class Se_TRect
{
public:
	Se_TRect()
	{
	}

	Se_TRect(T left, T top, T width, T height)
		: m_left(left), m_top(top), m_width(width), m_height(height)
	{
	}

	T GetLeft() const
	{
		return m_left;
	}

	T GetTop() const
	{
		return m_top;
	}

	T GetWidth() const
	{
		return m_width;
	}

	T GetHeight() const
	{
		return m_height;
	}

	T m_left;                                                           // +0x0
	T m_top;                                                            // +0x4
	T m_width;                                                          // +0x8
	T m_height;                                                         // +0xC
};
