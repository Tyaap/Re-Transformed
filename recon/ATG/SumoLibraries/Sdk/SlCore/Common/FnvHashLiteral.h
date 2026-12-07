#pragma once

// The FNV-1 hash (prime 0x1000193, each character sign-extended and xor-ed in after the multiply) of a
// string literal, continuing from a seed (every caller passes the FNV offset basis); N is the array
// size, so the hash covers the N - 1 characters (SlStringIdHash<N>::Calc).

const unsigned int kFnvOffsetBasis = 0x811C9DC5;
const unsigned int kFnvPrime = 0x1000193;

template <unsigned int N>
struct SlStringIdHash
{
	static unsigned int Calc(const char(&text)[N], unsigned int hash)
	{
		for (unsigned int i = 0; i < N - 1; ++i)
		{
			hash = (hash * kFnvPrime) ^ text[i];
		}
		return hash;
	}
};

// The same hash continuing from a seed (callers pass kFnvOffsetBasis). Name Guessed; one out-of-line copy
// (0x00404360) in the early COMDAT block.
inline unsigned int HashName(const char* text, unsigned int hash)
{
	for (; *text != 0; ++text)
	{
		hash = hash * kFnvPrime ^ static_cast<unsigned int>(static_cast<int>(*text));
	}
	return hash;
}
inline unsigned int FnvHashString(const char* text)
{
	unsigned int hash = kFnvOffsetBasis;
	for (; *text != 0; ++text)
	{
		hash = hash * kFnvPrime ^ static_cast<unsigned int>(static_cast<int>(*text));
	}
	return hash;
}
