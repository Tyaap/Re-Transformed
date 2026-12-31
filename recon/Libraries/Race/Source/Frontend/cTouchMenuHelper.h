#pragma once
#include "MouseCursorRecord.h"

class ITouchMenu;
class SlSingleTouchTracker;
class SlTouchPad;
class TouchArea;
class cTouchAreaList;

class cTouchMenuHelper
{
public:
	// m_groupFlags. Guessed: the names.
	enum
	{
		kGroup_BackShown = 1,
		kGroup_LeftShown = 2,
		kGroup_RightShown = 4,
		kGroup_BackAvailable = 8,
		kGroup_LeftAvailable = 0x10,
		kGroup_RightAvailable = 0x20
	};

	cTouchMenuHelper();  // 0x00746180
	~cTouchMenuHelper();  // 0x007461A0
	void PlayGroupHilightOn(unsigned int area);  // 0x00746200
	void PlayGroupHilightOff(unsigned int area);  // 0x007462C0
	void Start();  // 0x00746380
	void Stop(bool powerDown);  // 0x00746440
	void SetDefaultPadAndTracker();  // 0x00746470
	int UpdateArea(TouchArea* area, unsigned int touch, float x, float y);  // 0x007464E0
	void Update(bool force);  // 0x00746B00

	static SlSingleTouchTracker s_DefaultTouchTracker;  // 0x00BDFF98

	unsigned int m_groupFlags; // +0x0
	SlSingleTouchTracker* m_pTracker; // +0x4
	ITouchMenu* m_pListener; // +0x8
	SlTouchPad* m_pPad; // +0xC
	cTouchAreaList* m_pAreas; // +0x10
};

namespace HUD { class DisplayListNode; }

class cMouseCursor
{
public:
	// the cursor ids (AddCursor: the CURSOR\POINTER and CURSOR\HAND scene objects; none: no request this
	// frame) and SetCursor's priorities (the lowest number this frame wins). Guessed: the names.
	enum
	{
		kCursor_Pointer = 0,
		kCursor_Hand = 1,
		kCursor_None = 2
	};
	enum
	{
		kPriority_Hover = 0,
		kPriority_Default = 2,
		kPriority_None = 3
	};

	cMouseCursor();  // 0x00747010
	void AddCursor(unsigned int id, unsigned int object, unsigned int count, ...);  // 0x00746D90
	const MouseCursorRecord& GetCurrentCursor() const
	{
		unsigned int index = m_current;
		if (index >= 4)
		{
			index = 0;
		}
		return m_cursors[index];
	}  // guessed name (PC only class): the cursor shown, the first when out of range.
	void DestroyCursorScene();  // 0x00746CD0
	void Hide();  // 0x00746D30
	void SetCursor(unsigned int cursor, int priority);  // 0x00746D60
	~cMouseCursor();  // 0x00746D80
	void SetPosition(float x, float y, int reveal);  // 0x00746E80
	void PlayCursorAnim(int anim);  // 0x00746FA0
	void Show();  // 0x00747080
	void Update();  // 0x007470D0
	void CreateCursorScene();  // 0x00747170

	unsigned int m_current; // +0x0
	int m_created; // +0x4
	int m_shown; // +0x8
	int m_showPending; // +0xC
	float m_x; // +0x10
	float m_y; // +0x14
	MouseCursorRecord m_cursors[4]; // +0x18
	unsigned int m_cursorCount; // +0xC8
	HUD::DisplayListNode* m_pDisplayList; // +0xCC
	int m_requestPriority; // +0xD0
	unsigned int m_request; // +0xD4
};
