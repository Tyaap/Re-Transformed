#include "SlString.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlStringT.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <new>
#include <vector>

// The buffer.
// IntGetLength is SlStrLen
template <typename T>
unsigned int SlStringT<T>::IntGetLength(const T* text)
{
	return SlStrLen(text);
}

template <typename T>
void SlStringT<T>::IntReserve(SlStringT& string, unsigned int size)
{
	if (string.m_uCapacity < size)
	{
		string.m_uCapacity = size;
		T* const text = new T[size];
		if (string.m_pData != 0)
		{
			memcpy(text, string.m_pData, string.m_uLength * sizeof(T));
		}
		if (string.m_bNotOwned == 0 && string.m_pData != 0)
		{
			delete[] string.m_pData;
		}
		string.m_pData = text;
		string.m_bNotOwned = 0;
		text[string.m_uLength] = 0;
	}
}

template <typename T>
void SlStringT<T>::IntAssign(SlStringT& string, const T* text, unsigned int length)
{
	if (text != 0 && length != 0)
	{
		// not in the original: a part of the string itself is copied first (making room frees the buffer it is in)
		if (string.m_pData != 0 && text >= string.m_pData && text <= string.m_pData + string.m_uLength)
		{
			string.SetSubString(text, 0, length);
			return;
		}
		IntReserve(string, length + 1);
		string.m_uLength = length;
		memcpy(string.m_pData, text, length * sizeof(T));
		string.m_pData[string.m_uLength] = 0;
		string.m_uHash = 0;
		return;
	}
	if (string.m_bNotOwned == 0 && string.m_pData != 0)
	{
		delete[] string.m_pData;
	}
	string.m_pData = 0;
	string.m_uLength = 0;
	string.m_uCapacity = 0;
	string.m_uHash = 0;
}

template <typename T>
void SlStringT<T>::IntConcat(SlStringT& string, const T* text, unsigned int length)
{
	if (text != 0 && length != 0)
	{
		const unsigned int total = string.m_uLength + length;
		// not in the original: a part of the string itself is found again in the new buffer
		const bool own = string.m_pData != 0 && text >= string.m_pData && text <= string.m_pData + string.m_uLength;
		const size_t offset = own ? static_cast<size_t>(text - string.m_pData) : 0;
		IntReserve(string, total + 1);
		if (own)
		{
			text = string.m_pData + offset;
		}
		memcpy(string.m_pData + string.m_uLength, text, length * sizeof(T));
		string.m_uLength = total;
		string.m_pData[total] = 0;
		string.m_uHash = 0;
	}
}

template <typename T>
void SlStringT<T>::IntDeleteAll(SlStringT& string)
{
	if (string.m_bNotOwned == 0 && string.m_pData != 0)
	{
		delete[] string.m_pData;
	}
	string.m_pData = 0;
	string.m_uHash = 0;
	string.m_uLength = 0;
	string.m_uCapacity = 0;
}

// Comparisons: true when the text matches from "start" for "count" characters (all of it for a
// negative count); an empty text matches only an empty string.
template <typename T>
bool SlStringT<T>::Compare(const T* text, int start, int count) const
{
	if (start < 0)
	{
		start = 0;
	}
	else if (static_cast<int>(m_uLength) < start)
	{
		start = static_cast<int>(m_uLength);
	}
	if (count < 0)
	{
		count = 0x7FFFFFFF;
	}
	const T* s = m_pData + start;
	if (text == 0 || *text == 0)
	{
		return m_pData == 0 || *m_pData == 0;
	}
	if (m_pData == 0 || *m_pData == 0)
	{
		return false;
	}
	for (; *s != 0 && *text != 0 && 0 < count; --count)
	{
		if (static_cast<int>(*s) - static_cast<int>(*text) != 0)
		{
			return false;
		}
		++s;
		++text;
	}
	if (*s == *text && *s == 0)
	{
		return true;
	}
	return count < 1;
}

template <typename T>
bool SlStringT<T>::CompareCaseInsensitive(const T* text, int start, int count) const
{
	if (start < 0)
	{
		start = 0;
	}
	else if (start > static_cast<int>(m_uLength))
	{
		start = static_cast<int>(m_uLength);
	}
	if (count < 0)
	{
		count = 0x7FFFFFFF;
	}
	const T* s = m_pData + start;
	if (text == 0 || *text == 0)
	{
		return m_pData == 0 || *m_pData == 0;
	}
	if (m_pData == 0 || *m_pData == 0)
	{
		return false;
	}
	for (; *s != 0 && *text != 0 && count > 0; --count)
	{
		if (static_cast<T>(tolower(static_cast<unsigned char>(*s))) - static_cast<T>(tolower(static_cast<unsigned char>(*text))) != 0)
		{
			return false;
		}
		++s;
		++text;
	}
	if (*s == *text && *s == 0)
	{
		return true;
	}
	return count <= 0;
}

