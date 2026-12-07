// The shared pool of tyre mark segments: the segment array the skid marks own, the
// free list segments are taken from (GetNew, inlined in CarTyreMarks::UpdateWheel), the list of
// segments returned since the last Decay (Return, inlined in CarTyreMarks::PreUpdate / Reset), the
// free count and the pool size. The lists run through the segments' m_pNext. Decay appends the
// returned list to the end of the free one and empties it.
#include "SlMemory/Common/SlMemory.h"
#include "CarTyreMarksPool.h"
#include "SlPhysics/Common/Car/CarTyreMarkStrip.h"

CarTyreMarksPool g_TyreMarkPool;                                   // 0x00BC1CD0

void CarTyreMarksPool::Decay()
{
	CarTyreMarkSegment* const returned = m_pReturned;
	if (returned == 0)
	{
		return;
	}
	if (m_pFree == 0)
	{
		m_pFree = returned;
		m_pReturned = 0;
		return;
	}
	CarTyreMarkSegment* last = m_pFree;
	while (last->m_pNext != 0)
	{
		last = last->m_pNext;
	}
	last->m_pNext = returned;
	m_pReturned = 0;
}

// a free segment in front of the strip's newest, continuing from it when asked (one point carried over); none when
// the pool is empty (in line in CarTyreMarks::PreUpdate across objects, /GL)
CarTyreMarkSegment* CarTyreMarksPool::GetNew(CarTyreMarkSegment* newest, unsigned int continueFrom)
{
	CarTyreMarkSegment* const segment = m_pFree;
	if (segment == 0)
	{
		return 0;
	}
	--m_numFree;
	m_pFree = segment->m_pNext;
	segment->m_pNext = newest;
	if (newest != 0 && continueFrom != 0)
	{
		segment->OnContinueFrom(newest);
		segment->m_numPoints = 1;
	}
	else
	{
		segment->m_numPoints = 0;
	}
	return segment;
}

// a chain of segments back to the returned list, every segment counted free (in line in CarTyreMarks::Reset /
// PreUpdate across objects, /GL)
void CarTyreMarksPool::Return(CarTyreMarkSegment* segment)
{
	if (segment == 0)
	{
		return;
	}
	segment->m_numPoints = 0;
	++m_numFree;
	CarTyreMarkSegment* last = segment;
	while (last != 0 && last->m_pNext != 0)
	{
		++m_numFree;
		last = last->m_pNext;
	}
	last->m_pNext = m_pReturned;
	m_pReturned = segment;
}
