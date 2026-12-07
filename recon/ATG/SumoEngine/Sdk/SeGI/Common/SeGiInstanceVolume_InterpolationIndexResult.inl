namespace SlSimdMath { class SlVector4; }

// Hand-written. The result of looking a position up in the volume's grid (the original's name): despite
// the name, it stores cell pointers (cells + index * 0x30, 0 outside the grid), not indices.
class InterpolationIndexResult
{
public:
	SlSimdMath::SlVector4 m_fraction;     // position inside the cell along each axis
	const SeGiLightingCell* m_corners[8]; // x varies fastest, then y, then z
};