template <typename T>
bool SlStringT<T>::CompareCaseInsensitive(const T* text) const
{
	return CompareCaseInsensitive(text, 0, 0x7FFFFFFF);
}

template <typename T>
bool SlStringT<T>::operator==(const T* text) const
{
	return Compare(text, 0, 0x7FFFFFFF);
}

template <typename T>
bool SlStringT<T>::operator==(const SlStringT& other) const
{
	const unsigned int otherHash = const_cast<SlStringT&>(other).GetHash();
	if (otherHash == const_cast<SlStringT*>(this)->GetHash())
	{
		return Compare(other.m_pData, 0, 0x7FFFFFFF);
	}
	return false;
}

// Case and characters.
template <typename T>
void SlStringT<T>::SetToUpper()
{
	for (unsigned int i = 0; i < m_uLength; ++i)
	{
		m_pData[i] = static_cast<T>(toupper(static_cast<unsigned char>(m_pData[i])));
	}
	m_uHash = 0;
}

template <typename T>
void SlStringT<T>::SetToLower()
{
	for (unsigned int i = 0; i < m_uLength; ++i)
	{
		m_pData[i] = static_cast<T>(tolower(static_cast<unsigned char>(m_pData[i])));
	}
	m_uHash = 0;
}

template <typename T>
unsigned int SlStringT<T>::Replace(T find, T with)
{
	unsigned int replaced = 0;
	for (unsigned int i = 0; i < m_uLength; ++i)
	{
		if (m_pData[i] == find)
		{
			m_pData[i] = with;
			++replaced;
		}
	}
	if (replaced != 0)
	{
		m_uHash = 0;
	}
	return replaced;
}

template <typename T>
void SlStringT<T>::Remove(T c)
{
	unsigned int to = 0;
	for (unsigned int from = 0; from < m_uLength; ++from)
	{
		m_pData[to] = m_pData[from];
		if (m_pData[from] != c)
		{
			++to;
		}
	}
	if (m_uLength != to)
	{
		m_pData[to] = 0;
		m_uHash = 0;
		m_uLength = to;
	}
}

// File names.
template <typename T>
const T* SlStringT<T>::GetFilename() const
{
	if (m_uLength != 0)
	{
		for (const T* c = m_pData + m_uLength - 1; c >= m_pData; --c)
		{
			if (*c == '\\' || *c == '/')
			{
				return c + 1;
			}
		}
	}
	return m_pData;
}

template <typename T>
const T* SlStringT<T>::GetFileExt() const
{
	for (unsigned int i = m_uLength; i != 0; --i)
	{
		if (m_pData[i - 1] == '.')
		{
			return m_pData + i;
		}
	}
	return 0;
}

template <typename T>
void SlStringT<T>::SetChopExtension()
{
	unsigned int i = m_uLength;
	if (i == 0)
	{
		return;
	}
	while (m_pData[i - 1] != '.')
	{
		if (--i == 0)
		{
			return;
		}
	}
	m_pData[i - 1] = 0;
	m_uLength = i - 1;
	m_uHash = 0;
}

template <typename T>
void SlStringT<T>::SetChopAfterLast(T c, unsigned int keep)
{
	unsigned int i = m_uLength;
	if (i == 0)
	{
		return;
	}
	while (m_pData[i - 1] != c)
	{
		if (--i == 0)
		{
			return;
		}
	}
	if (keep == 0)
	{
		++i;
	}
	m_pData[i - 1] = 0;
	m_uLength = i - 1;
	m_uHash = 0;
}

template <typename T>
void SlStringT<T>::SetChopBeforeLast(T c, unsigned int keep)
{
	int i;
	for (i = static_cast<int>(m_uLength) - 1; i >= 0; --i)
	{
		if (m_pData[i] == c)
		{
			break;
		}
	}
	if (i == -1)
	{
		return;
	}
	if (keep != 0)
	{
		++i;
	}
	SlStringT rest = SubString(static_cast<unsigned int>(i), m_uLength - i);
	if (this != &rest)
	{
		IntAssign(*this, rest.m_pData, rest.m_uLength);
	}
}

