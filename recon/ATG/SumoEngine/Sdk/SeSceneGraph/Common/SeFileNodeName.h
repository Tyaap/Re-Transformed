#pragma once
// The name a scene-graph node keeps in a node pointer slot until the node it names
// is found (the slot holds the definition while the node is unresolved): for a node loaded from a file
// a block that starts with the name's hash and goes on with the name text; otherwise an SlStringT<char>
// (hashed with GetHash).
//
// Guessed: the type and member names.
struct SeFileNodeName
{
	unsigned int m_hash; // +0x0
	char m_text[4]; // +0x4 the name, zero-terminated (as long as it needs)
};
