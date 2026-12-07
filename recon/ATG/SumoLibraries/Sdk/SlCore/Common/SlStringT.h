#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#pragma once
// Hand-written. SlStringT<char>, the engine's string, has no RTTI and is a template, so nothing about it is generated; this is
// the minimum the reconstructed code needs.
// Known (from the out-of-line helpers they call):
// - 0x20 bytes, of which the code uses six words: a temporary is made by zeroing those six and then calling IntAssign(string,
// text, IntGetLength(text)), and destroyed by IntDeleteAll(string), which frees the buffer unless the buffer is not owned, and
// clears the characters and the three words after them.
// - the characters, the length (IntAssign stores it and the terminating zero after the text), the capacity (IntReserve), and a
// word set when the buffer is not owned.
// - appending is IntConcat(string, text, length); copying from another string passes its characters and length to
// IntAssign / IntConcat.
// Assumed: the member names and the meaning of the words not given above (IntAssign clears one of them).
// The matched symbols give the constructors SlStringT(), SlStringT(const T*), the copy constructor and the destructor.
// the text an empty string reads as (a pointer to "")
extern const char* g_pEmptyString;
extern const wchar_t* g_pEmptyString16;

// Tokenize's list: a std::vector of strings (declared here without <vector>)
namespace std
{
	template <class _Ty> class allocator;
	template <class _Ty, class _Ax> class vector;
}

// the engine's string functions
template <typename T>
unsigned int SlStrLen(const T* text)
{
	unsigned int length = 0;
	if (text != 0)
	{
		while (text[length] != 0)
		{
			++length;
		}
	}
	return length;
}

// count characters of src copied to dst, each converted to the destination character type
template <typename From, typename To>
void SlStrConvert(unsigned int count, To* dst, const From* src)
{
	for (unsigned int i = 0; i < count; ++i)
	{
		dst[i] = static_cast<To>(src[i]);
	}
}

template <typename T>
class SlStringT
{
public:
	union
	{
		T* m_pData;             // +0x0
		// the text's bytes: GetHash hashes bytes for every character type (the wide copy stops at
		// the first zero byte, on the console too), so both copies are one function
		const char* m_pBytes;
	};
	// a character array (a string temporary makes its function a /GS one:
	// an unsigned int[1] here gave ScoringMoveService::HandleMessage no cookie, char[4] gives it one); the
	// meaning of the bytes is unknown
	char m_unknown4[4];
	unsigned int m_uHash;       // +0x8 cached hash of the text (0 = not computed), cleared by IntAssign
	unsigned int m_uLength;     // +0xC
	unsigned int m_uCapacity;   // +0x10
	unsigned int m_bNotOwned;   // +0x14 the buffer is not freed
	// +0x18: two words nothing in the PC build writes (the constructors zero six words, the copies copy
	// the string only), yet every string is 0x20 bytes: locals and by-value arguments, members (the next
	// member 0x20 on), vector elements, the two m_NullString copies. Assumed: padding of the console layout.
	unsigned int m_uSpare[2];

	SlStringT() : m_pData(0), m_unknown4(), m_uHash(0), m_uLength(0), m_uCapacity(0), m_bNotOwned(0)
	{
	}

	SlStringT(const T* text) : m_pData(0), m_unknown4(), m_uHash(0), m_uLength(0), m_uCapacity(0), m_bNotOwned(0)
	{
		IntAssign(*this, text, IntGetLength(text));
	}

	// at most length characters of the text
	SlStringT(const T* text, unsigned int length) : m_pData(0), m_unknown4(), m_uHash(0), m_uLength(0), m_uCapacity(0), m_bNotOwned(0)
	{
		IntAssign(*this, text, length);
	}

	SlStringT(const SlStringT& other) : m_pData(0), m_unknown4(), m_uHash(0), m_uLength(0), m_uCapacity(0), m_bNotOwned(0)
	{
		IntAssign(*this, other.m_pData, other.m_uLength);
	}

	~SlStringT()
	{
		IntDeleteAll(*this);
	}

	SlStringT& operator=(const SlStringT& other)
	{
		if (this != &other)
		{
			IntAssign(*this, other.m_pData, other.m_uLength);
		}
		return *this;
	}

	SlStringT& operator=(const T* text)
	{
		IntAssign(*this, text, IntGetLength(text));
		return *this;
	}

	SlStringT& operator+=(const T* text)
	{
		IntConcat(*this, text, IntGetLength(text));
		return *this;
	}

	SlStringT& operator+=(const SlStringT& other)
	{
		IntConcat(*this, other.m_pData, other.m_uLength);
		return *this;
	}

	// one character appended (inlined as IntConcat(string, &c, 1), e.g. SeApp::ReadCommandLineArgs)
	void AppendChar(T c)
	{
		IntConcat(*this, &c, 1);
	}

	// empties the string and frees its buffer
	void Clear()
	{
		IntDeleteAll(*this);
	}

	// empties the string but keeps its buffer (inlined, e.g. SeParticleNodeRef::Set 0x00523800)
	void Empty()
	{
		if (m_uLength > 0)
		{
			m_pData[0] = 0;
			m_uLength = 0;
			m_uHash = 0;
		}
	}

