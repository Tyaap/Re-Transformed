
// The signed difference a - b of two counters that wrap around after 2^bits, mapped into
// [-2^(bits-1), 2^(bits-1)] (so 2 - 14 on a 4 bit counter is +4, not -12).
//
// The generated SumoNet_functions.h declares it void with
// three ints (the return value is used), so it is declared here with its return type instead of
// including that header.
#include "Libraries/SumoNet/SumoNet/SumoNetHelpers.h"

namespace SumoNet
{
	int LoopingNumbersSubtract(int a, int b, int bits)
	{
		const int modulus = 1 << bits;
		const int half = modulus / 2;
		int difference = a - b;
		if (difference < -half)
		{
			return difference + modulus;
		}
		if (half < difference)
		{
			difference -= modulus;
		}
		return difference;
	}
}