// Searching: indices, -1 when not found.
template <typename T>
int SlStringT<T>::FindFirst(T c) const
{
	for (unsigned int i = 0; i < m_uLength; ++i)
	{
		if (m_pData[i] == c)
		{
			return static_cast<int>(i);
		}
	}
	return -1;
}

template <typename T>
int SlStringT<T>::FindLast(T c) const
{
	for (int i = static_cast<int>(m_uLength) - 1; i >= 0; --i)
	{
		if (m_pData[i] == c)
		{
			return i;
		}
	}
	return -1;
}

template <typename T>
int SlStringT<T>::FindAfter(int position, T c) const
{
	for (int i = position + 1; i < static_cast<int>(m_uLength); ++i)
	{
		if (m_pData[i] == c)
		{
			return i;
		}
	}
	return -1;
}

template <typename T>
int SlStringT<T>::FindAfter(int position, const T* text) const
{
	const unsigned int length = IntGetLength(text);
	if (length != 0 && length <= m_uLength)
	{
		const unsigned int end = m_uLength - length + 1;
		for (unsigned int i = position + 1; i < end; ++i)
		{
			const T* const c = m_pData + i;
			if (*c == *text)
			{
				unsigned int matched = 1;
				while (matched < length && c[matched] == text[matched])
				{
					++matched;
				}
				if (matched >= length)
				{
					return static_cast<int>(i);
				}
			}
		}
	}
	return -1;
}

template <typename T>
int SlStringT<T>::FindFirst(const T* text) const
{
	return FindAfter(-1, text);
}

template <typename T>
int SlStringT<T>::FindFirst(const SlStringT& text) const
{
	return FindAfter(-1, text.m_pData);
}

template <typename T>
int SlStringT<T>::FindInStringNoCase(const T* string, const T* text, int position)
{
	unsigned int stringLength = IntGetLength(string);
	const unsigned int length = IntGetLength(text);
	if (length != 0 && length <= stringLength)
	{
		const unsigned int end = stringLength - length + 1;
		for (unsigned int i = position + 1; i < end; ++i)
		{
			const T* const c = string + i;
			if (static_cast<char>(tolower(static_cast<unsigned char>(*c))) == static_cast<char>(tolower(static_cast<unsigned char>(*text))))
			{
				unsigned int matched;
				for (matched = 1; matched < length; ++matched)
				{
					if (static_cast<char>(tolower(static_cast<unsigned char>(c[matched]))) != static_cast<char>(tolower(static_cast<unsigned char>(text[matched]))))
					{
						break;
					}
				}
				if (matched == length)
				{
					return static_cast<int>(i);
				}
			}
		}
	}
	return -1;
}

template <typename T>
SlStringT<T> SlStringT<T>::SubString(unsigned int start, unsigned int count) const
{
	SlStringT result;
	if (count != 0 && start <= m_uLength)
	{
		unsigned int end = start + count;
		if (start + count >= m_uLength)
		{
			end = m_uLength;
		}
		IntAssign(result, m_pData + start, end - start);
	}
	return result;
}

template <typename T>
void SlStringT<T>::SetSubString(const T* text, unsigned int start, unsigned int count)
{
	const unsigned int length = IntGetLength(text);
	unsigned int end = count + start;
	if (length <= count + start)
	{
		end = length;
	}
	// not in the original: the part is copied before the old buffer goes, which it may be in
	T* part = 0;
	const unsigned int partLength = start < end ? end - start : 0;
	if (partLength != 0)
	{
		part = new T[partLength + 1];
		memcpy(part, text + start, partLength * sizeof(T));
		part[partLength] = 0;
	}
	if (m_bNotOwned == 0 && m_pData != 0)
	{
		delete[] m_pData;
	}
	m_pData = part;
	m_uHash = 0;
	m_uLength = partLength;
	m_uCapacity = part != 0 ? partLength + 1 : 0;
	if (part != 0)
	{
		m_bNotOwned = 0;
	}
}

