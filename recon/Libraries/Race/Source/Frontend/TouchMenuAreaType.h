#pragma once
// Types.h: include (cTouchAreaList::AddAreas takes it by value)
// Hand-written. The kind of a touch menu area (cTouchMenuArea::AreaType; TouchArea::m_kind, the third argument
// of cTouchAreaList::AddArea / AddAreas). Known: the values (the TouchArea default constructor stores 0; the
// touch handling of cTouchMenuHelper.cpp tests 2 for a slider and 3 for a button; every plain area is 1).
// Guessed: the names.
namespace cTouchMenuArea
{
	enum AreaType
	{
		AreaType_None = 0,
		AreaType_Touch = 1,
		AreaType_Slider = 2,
		AreaType_Button = 3
	};
}
