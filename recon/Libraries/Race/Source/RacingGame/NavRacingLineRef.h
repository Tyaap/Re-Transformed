#pragma once
// Hand-written (docs/Overrides.csv: hand). One racing line a waypoint link joins (a waypoint link keeps an
// array of these, with its count): the line and the line's segment that runs along the link, then two
// words the PC code only copies. Known: the size (four words, zeroed by its constructor) and that the first
// word is the racing line. Assumed: the member names.
namespace Siff
{
	namespace NavData
	{
		class NavRacingLine;

		class NavRacingLineRef
		{
		public:
			NavRacingLineRef() : m_pLine(0), m_segment(0)
			{
				m_data[0] = 0;
				m_data[1] = 0;
			}

			NavRacingLine* m_pLine;     // +0x0
			unsigned int m_segment;     // +0x4 (the segment of the line on this link)
			unsigned int m_data[2];     // +0x8
		};
	}
}
