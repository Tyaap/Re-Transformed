#pragma once
// Hand-written. The name a scene-graph node keeps in a node pointer slot until the node it names
// is found (SeGraphNode +0x68, the definition, while node flag 0x02000000 says "unresolved"):
// for a node loaded from a file (node flag 0x80) a block that starts with the name's hash and
// goes on with the name text; otherwise an SlStringT<char> (hashed with GetHash).
//
// Known from the PC binary: SeInstanceNode::OnCreatedObjectFromFile reads the hash
// from +0 with flag 0x80 and prints the text at +4 in its "Could not find Definition Node" warning.
// Guessed: the type and member names.
struct SeFileNodeName
{
	unsigned int m_hash;            // +0x0
	char m_text[4];                 // +0x4 the name, zero-terminated (as long as it needs)
};
