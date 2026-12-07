// Included inside class cGrandPrixPodium (docs/Overrides.csv: declare): one of the twelve podium
// racer records from +0x20 (0x28 bytes each), built and destroyed by the eh vector constructor
// iterator in the podium's constructor.
//
// Known: the original's class name (with an out-of-line constructor and
// destructor: 0x007571D0 / 0x007571F0 here), the layout (the constructor clears the string's words
// and the node; the destructor releases the node, then frees the string) and that the node is a
// graph node (ClearData calls SeGraphNode::RemoveFromGraph on it). Assumed: the member names and
// the two words after the string (never touched). Not verified against the running game.
struct Character
{
	Character();                                    // 0x007571D0
	~Character();                                   // 0x007571F0

	SlStringT<char> m_resourceName;               // +0x00 the model's resource (LoadCharacter)
	SePtr<SeGraphNode> m_node;                 // +0x20 the model's node once attached
};
