#pragma once
// The kind of a touch menu area (cTouchMenuArea::AreaType; TouchArea::m_kind, the third argument
// of cTouchAreaList::AddArea / AddAreas). Guessed: the names.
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
