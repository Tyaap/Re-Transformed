#pragma once
// Hand-written. A text kept as one allocated block: the text's FNV-1 hash (seed 0x811C9DC5),
// then the text itself, zero-terminated. SeExtraData keeps its name (+0x10) and class name (+0x18)
// this way.
//
// Known from the PC binary: the SeExtraData constructor allocates strlen + 5 bytes,
// prints the text at +4 and stores the hash at +0; SeNodeBase::FindExtraData compares
// the hash at +0 of the name block.
// Guessed: the type and member names.
struct SeHashedText
{
	unsigned int m_hash;            // +0x0
	char m_text[4];                 // +0x4 the text, zero-terminated (as long as it needs)
};