// Every occurrence of "find" is replaced by "with" (the string is rebuilt as head + with + tail
// for each one); returns the number of replacements.
template <typename T>
unsigned int SlStringT<T>::Replace(const T* find, const T* with)
{
	unsigned int replaced = 0;
	const unsigned int findLength = IntGetLength(find);
	const unsigned int withLength = IntGetLength(with);
	if (m_uLength == 0)
	{
		return 0;
	}
	unsigned int i = 0;
	do
	{
		const T* const c = m_pData + i;
		if (*c == *find)
		{
			unsigned int matched = 0;
			while (matched < findLength && c[matched] == find[matched])
			{
				++matched;
			}
			if (matched == findLength)
			{
				SlStringT result;
				if (i != 0)
				{
					SlStringT head = SubString(0, i);
					if (&result != &head)
					{
						IntAssign(result, head.m_pData, head.m_uLength);
					}
				}
				IntConcat(result, with, IntGetLength(with));
				{
					SlStringT tail = SubString(findLength + i, m_uLength - i);
					IntConcat(result, tail.m_pData, tail.m_uLength);
				}
				if (this != &result)
				{
					IntAssign(*this, result.m_pData, result.m_uLength);
				}
				++replaced;
				i = i - 1 + withLength;
			}
		}
		++i;
	} while (i < m_uLength);
	if (replaced != 0)
	{
		m_uHash = 0;
	}
	return replaced;
}

// Conversions between the narrow and the wide string (characters are copied one by one,
// truncated or widened).
void SlString16toSlString(const wchar_t* text, SlStringT<char>& out)
{
	const unsigned int length = SlStringT<wchar_t>::IntGetLength(text);
	if (out.m_uLength > 0)
	{
		out.m_pData[0] = 0;
		out.m_uLength = 0;
		out.m_uHash = 0;
	}
	SlStringT<char>::IntReserve(out, length + 1);
	for (unsigned int i = 0; i < length; ++i)
	{
		const char c = static_cast<char>(text[i]);
		const unsigned int next = out.m_uLength + 1;
		SlStringT<char>::IntReserve(out, next + 1);
		out.m_pData[out.m_uLength] = c;
		out.m_uLength = next;
		out.m_pData[next] = 0;
		out.m_uHash = 0;
	}
}

void SlStringtoSlString16(const char* text, SlStringT<wchar_t>& out)
{
	const unsigned int length = SlStringT<char>::IntGetLength(text);
	if (out.m_uLength > 0)
	{
		out.m_pData[0] = 0;
		out.m_uLength = 0;
		out.m_uHash = 0;
	}
	SlStringT<wchar_t>::IntReserve(out, length + 1);
	for (unsigned int i = 0; i < length; ++i)
	{
		const char c = text[i];
		const unsigned int next = out.m_uLength + 1;
		SlStringT<wchar_t>::IntReserve(out, next + 1);
		out.m_pData[out.m_uLength] = static_cast<wchar_t>(c);
		out.m_uLength = next;
		out.m_pData[next] = 0;
		out.m_uHash = 0;
	}
}

// an empty string passes the wide empty literal
void SlString16toSlString(const SlStringT<wchar_t>& text, SlStringT<char>& out)
{
	SlString16toSlString(text.m_uLength != 0 ? text.m_pData : g_pEmptyString16, out);
}

void SlStringtoSlString16(const SlStringT<char>& text, SlStringT<wchar_t>& out)
{
	SlStringtoSlString16(text.AsChar(), out);
}

