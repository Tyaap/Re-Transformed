#pragma once
// The game builds with Visual Studio 2026 (v145); the original was built with Visual C++ 2010 SP1 (_MSC_VER 1600).
// What the two compilers and their runtimes do differently, kept so the code still builds with either.
#if defined(_MSC_VER) && _MSC_VER >= 1900
#define SL_NOEXCEPT noexcept
#define SL_MODERN_MSVC 1
#else
#define SL_NOEXCEPT throw()
#define SL_MODERN_MSVC 0
#endif

// Every file gets this header first (Sart.Cpp.props: ForcedIncludeFiles). VC++ 2010's <math.h> declared the C++
// float overloads (float sin(float), sqrt, pow, floor, ...: on x86 each the double function rounded to float); the
// Universal CRT's <math.h> has none, so sin(float) would call the double sin and keep the double result. <cmath>
// declares them at global scope, as the old <math.h> did.
#if defined(__cplusplus) && SL_MODERN_MSVC
#include <cmath>
#endif

// C99 rounding helpers that VC++ 2010's CRT lacks: round to nearest in the current FPU mode.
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
