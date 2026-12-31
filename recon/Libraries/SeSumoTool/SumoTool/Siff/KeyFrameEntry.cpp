// Evaluates a key frame table at a time: finds the pair of frames around it and interpolates every
// field the override flags leave alone.

#include "SiffKeyFrame.h"
#include "PLAYBACKTYPE.h"
#include "SiffRenderList.h"
#include <math.h>

namespace
{
	enum
	{
		kLinearSearchLimit = 10
	};
}

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

void CKeyFrameEntry::GetKeyFrameFromIndex(Siff::KeyFrame::KeyFrameData& data, Siff::KeyFrame::GouraudKeyFrameData& gouraud, float time, int playback,
	OverrideType flags, unsigned int listId) const
{
	const unsigned int last = m_count - 1;
	const unsigned int frame = static_cast<unsigned int>(time);
	unsigned int index;
	const Siff::KeyFrame::GouraudKeyFrameData* current;
	if (last <= kLinearSearchLimit)
	{
		index = 0;
		const Siff::KeyFrame::GouraudKeyFrameData* scan = m_pGouraudFrames;
		unsigned int next;
		do
		{
			current = scan;
			next = index + 1;
			if (next <= last && frame <= current[1].m_frame)
			{
				break;
			}
			index = next;
			scan = current + 1;
		} while (next <= last);
	}
	else
	{
		unsigned int low = 0;
		unsigned int high = last;
		do
		{
			index = (high + low) >> 1;
			current = m_pGouraudFrames + index;
			// not in the original: the index tests (a time past the last key read one key past the table, one before the
			// first took the range below 0)
			if (index < last && current->m_frame < frame && current[1].m_frame < frame)
			{
				low = index + 1;
			}
			else
			{
				if (current->m_frame <= frame || index == 0)
				{
					break;
				}
				high = index - 1;
			}
		} while (low <= high);
	}
	// the search is by the whole frame, so a time past a key in its frame (the frame-time shift draws
	// between ticks) moves on to the segment it is in: read against the one before, the colour bytes
	// would wrap past their key (alpha 255 at 1.009 of a segment is 1)
	while (index < last && time > static_cast<float>(current[1].m_frame))
	{
		++index;
		++current;
	}
	if (static_cast<float>(current->m_frame) < time && index < last)
	{
		const float start = static_cast<float>(current->m_frame);
		const float end = static_cast<float>(current[1].m_frame);
		float t = (time - start) / (end - start);
		if (playback == PLAYBACK_SMOOTH)
		{
			const float wave = static_cast<float>(cos(static_cast<float>(t * static_cast<double>(3.141592f))));
			t = 1.0f - static_cast<float>((wave + 1.0f) * 0.5);
		}
		data.m_frame = static_cast<unsigned int>((end - start) * t + start);
		if ((flags & OverrideType_Red) == 0)
		{
			data.m_red = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_red) -
				static_cast<float>(current->m_red)) * t + static_cast<float>(current->m_red)));
		}
		if ((flags & OverrideType_Green) == 0)
		{
			data.m_green = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_green) -
				static_cast<float>(current->m_green)) * t + static_cast<float>(current->m_green)));
		}
		if ((flags & OverrideType_Blue) == 0)
		{
			data.m_blue = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_blue) -
				static_cast<float>(current->m_blue)) * t + static_cast<float>(current->m_blue)));
		}
		if ((flags & OverrideType_Alpha) == 0)
		{
			data.m_alpha = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_alpha) -
				static_cast<float>(current->m_alpha)) * t + static_cast<float>(current->m_alpha)));
		}
		if ((flags & OverrideType_Position) == 0)
		{
			data.m_x = current->m_x + t * (current[1].m_x - current->m_x);
			data.m_y = current->m_y + t * (current[1].m_y - current->m_y);
		}
		if ((flags & OverrideType_Scale) == 0)
		{
			data.m_scaleX = current->m_scaleX + t * (current[1].m_scaleX - current->m_scaleX);
			data.m_scaleY = current->m_scaleY + t * (current[1].m_scaleY - current->m_scaleY);
		}
		if ((flags & OverrideType_Rotation) == 0)
		{
			data.m_rotation = current->m_rotation + t * (current[1].m_rotation - current->m_rotation);
		}
		if ((flags & OverrideType_Depth) != 0 || (data.m_z = current->m_z + t * (current[1].m_z - current->m_z), current[1].m_z != current->m_z))
		{
			SmoToolRenderList::SetSortFlag(listId);
		}
		data.m_visible = current->m_visible;
		if (frame == current[1].m_frame)
		{
			data.m_visible = current[1].m_visible;
		}
		gouraud.m_red = data.m_red;
		gouraud.m_green = data.m_green;
		gouraud.m_blue = data.m_blue;
		gouraud.m_alpha = data.m_alpha;
		gouraud.m_x = data.m_x;
		gouraud.m_y = data.m_y;
		gouraud.m_scaleX = data.m_scaleX;
		gouraud.m_scaleY = data.m_scaleY;
		gouraud.m_rotation = data.m_rotation;
		gouraud.m_z = data.m_z;
		gouraud.m_visible = data.m_visible;
		for (unsigned int i = 0; i < sizeof(gouraud.m_cornerColours); ++i)
		{
			gouraud.m_cornerColours[i] = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_cornerColours[i]) -
				static_cast<float>(current->m_cornerColours[i])) * t + static_cast<float>(current->m_cornerColours[i])));
		}
		return;
	}
	data.m_id = current->m_id;
	data.m_frame = current->m_frame;
	if ((flags & OverrideType_Position) == 0)
	{
		data.m_x = current->m_x;
		data.m_y = current->m_y;
	}
	if ((flags & OverrideType_Scale) == 0)
	{
		data.m_scaleX = current->m_scaleX;
		data.m_scaleY = current->m_scaleY;
	}
	if ((flags & OverrideType_Red) == 0)
	{
		data.m_red = current->m_red;
	}
	if ((flags & OverrideType_Green) == 0)
	{
		data.m_green = current->m_green;
	}
	if ((flags & OverrideType_Blue) == 0)
	{
		data.m_blue = current->m_blue;
	}
	if ((flags & OverrideType_Alpha) == 0)
	{
		data.m_alpha = current->m_alpha;
	}
	if ((flags & OverrideType_Rotation) == 0)
	{
		data.m_rotation = current->m_rotation;
	}
	if ((flags & OverrideType_Depth) == 0)
	{
		data.m_z = current->m_z;
	}
	else
	{
		SmoToolRenderList::SetSortFlag(listId);
	}
	data.m_visible = current->m_visible;
	gouraud.m_red = data.m_red;
	gouraud.m_green = data.m_green;
	gouraud.m_blue = data.m_blue;
	gouraud.m_alpha = data.m_alpha;
	gouraud.m_x = data.m_x;
	gouraud.m_y = data.m_y;
	gouraud.m_scaleX = data.m_scaleX;
	gouraud.m_scaleY = data.m_scaleY;
	gouraud.m_rotation = data.m_rotation;
	gouraud.m_z = data.m_z;
	gouraud.m_visible = data.m_visible;
	for (unsigned int i = 0; i < sizeof(gouraud.m_cornerColours); ++i)
	{
		gouraud.m_cornerColours[i] = current->m_cornerColours[i];
	}
}