	// no characters (inlined, e.g. ResourceManager::GetResource 0x006FE590)
	bool IsEmpty() const
	{
		return m_pData == 0 || m_pData[0] == 0;
	}

	unsigned int GetLength() const
	{
		return m_uLength;
	}

	// the characters, or the shared empty text when the string is empty (inlined
	// almost everywhere).
	const T* AsChar() const
	{
		return m_uLength == 0 ? reinterpret_cast<const T*>(g_pEmptyString) : m_pData;
	}

	bool operator==(const T* text) const;                      // 0x006030C0 (char): Compare(text, 0, 0x7FFFFFFF)
	bool Compare(const T* text, int start, int count) const;   // 0x00602F40 (char)
	void SetToLower();                                         // 0x00603120 (char)
	void SetToUpper();                                         // 0x006030E0 (char)
	unsigned int Replace(const T* find, const T* with);        // 0x00603CB0 (char)
	void SetChopAfterLast(T c, unsigned int keep);             // 0x006031E0 (char)
	void Sprintf(const T* format, ...);                        // 0x00604EC0 (char)
	// FNV-1 hash of the text, cached in a word (which IntAssign clears); the name is a guess.
	// Defined here: the original uses it at some sites (LightSetInfo::InitLightSetAnims, ForceLightSet,
	// SeResourceManager::RegisterResourceTypeHandler) and calls it at others
	unsigned int GetHash()                                     // 0x00603B40 (char)
	{
		if (m_uHash == 0 && m_pData != 0)
		{
			unsigned int hash = kFnvOffsetBasis;
			for (const char* c = m_pBytes; *c != 0; ++c)
			{
				hash = hash * kFnvPrime ^ static_cast<int>(*c);
			}
			m_uHash = hash;
			return hash;
		}
		return m_uHash;
	}
	// the rest of the console build interface that the PC build has out of line (see SlString.cpp)
	bool CompareCaseInsensitive(const T* text, int start, int count) const;   // 0x00602FD0 (char)
	bool CompareCaseInsensitive(const T* text) const;          // 0x006030A0 (char)
	const T* GetFilename() const;                              // 0x00603160 (char)
	const T* GetFileExt() const;                               // 0x00603190 (char)
	void SetChopExtension();                                   // 0x006031B0 (char)
	unsigned int Replace(T find, T with);                      // 0x00603220 (char)
	void Remove(T c);                                          // 0x00603260 (char)
	int FindFirst(T c) const;                                  // 0x006032B0 (char)
	int FindLast(T c) const;                                   // 0x006032E0 (char)
	int FindAfter(int position, T c) const;                    // 0x00603300 (char)
	int FindAfter(int position, const T* text) const;          // 0x006036E0 (char)
	int FindFirst(const T* text) const;                        // 0x00603FA0 (char)
	int FindFirst(const SlStringT& text) const;                // 0x00603FB0 (char)
	SlStringT SubString(unsigned int start, unsigned int count) const;   // 0x00603830 (char)
	bool operator==(const SlStringT& other) const;             // 0x00603B80 (char)
	void SetChopBeforeLast(T c, unsigned int keep);            // 0x00603BD0 (char)
	void SetSubString(const T* text, unsigned int start, unsigned int count);  // 0x00603FD0 (char)
	static int FindInStringNoCase(const T* string, const T* text, int position);  // 0x00603750 (char)
	// splits the text at the delimiter string into a std::vector of strings; the last argument
	// keeps empty tokens; returns the number of tokens
	unsigned int Tokenize(std::vector<SlStringT<char>, std::allocator<SlStringT<char> > >& tokens, const SlStringT& delimiter, int keepEmpty) const;  // 0x00605240 (char)

	static unsigned int IntGetLength(const T* text);                          // 0x006038C0 (char)
	static void IntAssign(SlStringT& string, const T* text, unsigned int length);  // 0x00603410 (char)
	static void IntConcat(SlStringT& string, const T* text, unsigned int length);  // 0x006034A0 (char)
	static void IntDeleteAll(SlStringT& string);                          // 0x00603330 (char)
	static void IntReserve(SlStringT& string, unsigned int size);          // 0x00603380 (char)
	// a signed decimal number at text, its sign included (inline: no PC copy, in line in IntSprintf)
	static int AtoI(const T* text)
	{
		bool negative = false;
		if (*text == '-')
		{
			negative = true;
			++text;
		}
		else if (*text == '+')
		{
			++text;
		}
		int value = 0;
		while (*text != 0 && *text >= '0' && *text <= '9')
		{
			value = value * 10 + (*text - '0');
			++text;
		}
		return negative ? -value : value;
	}
	// the formatter behind Sprintf: walks the format, handing each conversion to sprintf_s, and
	// returns the length it produces; it only writes (after emptying the string) when asked to
	static int IntSprintf(SlStringT& string, const T* format, char* args, bool write);  // 0x00604050 (char), 0x00604780 (wchar_t)

	// an empty string (defined in SlString.cpp)
	static SlStringT m_NullString;
};
