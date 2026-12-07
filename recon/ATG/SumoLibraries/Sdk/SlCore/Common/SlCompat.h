#pragma once
// Hand-written. Lets the reconstruction build with both the original compiler (Visual C++ 2010
// SP1, _MSC_VER 1600: the target, for byte matching) and the current MSVC (used by the existing
// tooling while the switch is made). Keep the code itself to what VC++ 2010 accepts:
// no constexpr, range-for, = default / = delete, noexcept, opaque enum declarations,
// variadic templates, initializer lists or alignof.
#if defined(_MSC_VER) && _MSC_VER >= 1900
#define SL_NOEXCEPT noexcept
#define SL_MODERN_MSVC 1
#else
#define SL_NOEXCEPT throw()
#define SL_MODERN_MSVC 0
#endif

// C99 rounding helpers that VC++ 2010's CRT lacks: round to nearest in the current FPU mode, as the
// original's x87 fistp does.
#if !SL_MODERN_MSVC
inline long lrintf(float value)
{
	long result;
	__asm fld value
	__asm fistp result
	return result;
}

inline long long llrint(double value)
{
	long long result;
	__asm fld value
	__asm fistp result
	return result;
}

inline long long llrintf(float value)
{
	long long result;
	__asm fld value
	__asm fistp result
	return result;
}
#endif
