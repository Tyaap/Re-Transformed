#pragma once
// Hand-written. A control scheme's mapping of one control function to an input
// (Libraries/Race/Source/ControlScheme.cpp): the input itself, or one of three touch controls that
// stand in for it, by the mapping's kind. The generated header of ControlMappingTable includes
// this one (docs/Overrides.csv: hand).
// Layout from the table constructor (each entry's inline constructor) and the readers
// of the parts: the input (by kind), the button, the
// slider and the dial. The parts' shape 1 is a model on the track (an index into
// the table, 0x18 bytes per model), shape 2 a rectangle on the touch pad; the
// effects are handles the readers start and stop. Guessed: every name. Not verified against the
// running game.

#include "eControlType.h"

class SlTouchPad;
class SlSingleTouchTracker;

// kind 3: pressed while a touch is inside the area
// What a touch control is hit-tested against. Known: the values (ControlScheme); Guessed: the names.
enum eTouchShape
{
	eTouchShape_None = 0,   // never pressed
	eTouchShape_Model = 1,  // a HUD model (m_model, g_HUDObjectNames)
	eTouchShape_Rect = 2    // the rectangle m_left .. m_bottom
};

class ControlTouchButton
{
public:
	ControlTouchButton()
	{
		m_pad = 0;
		m_idleEffect = 0;
		m_pressEffect = 0;
		m_minTouchState = 0;
		m_shape = eTouchShape_None;
	}
	// a button on a model
	ControlTouchButton(int model, int idleEffect, int pressEffect)
	{
		m_pad = 0;
		m_model = model;
		m_idleEffect = idleEffect;
		m_pressEffect = pressEffect;
		m_minTouchState = 0;
		m_shape = eTouchShape_Model;
	}

	unsigned int m_pad;                 // +0x00 the gamepad's touch pad
	union
	{
		float m_left;                   // +0x04 eTouchShape_Rect
		int m_model;                    // +0x04 eTouchShape_Model
	};
	float m_top;                        // +0x08
	float m_right;                      // +0x0C
	float m_bottom;                     // +0x10
	int m_idleEffect;                   // +0x14 stopped when nothing presses the button
	int m_pressEffect;                  // +0x18 started when a touch does
	unsigned char m_minTouchState;      // +0x1C a touch counts from this state on (SlTouch +0x18)
	unsigned char m_pad1D[3];
	::eTouchShape m_shape;              // +0x20
};

// kind 4: a touch dragged across the range rectangle, started inside the start rectangle; the
// value runs from m_minValue to m_maxValue across the range
class ControlTouchSlider
{
public:
	ControlTouchSlider()
	{
		m_pad = 0;
		m_minValue = -1.0f;
		m_maxValue = 1.0f;
		m_idleEffect = 0;
		m_pressEffect = 0;
		m_axis = 0;
		m_shape = eTouchShape_None;
	}
	// a slider over a model, begun on another
	ControlTouchSlider(int model, int startModel, int idleEffect, int pressEffect, int axis)
	{
		m_pad = 0;
		m_model = model;
		m_startModel = startModel;
		m_minValue = -1.0f;
		m_maxValue = 1.0f;
		m_idleEffect = idleEffect;
		m_pressEffect = pressEffect;
		m_axis = axis;
		m_shape = eTouchShape_Model;
	}

	unsigned int m_pad;                 // +0x00
	union
	{
		float m_left;                   // +0x04 eTouchShape_Rect: the range
		int m_model;                    // +0x04 eTouchShape_Model
	};
	float m_top;                        // +0x08
	float m_right;                      // +0x0C
	float m_bottom;                     // +0x10
	union
	{
		float m_startLeft;              // +0x14 eTouchShape_Rect: where the touch must begin
		int m_startModel;               // +0x14 eTouchShape_Model: the model it must begin on
	};
	float m_startTop;                   // +0x18
	float m_startRight;                 // +0x1C
	float m_startBottom;                // +0x20
	float m_minValue;                   // +0x24
	float m_maxValue;                   // +0x28
	int m_idleEffect;                   // +0x2C
	int m_pressEffect;                  // +0x30
	int m_axis;                         // +0x34 2 vertical, else horizontal
	::eTouchShape m_shape;              // +0x38
};

