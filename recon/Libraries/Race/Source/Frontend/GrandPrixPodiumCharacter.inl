// Included inside class cGrandPrixPodium: one of the twelve podium racer records (0x28 bytes each),
// built by the podium's constructor as an array.
//
// Guessed: the member names and the two words after the string (never touched).
struct Character
{
	Character();  // 0x007571D0
	~Character();  // 0x007571F0

	SlStringT<char> m_resourceName; // +0x00 the model's resource (LoadCharacter)
	SePtr<SeGraphNode> m_node; // +0x20 the model's node once attached
};
