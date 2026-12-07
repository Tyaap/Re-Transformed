#pragma once
// Types.h: include (SAPEndPointArray takes it by value)
// Hand-written. An axis of the sweep and prune broadphase (the bounding boxes' m_min / m_max index). The type name is the
// original's; the enumerators are guessed (0..2 are x, y, z: the loops over the three axes).
enum eSlSAPAxis
{
	eSlSAPAxis_X = 0,
	eSlSAPAxis_Y = 1,
	eSlSAPAxis_Z = 2
};
