#pragma once

struct TransformCommand
{
	int m_flags;
	unsigned int m_vehicleType;
	unsigned int m_param;
	float m_delay;
	TransformCommand* m_next;
	TransformCommand* m_previous;
};
