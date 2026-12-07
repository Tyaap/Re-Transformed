#pragma once
// The records of a cTouchAreaList (PC layout; the original build names TouchAreaRect and
// cTouchMenuArea::AreaType only). Names other than TouchAreaRect are descriptive.
#include <math.h>

// what an area is hit-tested against: an object hash (the scene object whose bounds are used) or
// three floats of a shape (0x10 bytes, copied whole)
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffTransform.h"
#include "Libraries/Race/Source/Frontend/TouchMenuAreaType.h"

class TouchAreaRect
{
public:
	union
	{
		unsigned int m_objectHash;  // +0x0 the object whose bounds the area takes
		float m_left;               // +0x0 or its edges
	};
	float m_right;                  // +0x4
	float m_top;                    // +0x8
	float m_bottom;                 // +0xC
};

// a 2x3 transform with its rotation angle (0x2C bytes)
class TouchAreaTransform : public SiffTransform
{
public:
	TouchAreaTransform()
	{
		SetRotation(0.0f);
		m_matrix[0] = 1.0f;
		m_matrix[1] = 0.0f;
		m_matrix[2] = 0.0f;
		m_matrix[3] = 0.0f;
		m_matrix[4] = 1.0f;
		m_matrix[5] = 0.0f;
	}

	void SetRotation(float angle)
	{
		m_angle = angle;
		m_cos = cosf(angle);
		m_sin = sinf(angle);
	}

	// the diagonal back to 1 (the area constructors do this again after the transforms')
	void ResetScale()
	{
		m_matrix[0] = 1.0f;
		m_matrix[4] = 1.0f;
	}
};

// one touch / mouse area (0x74 bytes)
class TouchArea
{
public:
	// m_flags: the touch state in the low bits, the options at the top (Guessed: the names)
	enum
	{
		kFlag_Held = 0x1,
		kFlag_Hovered = 0x2,
		kFlag_WhileShown = 0x20000000,     // the area counts only while its object is shown
		kFlag_OwnEdges = 0x40000000,
		kFlag_Group = 0x80000000
	};

	TouchAreaRect m_rect;           // +0x0
	unsigned int m_kind;            // +0x10 cTouchMenuArea::AreaType
	unsigned int m_flags;           // +0x14 the top three bits are options (0x40000000, 0x20000000), the rest the touch state
	unsigned int m_id;              // +0x18
	TouchAreaTransform m_transformA; // +0x1C
	TouchAreaTransform m_transformB; // +0x48

	TouchArea();                                                    // 0x00747ED0
	TouchArea(unsigned int objectHash, unsigned int id, unsigned int kind, unsigned int flags);   // 0x00747D70
	TouchArea(const TouchAreaRect& rect, const TouchAreaTransform& transformA, const TouchAreaTransform& transformB, unsigned int id,
		unsigned int kind, unsigned int flags);               // 0x00747E10
	~TouchArea();                                                   // 0x0075B850 (folded, empty)
	// whether a screen point is on the area, and where across it (0..1 from the left / top edge)
	int IsPointInside(float x, float y, float* across, float* down);   // 0x00747AB0 (descriptive)

	enum
	{
		kOptionMask = TouchArea::kFlag_OwnEdges | TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group
	};
	void ResetState()
	{
		m_flags &= kOptionMask;
	}
};
