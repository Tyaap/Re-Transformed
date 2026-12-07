#pragma once

// A start line's grid layout as Track::BuildGrids reads it (copied from the
// navigation data's grid group into VehicleStartInfo +0x240..+0x26F).

// +0x240: random jitter across / along the racing line, the gap between the cars of a row
// (3 when unset), the gap between rows (5.5 when unset) and how far back each car of a row
// sits from the one before it
struct VehicleGridSpacing
{
	float m_lateralJitter;
	float m_distanceJitter;
	float m_columnSpacing;
	float m_rowSpacing;
	float m_columnStagger;
};

// +0x260: the number of cars in each of up to 16 rows
struct VehicleGridRows
{
	signed char m_counts[16];
};
