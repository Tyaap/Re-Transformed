#pragma once
// Types.h: include (Animator::Create takes it by value)
// Hand-written. The priority level of an Animator (Animator::Create: a level other than 0 creates each state with
// the definition's second flag set, m_unknown1, instead of m_unknown0). Known: the values; the driver's own model is
// created at 1, its alternative model and the vehicle at 0. Guessed: the names.
enum eAnimatorPriorityLevel
{
	eAnimatorPriorityLevel_Low = 0,
	eAnimatorPriorityLevel_High = 1
};