void CKeyFrameEntry::GetKeyFrameFromIndex(Siff::KeyFrame::KeyFrameData& data, float time, int playback, OverrideType flags, unsigned int listId) const
{
	if (m_count == 1)
	{
		const Siff::KeyFrame::KeyFrameData* only = m_pFrames;
		data.m_id = only->m_id;
		data.m_frame = only->m_frame;
		data.m_visible = only->m_visible;
		if ((flags & OverrideType_Position) == 0)
		{
			data.m_x = only->m_x;
			data.m_y = only->m_y;
		}
		if ((flags & OverrideType_Scale) == 0)
		{
			data.m_scaleX = only->m_scaleX;
			data.m_scaleY = only->m_scaleY;
		}
		if ((flags & OverrideType_Red) == 0)
		{
			data.m_red = only->m_red;
		}
		if ((flags & OverrideType_Green) == 0)
		{
			data.m_green = only->m_green;
		}
		if ((flags & OverrideType_Blue) == 0)
		{
			data.m_blue = only->m_blue;
		}
		if ((flags & OverrideType_Alpha) == 0)
		{
			data.m_alpha = only->m_alpha;
		}
		if ((flags & OverrideType_Rotation) == 0)
		{
			data.m_rotation = only->m_rotation;
		}
		if ((flags & OverrideType_Depth) == 0)
		{
			data.m_z = only->m_z;
			return;
		}
	}
	else
	{
		const unsigned int last = m_count - 1;
		const unsigned int frame = static_cast<unsigned int>(time);
		unsigned int index;
		const Siff::KeyFrame::KeyFrameData* current;
		if (last <= kLinearSearchLimit)
		{
			index = 0;
			const Siff::KeyFrame::KeyFrameData* scan = m_pFrames;
			unsigned int next;
			do
			{
				current = scan;
				next = index + 1;
				if (next <= last && current[1].m_frame > frame)
				{
					break;
				}
				index = next;
				scan = current + 1;
			} while (next <= last);
		}
		else
		{
			unsigned int low = 0;
			unsigned int high = last;
			do
			{
				index = (high + low) >> 1;
				current = m_pFrames + index;
				if (index < last && frame > current->m_frame && frame > current[1].m_frame)  // (index: as above)
				{
					low = index + 1;
				}
				else
				{
					if (frame >= current->m_frame || index == 0)
					{
						break;
					}
					high = index - 1;
				}
			} while (low <= high);
		}
		// the search is by the whole frame, so a time past a key in its frame (the frame-time shift draws
		// between ticks) moves on to the segment it is in: read against the one before, the colour bytes
		// would wrap past their key (alpha 255 at 1.009 of a segment is 1)
		while (index < last && time > static_cast<float>(current[1].m_frame))
		{
			++index;
			++current;
		}
		if (frame >= current->m_frame && index < last)
		{
			const float start = static_cast<float>(current->m_frame);
			const float end = static_cast<float>(current[1].m_frame);
			float t = (time - start) / (end - start);
			if (playback == PLAYBACK_SMOOTH)
			{
				const float wave = static_cast<float>(cos(static_cast<float>(t * static_cast<double>(3.141592f))));
				t = 1.0f - static_cast<float>((wave + 1.0f) * 0.5);
			}
			data.m_frame = static_cast<unsigned int>((static_cast<float>(current[1].m_frame) - static_cast<float>(current->m_frame)) * t + static_cast<float>(current->m_frame));
			if ((flags & OverrideType_Red) == 0)
			{
				data.m_red = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_red) -
					static_cast<float>(current->m_red)) * t + static_cast<float>(current->m_red)));
			}
			if ((flags & OverrideType_Green) == 0)
			{
				data.m_green = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_green) -
					static_cast<float>(current->m_green)) * t + static_cast<float>(current->m_green)));
			}
			if ((flags & OverrideType_Blue) == 0)
			{
				data.m_blue = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_blue) -
					static_cast<float>(current->m_blue)) * t + static_cast<float>(current->m_blue)));
			}
			if ((flags & OverrideType_Alpha) == 0)
			{
				data.m_alpha = static_cast<unsigned char>(static_cast<int>((static_cast<float>(current[1].m_alpha) -
					static_cast<float>(current->m_alpha)) * t + static_cast<float>(current->m_alpha)));
			}
			if ((flags & OverrideType_Position) == 0)
			{
				data.m_x = current->m_x + t * (current[1].m_x - current->m_x);
				data.m_y = current->m_y + t * (current[1].m_y - current->m_y);
			}
			if ((flags & OverrideType_Scale) == 0)
			{
				data.m_scaleX = current->m_scaleX + t * (current[1].m_scaleX - current->m_scaleX);
				data.m_scaleY = current->m_scaleY + t * (current[1].m_scaleY - current->m_scaleY);
			}
			if ((flags & OverrideType_Rotation) == 0)
			{
				data.m_rotation = current->m_rotation + t * (current[1].m_rotation - current->m_rotation);
			}
			if ((flags & OverrideType_Depth) != 0 || (data.m_z = current->m_z + t * (current[1].m_z - current->m_z), current[1].m_z != current->m_z))
			{
				SmoToolRenderList::SetSortFlag(listId);
			}
			data.m_visible = current->m_visible;
			if (frame == current[1].m_frame)
			{
				data.m_visible = current[1].m_visible;
			}
			return;
		}
		data.m_frame = current->m_frame;
		if ((flags & OverrideType_Position) == 0)
		{
			data.m_x = current->m_x;
			data.m_y = current->m_y;
		}
		if ((flags & OverrideType_Scale) == 0)
		{
			data.m_scaleX = current->m_scaleX;
			data.m_scaleY = current->m_scaleY;
		}
		if ((flags & OverrideType_Red) == 0)
		{
			data.m_red = current->m_red;
		}
		if ((flags & OverrideType_Green) == 0)
		{
			data.m_green = current->m_green;
		}
		if ((flags & OverrideType_Blue) == 0)
		{
			data.m_blue = current->m_blue;
		}
		if ((flags & OverrideType_Alpha) == 0)
		{
			data.m_alpha = current->m_alpha;
		}
		if ((flags & OverrideType_Rotation) == 0)
		{
			data.m_rotation = current->m_rotation;
		}
		data.m_visible = current->m_visible;
		if ((flags & OverrideType_Depth) == 0)
		{
			data.m_z = current->m_z;
			return;
		}
	}
	SmoToolRenderList::SetSortFlag(listId);
}

// the gouraud key frame at a frame, by binary search of the frames (sorted by frame); none: 0. The
// upper bound is one past the last frame looked at (the original looked at the frame past the end, and went below 0
// for a frame before the first).
const Siff::KeyFrame::GouraudKeyFrameData* CKeyFrameEntry::GetGouraudKeyFrameDataByFrame(unsigned int frame) const
{
	unsigned int low = 0;
	unsigned int high = m_count;
	while (low < high)
	{
		const unsigned int mid = (low + high) >> 1;
		const unsigned int midFrame = m_pGouraudFrames[mid].m_frame;
		if (frame > midFrame)
		{
			low = mid + 1;
		}
		else if (frame < midFrame)
		{
			high = mid;
		}
		else
		{
			return &m_pGouraudFrames[mid];
		}
	}
	return 0;
}