// the format is walked a character at a time. A conversion takes the flags (# and 0
// are kept, - + and space skipped, * reads the width from the arguments, never below 0), a width
// (when * gave none), a precision after '.' (* or digits; -1 when absent) and one of the length
// letters F L N h l (ignored). Numbers (d i o u x X) and floats (e f g G, precision 6 by default)
// are printed with sprintf_s through a format built from the kept flags ("%#0*.*f" and so on)
// into a 0x80 character buffer, converted (SlStrConvert) for the wide string. Strings
// (s S) are appended as they are, characters (c C) as one character, and n and p only consume
// their argument. The count returned is the length of everything written, except that a string
// counts as at least two characters and a wide character as two. Sprintf measures with a dry
// run, reserves, then writes.
template <typename T>
int SlStringT<T>::IntSprintf(SlStringT& string, const T* format, char* args, bool write)
{
	if (write && string.m_uLength != 0)
	{
		string.m_pData[0] = 0;
		string.m_uLength = 0;
		string.m_uHash = 0;
	}
	int count = 0;
	if (*format == 0)
	{
		return count;
	}
	do
	{
		T c = *format;
		if (c == '%' && (c = *++format) != '%')
		{
			int width = 0;
			int precision = -1;
			bool zero = false;
			bool hash = false;
			while (c != 0)
			{
				if (c == '#')
				{
					hash = true;
				}
				else if (c == '*')
				{
					width = va_arg(args, int);
					if (width < 0)
					{
						width = 0;
					}
				}
				else if (c == '0')
				{
					zero = true;
				}
				else if (c != '-' && c != '+' && c != ' ')
				{
					break;
				}
				c = *++format;
			}
			if (width == 0)
			{
				width = AtoI(format);
				while (*format != 0 && *format >= '0' && *format <= '9')
				{
					++format;
				}
			}
			if (*format == '.')
			{
				if (format[1] == '*')
				{
					precision = va_arg(args, int);
					if (precision < 0)
					{
						precision = 0;
					}
					format += 2;
				}
				else
				{
					precision = AtoI(format + 1);
					++format;
					while (*format != 0 && *format >= '0' && *format <= '9')
					{
						++format;
					}
				}
			}
			switch (*format)
			{
			case 'F':
			case 'L':
			case 'N':
			case 'h':
			case 'l':
				++format;
				break;
			}
			const char* const zeroFlag = zero ? "0" : "";
			const char* const hashFlag = hash ? "#" : "";
			char conversion[32];
			char printed[128];
			switch (*format)
			{
			case 'C':
			case 'c':
			{
				const T character = static_cast<T>(va_arg(args, int));
				if (write)
				{
					IntConcat(string, &character, 1);
				}
				count += static_cast<int>(sizeof(T));
				break;
			}
			case 'G':
			case 'e':
			case 'f':
			case 'g':
			{
				if (precision < 0)
				{
					precision = 6;
				}
				const double value = va_arg(args, double);
				sprintf_s(conversion, sizeof(conversion), "%%%s%s*.*%c", hashFlag, zeroFlag, static_cast<int>(*format));
				sprintf_s(printed, sizeof(printed), conversion, width, precision, value);
				const unsigned int length = SlStrLen(printed);
				if (write)
				{
					T text[128];
					SlStrConvert(128, text, printed);
					IntConcat(string, text, IntGetLength(text));
				}
				count += static_cast<int>(length);
				break;
			}
			case 'S':
			case 's':
			{
				const T* const text = va_arg(args, const T*);
				unsigned int length = IntGetLength(text);
				if (write)
				{
					IntConcat(string, text, length);
				}
				if (length < 2)
				{
					length = 2;
				}
				count += static_cast<int>(length);
				break;
			}
			case 'X':
			case 'd':
			case 'i':
			case 'o':
			case 'u':
			case 'x':
			{
				const unsigned int value = va_arg(args, unsigned int);
				if (precision < 0)
				{
					sprintf_s(conversion, sizeof(conversion), "%%%s%s*%c", hashFlag, zeroFlag, static_cast<int>(*format));
					sprintf_s(printed, sizeof(printed), conversion, width, value);
				}
				else
				{
					sprintf_s(conversion, sizeof(conversion), "%%%s%s*.*%c", hashFlag, zeroFlag, static_cast<int>(*format));
					sprintf_s(printed, sizeof(printed), conversion, width, precision, value);
				}
				const unsigned int length = SlStrLen(printed);
				if (write)
				{
					T text[128];
					SlStrConvert(128, text, printed);
					IntConcat(string, text, IntGetLength(text));
				}
				count += static_cast<int>(length);
				break;
			}
			case 'n':
			case 'p':
				va_arg(args, void*);
				break;
			}
		}
		else
		{
			if (write)
			{
				IntConcat(string, &c, 1);
			}
			++count;
		}
		if (*format == 0)  // not in the original: a format that ends in the middle of a conversion was read past its end
		{
			break;
		}
		++format;
	} while (*format != 0);
	return count;
}

template <typename T>
void SlStringT<T>::Sprintf(const T* format, ...)
{
	va_list args;
	va_start(args, format);
	const int length = IntSprintf(*this, format, args, false);
	IntReserve(*this, static_cast<unsigned int>(length) + 1);
	IntSprintf(*this, format, args, true);
	va_end(args);
}

