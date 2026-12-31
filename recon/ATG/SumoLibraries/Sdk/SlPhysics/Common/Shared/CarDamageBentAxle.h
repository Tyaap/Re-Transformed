#pragma once
// One wheel's damage state in CarDamage (four of them, 0xC bytes each): the axle's toe and
// camber to put back, and whether the wheel's axle is to be restored (CarDamage::SetBreakWheelAxle
// stores them; CarDamage::Reset puts them back).

struct CarDamageBentAxle
{
	float m_toe; // +0x0
	float m_camber; // +0x4
	unsigned int m_restoreAxle; // +0x8
};
