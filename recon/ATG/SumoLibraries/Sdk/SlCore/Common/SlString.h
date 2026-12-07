#pragma once
#include "SlCore/Common/SlStringT.h"

// SlString.cpp: its free functions
void SlString16toSlString(const wchar_t* text, SlStringT<char>& out);  // 0x006039C0
void SlString16toSlString(const SlStringT<wchar_t>& text, SlStringT<char>& out);  // 0x00603AE0
void SlStringtoSlString16(const SlStringT<char>& text, SlStringT<wchar_t>& out);  // 0x00603B10

class SlStringVector
{
public:
    static SlStringT<char>* Copy(const SlStringT<char>*, const SlStringT<char>*, SlStringT<char>*);  // 0x00603980
};
