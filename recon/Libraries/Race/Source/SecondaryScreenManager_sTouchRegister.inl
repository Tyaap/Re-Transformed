// An element of the touch object list (+0x338, a std::list; the original's SecondaryScreenManager::sTouchRegister):
// a SumoTool object hash and the callback told of touches inside it. The list's own bodies are
// VC++ 2010's: _Buynode out of line (0x006A1FA0), push_back inlined into AddTouchObject.
// Member names are descriptive.
class sTouchRegister
{
public:
	unsigned int m_object;                              // +0x00 the SumoTool object hash
	TouchCallback* m_pCallback;                         // +0x04
};