// kind 5: a touch turning a model on the track
class ControlTouchDial
{
public:
	ControlTouchDial()
	{
		m_pad = 0;
		m_idleEffect = 0;
		m_pressEffect = 0;
	}
	ControlTouchDial(int model, int idleEffect, int pressEffect, float angle, float angleRange, float minDistance)
	{
		m_pad = 0;
		m_model = model;
		m_idleEffect = idleEffect;
		m_pressEffect = pressEffect;
		m_angle = angle;
		m_angleRange = angleRange;
		m_minDistance = minDistance;
	}

	unsigned int m_pad;                 // +0x00
	int m_model;                        // +0x04
	int m_idleEffect;                   // +0x08
	int m_pressEffect;                  // +0x0C
	float m_angle;                      // +0x10 the direction of the drag that counts
	float m_angleRange;                 // +0x14 and how far off it may be
	float m_minDistance;                // +0x18 how far the touch must be dragged
};

class ControlMapping
{
public:
	ControlMapping()
	{
		m_input = -1;
		m_kind = ::eControlType_Button;
		m_inverted = 0;
		m_allowNegative = 0;
		m_clamped = 1;
	}
	// the scheme list's reset: the input 0
	explicit ControlMapping(int input)
	{
		m_input = input;
		m_kind = ::eControlType_Button;
		m_inverted = 0;
		m_allowNegative = 0;
		m_clamped = 1;
	}

	// a template line's mapping (Libraries/Race/Source/ControlScheme.cpp): the input, its kind and direction
	ControlMapping(int input, ::eControlType kind, int inverted)
	{
		m_input = input;
		m_kind = kind;
		m_inverted = inverted;
		m_allowNegative = 0;
		m_clamped = 1;
	}

	// a touch control of the gamepad's screen (kinds 3 to 5; a slider can run either way)
	explicit ControlMapping(const ControlTouchButton& button)
	{
		m_input = 0;
		m_button = button;
		m_kind = ::eControlType_TouchButton;
		m_inverted = 0;
		m_allowNegative = 0;
		m_clamped = 1;
	}

	ControlMapping(const ControlTouchSlider& slider, int inverted)
	{
		m_input = 0;
		m_slider = slider;
		m_kind = ::eControlType_TouchSlider;
		m_inverted = inverted;
		m_allowNegative = 0;
		m_clamped = 1;
	}

	explicit ControlMapping(const ControlTouchDial& dial)
	{
		m_input = 0;
		m_dial = dial;
		m_kind = ::eControlType_TouchDial;
		m_inverted = 0;
		m_allowNegative = 0;
		m_clamped = 1;
	}
	int m_input;                       // +0x00 -1 for none; kind 2: pad, touch, axis bytes
	ControlTouchSlider m_slider;        // +0x04
	ControlTouchButton m_button;        // +0x40
	ControlTouchDial m_dial;            // +0x64
	::eControlType m_kind;              // +0x80
	int m_inverted;                     // +0x84
	int m_allowNegative;                // +0x88
	int m_clamped;                      // +0x8C to [0 or -1, 1]
};

// one mapping per control function
class ControlMappingTable
{
public:
	enum { kFunctionCount = 0x37 };
	ControlMappingTable();                                                  // 0x0075B3F0

	ControlMapping m_entries[kFunctionCount];
};

// one line of a mapping template: the function it sets (kFunctionCount ends the list) and what it sets
// it to, by the two styles of the default controls
struct ControlMappingTemplate
{
	int m_function;                     // +0x00
	ControlMapping m_mappings[2];       // +0x04
};