template unsigned int SlStringT<char>::IntGetLength(const char*);
template void SlStringT<char>::IntReserve(SlStringT<char>&, unsigned int);
template void SlStringT<char>::IntAssign(SlStringT<char>&, const char*, unsigned int);
template void SlStringT<char>::IntConcat(SlStringT<char>&, const char*, unsigned int);
template void SlStringT<char>::IntDeleteAll(SlStringT<char>&);
template unsigned int SlStringT<char>::GetHash();
template bool SlStringT<char>::Compare(const char*, int, int) const;
template bool SlStringT<char>::CompareCaseInsensitive(const char*, int, int) const;
template bool SlStringT<char>::CompareCaseInsensitive(const char*) const;
template bool SlStringT<char>::operator==(const char*) const;
template bool SlStringT<char>::operator==(const SlStringT<char>&) const;
template void SlStringT<char>::SetToUpper();
template void SlStringT<char>::SetToLower();
template unsigned int SlStringT<char>::Replace(char, char);
template void SlStringT<char>::Remove(char);
template const char* SlStringT<char>::GetFilename() const;
template const char* SlStringT<char>::GetFileExt() const;
template void SlStringT<char>::SetChopExtension();
template void SlStringT<char>::SetChopAfterLast(char, unsigned int);
template void SlStringT<char>::SetChopBeforeLast(char, unsigned int);
template int SlStringT<char>::FindFirst(char) const;
template int SlStringT<char>::FindLast(char) const;
template int SlStringT<char>::FindAfter(int, char) const;
template int SlStringT<char>::FindAfter(int, const char*) const;
template int SlStringT<char>::FindFirst(const char*) const;
template int SlStringT<char>::FindFirst(const SlStringT<char>&) const;
template int SlStringT<char>::FindInStringNoCase(const char*, const char*, int);
template SlStringT<char> SlStringT<char>::SubString(unsigned int, unsigned int) const;
template void SlStringT<char>::SetSubString(const char*, unsigned int, unsigned int);
template unsigned int SlStringT<char>::Replace(const char*, const char*);
template unsigned int SlStringT<wchar_t>::IntGetLength(const wchar_t*);
template void SlStringT<wchar_t>::IntReserve(SlStringT<wchar_t>&, unsigned int);
template void SlStringT<wchar_t>::IntAssign(SlStringT<wchar_t>&, const wchar_t*, unsigned int);
template bool SlStringT<wchar_t>::Compare(const wchar_t*, int, int) const;
template bool SlStringT<wchar_t>::operator==(const SlStringT<wchar_t>&) const;
template SlStringT<wchar_t>::SlStringT(const wchar_t*);
template SlStringT<char>::SlStringT(const SlStringT<char>&);
template SlStringT<char>::SlStringT(const char*);
template SlStringT<char>::~SlStringT();
template int SlStringT<char>::IntSprintf(SlStringT<char>&, const char*, char*, bool);
template void SlStringT<char>::Sprintf(const char*, ...);
template void SlStringT<wchar_t>::Sprintf(const wchar_t*, ...);
template int SlStringT<wchar_t>::IntSprintf(SlStringT<wchar_t>&, const wchar_t*, char*, bool);

// The std::vector<SlStringT<char> > helpers Tokenize uses (the MSVC 2010 library's, instantiated
// here): the copy of a range of strings onto another (assigned one by one; the end of the copy
// returned).
SlStringT<char>* SlStringVector::Copy(const SlStringT<char>* first, const SlStringT<char>* last, SlStringT<char>* dest)
{
	for (; first != last; ++first, ++dest)
	{
		*dest = *first;
	}
	return dest;
}

// The list starts over. No text or no delimiter: the whole text is the one token.
template <>
unsigned int SlStringT<char>::Tokenize(std::vector<SlStringT<char>, std::allocator<SlStringT<char> > >& tokens, const SlStringT& delimiter, int keepEmpty) const
{
	tokens.clear();
	if (m_pData == 0 || delimiter.m_pData == 0 || *delimiter.m_pData == 0 || m_uLength == 0)
	{
		tokens.push_back(SlStringT(m_pData));
		return tokens.size();
	}
	const unsigned int delimiterLength = delimiter.GetLength();
	int start = 0;
	for (int found = FindAfter(-1, delimiter.AsChar()); found != -1; found = FindAfter(found, delimiter.AsChar()))
	{
		if (found - start == 0)
		{
			if (keepEmpty != 0)
			{
				tokens.push_back(SlStringT());
			}
		}
		else
		{
			tokens.push_back(SubString(start, found - start));
		}
		start = found + delimiterLength;
	}
	if (m_uLength - start == 0)
	{
		if (keepEmpty != 0)
		{
			tokens.push_back(SlStringT());
		}
	}
	else
	{
		tokens.push_back(SubString(start, m_uLength - start));
	}
	return tokens.size();
}

// the null string of each character type
template <typename T>
SlStringT<T> SlStringT<T>::m_NullString;
template SlStringT<char> SlStringT<char>::m_NullString;  // 0x00BC58CC
template SlStringT<wchar_t> SlStringT<wchar_t>::m_NullString;  // 0x00BC58EC
