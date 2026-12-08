#pragma once
// A text kept as one allocated block: the text's FNV-1 hash (seed 0x811C9DC5), then the text itself, zero-terminated.
// SeExtraData keeps its name and class name this way.
//
// Guessed: the type and member names.
struct SeHashedText
{
	unsigned int m_hash; // +0x0
	char m_text[4]; // +0x4 the text, zero-terminated (as long as it needs)
};
