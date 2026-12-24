// The engine node that updates and draws the Sumo Tool (2D) scenes and the two full screen
// faders (0 over everything, 1 under the 2D scenes). Per fader there are static values: the
// colour shown now, the colour the fade started from and the colour it goes to (r, g, b, a
// bytes), the fade's length and elapsed time and "active".
//
// The g_Fader_* names are descriptive.
#include "EmSumoToolNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "SeRender/Common/SePrimManager.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlCore/Common/SlColour.h"
#include "SeRender/Common/SeMaterial.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectManager.h"
#include "ST_FramePositions.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include <math.h>
#include <stdlib.h>
#include <vector>

class KeyFrameLoader;
class SceneLoader;
class ObjectLoader;
class FontLoader;
class TextLoader;
class QuickLookupLoader;
class ST_CustomTextureLoader;

// a colour as r, g, b, a bytes
union FaderColour
{
	unsigned int m_value;
	unsigned char m_bytes[4];
};

void RenderRect(float left, float top, float right, float bottom, unsigned int colour);  // 0x0049DB20

FaderColour g_Fader_current[2];  // 0x00EC1F58
FaderColour g_Fader_target[2];  // 0x00EC1F60
unsigned int g_Fader_start[2];  // 0x00EC1F68
int g_Fader_active[2];  // 0x00E9A974
float g_Fader_length[2];  // 0x00E9A97C
float g_Fader_elapsed[2];  // 0x00E9A984
bool g_EmSumoToolNode_chunksRegistered;  // 0x00EEC470

// Not in the original: the markers drawn at the frame's time (ST_FramePositions.h). Each slot is an object the HUD
// code tracked (and what of it): the HUD tick it was last tracked in, the tick its state was last read in (the first
// frame after the tick), that state and the one a tick before it. (In this file a tick is the HUD's, a 60 Hz one.)
namespace
{
	struct SumoToolFrameSlot
	{
		CObjectEntry* m_pObject;
		unsigned int m_hash;  // the object's, looked up again before each use: a scene unload destroys its objects
		unsigned int m_trackedTick;
		unsigned int m_readTick;
		unsigned int m_parts;
		// x, y, rotation, scale x, scale y
		float m_now[5];
		float m_last[5];
		float m_saved[5];
		unsigned int m_moved;
		// self test: the frame (SeTickRate::g_frameSerial) the marker was last drawn in, and where
		unsigned int m_shownFrame;
		float m_shown[2];
	};
	const unsigned int kSumoToolFrameValues = 5;
	const unsigned int kSumoToolFrameSlots = 256;  // the name tags, arrows and markers, and the mini map's 26 icons (four views in a split screen)
	SumoToolFrameSlot g_SumoToolFrame_slots[kSumoToolFrameSlots];
	unsigned int g_SumoToolFrame_tick = 1;     // counts the HUD's updates (EmSumoToolNode::OnUpdate)
	unsigned int g_SumoToolFrame_tracked = 0;  // the tick of the newest tracking
	// a change between two ticks of more than this is a jump, not motion: screen widths, radians, scale
	const float kSumoToolFrame_Jump = 0.1f;
	const float kSumoToolFrame_TurnJump = 0.5f;
	const float kSumoToolFrame_ScaleJump = 0.25f;
	const float kSumoToolFrame_Pi = 3.14159265f;

	void SumoToolFrame_Read(const CurrentKeyFrameState& state, float* values)
	{
		values[0] = state.m_x;
		values[1] = state.m_y;
		values[2] = state.m_rotation;
		values[3] = state.m_scaleX;
		values[4] = state.m_scaleY;
	}

	void SumoToolFrame_Write(CurrentKeyFrameState& state, const float* values, unsigned int parts)
	{
		if ((parts & SumoToolFrame_Position) != 0)
		{
			state.m_x = values[0];
			state.m_y = values[1];
		}
		if ((parts & SumoToolFrame_Rotation) != 0)
		{
			state.m_rotation = values[2];
		}
		if ((parts & SumoToolFrame_Scale) != 0)
		{
			state.m_scaleX = values[3];
			state.m_scaleY = values[4];
		}
	}

	// the marker's state at its newest tracking, if not read yet (the last tick's kept as the one before)
	void SumoToolFrame_ReadSlot(SumoToolFrameSlot& slot)
	{
		if (slot.m_readTick == slot.m_trackedTick)
		{
			return;
		}
		const unsigned int follows = slot.m_readTick + 1 == slot.m_trackedTick;
		float now[kSumoToolFrameValues];
		SumoToolFrame_Read(slot.m_pObject->m_state, now);
		for (unsigned int v = 0; v < kSumoToolFrameValues; ++v)
		{
			slot.m_last[v] = follows != 0 ? slot.m_now[v] : now[v];
			slot.m_now[v] = now[v];
		}
		slot.m_readTick = slot.m_trackedTick;
	}

	// At each HUD update, before it moves on: the markers tracked since the last read, read (two updates with no frame
	// between them keep the change over the last tick)
	void SumoToolFrame_ReadAll()
	{
		for (unsigned int i = 0; i < kSumoToolFrameSlots; ++i)
		{
			SumoToolFrameSlot& slot = g_SumoToolFrame_slots[i];
			if (slot.m_pObject != 0 && slot.m_trackedTick == g_SumoToolFrame_tracked &&
				g_object_manager.GetSmObject(slot.m_hash) == slot.m_pObject)
			{
				SumoToolFrame_ReadSlot(slot);
			}
		}
	}

	// Before the HUD is drawn: each marker tracked in the newest tick (its state read on the first frame after the
	// tick) moved (turned, scaled) by its change over the last tick times the frame's offset from the tick, and its
	// transforms remade. A part that jumped is held; a turn is taken the short way round.
	void SumoToolFrame_Apply()
	{
		const float offset = SeTickRate::g_frameOffset;
		const float shift = SeTickRate::ClampFrameOffset(offset) * static_cast<float>(SeTickRate::kBaseRate);
		for (unsigned int i = 0; i < kSumoToolFrameSlots; ++i)
		{
			SumoToolFrameSlot& slot = g_SumoToolFrame_slots[i];
			slot.m_moved = 0;
			if (slot.m_pObject == 0)
			{
				continue;
			}
			// not tracked in the newest tick (the HUD stopped, or its scene went), or its object gone: freed
			if (slot.m_trackedTick != g_SumoToolFrame_tracked || g_SumoToolFrame_tick - slot.m_trackedTick > 1 ||
				g_object_manager.GetSmObject(slot.m_hash) != slot.m_pObject)
			{
				slot.m_pObject = 0;
				continue;
			}
			CurrentKeyFrameState& state = slot.m_pObject->m_state;
			SumoToolFrame_ReadSlot(slot);
			float d[kSumoToolFrameValues];
			for (unsigned int v = 0; v < kSumoToolFrameValues; ++v)
			{
				d[v] = slot.m_now[v] - slot.m_last[v];
			}
			if (d[2] > kSumoToolFrame_Pi)
			{
				d[2] -= 2.0f * kSumoToolFrame_Pi;
			}
			else if (d[2] < -kSumoToolFrame_Pi)
			{
				d[2] += 2.0f * kSumoToolFrame_Pi;
			}
			unsigned int parts = 0;
			const bool moving = (slot.m_parts & SumoToolFrame_Position) != 0 && (d[0] != 0.0f || d[1] != 0.0f)
				&& fabsf(d[0]) <= kSumoToolFrame_Jump && fabsf(d[1]) <= kSumoToolFrame_Jump;
			// self test: a moving marker drawn in the frame before too should be somewhere else now (counted once a
			// frame: a split screen's windows each draw the HUD)
			if ((slot.m_parts & SumoToolFrame_Position) != 0 && slot.m_shownFrame != SeTickRate::g_frameSerial)
			{
				const float x = moving ? slot.m_now[0] + d[0] * shift : slot.m_now[0];
				const float y = moving ? slot.m_now[1] + d[1] * shift : slot.m_now[1];
				if (moving && slot.m_shownFrame + 1 == SeTickRate::g_frameSerial)
				{
					++SeTickRate::g_statHudCompared;
					if (x == slot.m_shown[0] && y == slot.m_shown[1])
					{
						++SeTickRate::g_statHudStill;
					}
				}
				slot.m_shownFrame = SeTickRate::g_frameSerial;
				slot.m_shown[0] = x;
				slot.m_shown[1] = y;
			}
			if (shift == 0.0f && !moving)
			{
				continue;
			}
			if (moving)
			{
				parts |= SumoToolFrame_Position;
				++SeTickRate::g_statHudMoved;
			}
			if ((slot.m_parts & SumoToolFrame_Rotation) != 0 && d[2] != 0.0f && fabsf(d[2]) <= kSumoToolFrame_TurnJump)
			{
				parts |= SumoToolFrame_Rotation;
				++SeTickRate::g_statHudTurned;
			}
			if ((slot.m_parts & SumoToolFrame_Scale) != 0 && (d[3] != 0.0f || d[4] != 0.0f)
				&& fabsf(d[3]) <= kSumoToolFrame_ScaleJump && fabsf(d[4]) <= kSumoToolFrame_ScaleJump)
			{
				parts |= SumoToolFrame_Scale;
				++SeTickRate::g_statHudScaled;
			}
			if (parts == 0)
			{
				continue;
			}
			float shown[kSumoToolFrameValues];
			for (unsigned int v = 0; v < kSumoToolFrameValues; ++v)
			{
				shown[v] = slot.m_now[v] + d[v] * shift;
			}
			SumoToolFrame_Read(state, slot.m_saved);
			SumoToolFrame_Write(state, shown, parts);
			slot.m_pObject->UpdateRenderProperties();
			slot.m_moved = parts;
		}
	}

	// after the HUD is drawn: the tick's positions and transforms back
	void SumoToolFrame_Restore()
	{
		for (unsigned int i = 0; i < kSumoToolFrameSlots; ++i)
		{
			SumoToolFrameSlot& slot = g_SumoToolFrame_slots[i];
			if (slot.m_moved != 0)
			{
				SumoToolFrame_Write(slot.m_pObject->m_state, slot.m_saved, slot.m_moved);
				slot.m_pObject->UpdateRenderProperties();
				slot.m_moved = 0;
			}
		}
	}

	// The HUD's animations at the frame's time. The 60 Hz update moves each animating object's key frame on by whole
	// frames (the playback needs them: a one-frame range waits for its frame to land on the loop point), so before
	// the HUD is drawn each one is shown at its frame moved on by the frame's offset from the tick (60 frames a
	// second, held at the ends of its range), and after it is drawn the tick's state goes back. The screen faders
	// are shown at the frame's time the same way.
	struct SumoToolAnimSlot
	{
		CObjectEntry* m_pObject;
		CurrentKeyFrameState m_state;
		float m_frame;
		unsigned short m_layer;
	};
	// as many as are animating (a front end screen can have hundreds: the controller options' header came after 512)
	std::vector<SumoToolAnimSlot> g_SumoToolAnim_slots;
	unsigned int g_SumoToolAnim_count = 0;
	float g_SumoToolAnim_frames = 0.0f;  // the frames the last update moved the animations on (none: the clock stood)
	unsigned int g_SumoToolFader_saved = 0;
	unsigned int g_SumoToolFader_values[2];

	// The animations that ended at the last update (an object leaves the active list when its animation stops, at
	// its last key frame): a frame drawn behind that tick shows each moved back from its end by the frame's offset,
	// as it was shown while playing, no further back than the tick before had it. (An object deleted first is
	// taken off: SumoToolAnim_Forget.)
	struct SumoToolAnimEnded
	{
		CObjectEntry* m_pObject;
		float m_start;
		float m_end;
		float m_before;  // its key frame at the tick before
	};
	// (an array, not a vector: objects deleted at exit, after the globals, still look in it; ends past it snap as before)
	const unsigned int kSumoToolAnimEnded = 256;
	SumoToolAnimEnded g_SumoToolAnimEnded[kSumoToolAnimEnded];
	unsigned int g_SumoToolAnimEnded_count = 0;
	unsigned int g_SumoToolAnimEnded_tick = 0;  // the update they ended at

	// The draw group (SeTickRate::g_hudPerFrame): the animations and faders (the menus', the HUD's) step at each
	// display frame by the time it shows (EmSumoToolNode_FrameUpdate: the frames and the seconds the node's 60 Hz
	// updates hand over, as FrameClocks), so a frame draws them where they are, unshifted. The node's update, at
	// the 60 Hz tick (OnUpdate), keeps the markers' bookkeeping. While the HUD updates with the 60 Hz
	// tick (SART_HUDFRAME=0, rate 60's reference, the tick loop closing) the node's update steps them, as the original.
	EmSumoToolNode* g_SumoToolFrame_node = 0;
	SeTickRate::FrameClock g_SumoToolFrame_frames;
	SeTickRate::FrameClock g_SumoToolFrame_seconds;
	unsigned int g_SumoToolFrame_nodeUpdate = 0;  // SeTickRate::g_slowUpdates as the node's last update ran
	unsigned int g_SumoToolAnim_perFrame = 0;  // the last step was a display frame's

	// The frames the HUD code holds an object at, set again each tick from what it shows (SetObjectKeyframeByHash: the
	// versus bar's markers by the gap, the timer and lap bars) and handed to SumoToolFrame_TrackHeld, are shown the
	// same way, the object and the objects in it: moved on by their change over the last tick times the frame's
	// offset from the tick. A change of more than kSumoToolHeld_Jump frames (a bar that starts again, a new value) is
	// a jump and is held. (Only those: elsewhere a held frame that changes is a switch to another state.)
	struct SumoToolHeldGroup
	{
		const CObjectEntry* m_pObject;
		unsigned int m_hash;
		unsigned int m_tick;
	};
	const unsigned int kSumoToolHeldGroups = 16;
	SumoToolHeldGroup g_SumoToolHeld_groups[kSumoToolHeldGroups];
	unsigned int g_SumoToolHeld_groupCount = 0;  // the groups handed over in the last two ticks (the rest are free)

	// the object, or one it is in, was handed to SumoToolFrame_TrackHeld in this tick or the one before
	bool SumoToolHeld_Tracked(const CObjectEntry* object)
	{
		if (g_SumoToolHeld_groupCount == 0)
		{
			return false;
		}
		for (unsigned int depth = 0; object != 0 && depth < 8; ++depth, object = object->m_pParentObject)
		{
			for (unsigned int i = 0; i < g_SumoToolHeld_groupCount; ++i)
			{
				if (g_SumoToolHeld_groups[i].m_pObject == object && g_SumoToolFrame_tick - g_SumoToolHeld_groups[i].m_tick <= 1)
				{
					return true;
				}
			}
		}
		return false;
	}

	struct SumoToolHeldSlot
	{
		const CObjectEntry* m_pObject;
		const void* m_pEntry;  // the object's table entry: an object made again at the same address is a new one
		unsigned int m_tick;
		float m_now;
		float m_last;
	};
	const unsigned int kSumoToolHeldSlots = 256;
	SumoToolHeldSlot g_SumoToolHeld_slots[kSumoToolHeldSlots];
	const float kSumoToolHeld_Jump = 8.0f;

	// the held frame's change over the last tick (0: new, not held in the tick before, or a jump)
	float SumoToolHeld_Change(const CObjectEntry* object)
	{
		const unsigned int tick = g_SumoToolFrame_tick;
		SumoToolHeldSlot* free = 0;
		for (unsigned int i = 0; i < kSumoToolHeldSlots; ++i)
		{
			SumoToolHeldSlot& slot = g_SumoToolHeld_slots[i];
			if (slot.m_pObject == object && slot.m_pEntry == object->m_pTableEntry)
			{
				if (slot.m_tick != tick)
				{
					slot.m_last = slot.m_tick + 1 == tick ? slot.m_now : object->m_animFrame;
					slot.m_now = object->m_animFrame;
					slot.m_tick = tick;
				}
				const float change = slot.m_now - slot.m_last;
				return change <= kSumoToolHeld_Jump && change >= -kSumoToolHeld_Jump ? change : 0.0f;
			}
			if (free == 0 && (slot.m_pObject == 0 || tick - slot.m_tick > 1))
			{
				free = &slot;
			}
		}
		if (free != 0)
		{
			free->m_pObject = object;
			free->m_pEntry = object->m_pTableEntry;
			free->m_tick = tick;
			free->m_now = object->m_animFrame;
			free->m_last = object->m_animFrame;
		}
		return 0.0f;
	}

	// the frame's offset from the tick, in 60 Hz frames (0: the clock stood)
	float SumoToolHeld_Shift()
	{
		if (g_SumoToolAnim_frames <= 0.0f)
		{
			return 0.0f;
		}
		const float offset = SeTickRate::g_frameOffset;
		return SeTickRate::ClampFrameOffset(offset) * static_cast<float>(SeTickRate::kBaseRate);
	}

	// the animations' and faders' (none when they stepped at this frame: the draw group)
	float SumoToolAnim_Shift()
	{
		if (g_SumoToolAnim_perFrame != 0 || g_SumoToolAnim_frames <= 0.0f)
		{
			return 0.0f;
		}
		const float offset = SeTickRate::g_frameOffset;
		return SeTickRate::ClampFrameOffset(offset) * static_cast<float>(SeTickRate::kBaseRate);
	}

	// the object shown at the key frame until SumoToolAnim_Restore
	void SumoToolAnim_Show(CObjectEntry* object, float frame)
	{
		if (frame == object->m_animFrame)
		{
			return;
		}
		if (g_SumoToolAnim_count == g_SumoToolAnim_slots.size())
		{
			g_SumoToolAnim_slots.resize(g_SumoToolAnim_count + 256);
		}
		SumoToolAnimSlot& slot = g_SumoToolAnim_slots[g_SumoToolAnim_count++];
		slot.m_pObject = object;
		slot.m_state = object->m_state;
		slot.m_frame = object->m_animFrame;
		slot.m_layer = object->m_layer;
		object->m_animFrame = frame;
		object->GetKeyframeProperties();
		if (object->m_state.m_visible != slot.m_state.m_visible)
		{
			// shown or hidden is a key frame's step, taken at the tick as the 60 Hz game does: a frame
			// drawn behind the tick must not hide what the tick showed (the cloud transition's gradient
			// is shown at the tick its wipe ends)
			object->m_state.m_visible = slot.m_state.m_visible;
			object->m_layer = slot.m_layer;
			object->UpdateRenderProperties();
		}
		++SeTickRate::g_statHudAnimated;
	}

	// shift: the animations' (SumoToolAnim_Shift); heldShift: the held frames' (SumoToolHeld_Shift)
	void SumoToolAnim_Apply(float shift, float heldShift)
	{
		g_SumoToolAnim_count = 0;
		if (shift < 0.0f && g_SumoToolAnimEnded_tick + 1 == g_SumoToolFrame_tick)
		{
			for (unsigned int i = 0; i < g_SumoToolAnimEnded_count; ++i)
			{
				const SumoToolAnimEnded& ended = g_SumoToolAnimEnded[i];
				CObjectEntry* const object = ended.m_pObject;
				if (object == 0)
				{
					continue;
				}
				const float start = ended.m_start;
				const float end = ended.m_end;
				// still stopped where it ended (not played again since)
				if (static_cast<unsigned char>(object->m_animating) != 0 || object->m_animStart != start || object->m_animEnd != end
					|| object->m_animFrame != end || static_cast<unsigned char>(object->m_pScene->m_paused) != 0
					|| static_cast<unsigned char>(object->m_locked) != 0 || object->m_paused)
				{
					continue;
				}
				const float back = end < start ? end - shift : end + shift;
				const float frame = end < start ? (back < ended.m_before ? back : ended.m_before) : (back > ended.m_before ? back : ended.m_before);
				SumoToolAnim_Show(object, frame);
			}
		}
		const SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		for (CObjectEntry::ActiveListNode* node = scenes->m_activeList.m_pHead; node != 0; node = node->m_pNext)
		{
			CObjectEntry* const object = node->m_pObject;
			const float start = object->m_animStart;
			const float end = object->m_animEnd;
			if (static_cast<unsigned char>(object->m_pScene->m_paused) != 0 || static_cast<unsigned char>(object->m_locked) != 0
				|| object->m_paused)
			{
				continue;
			}
			float frame;
			if (static_cast<unsigned char>(object->m_animating) == 0)
			{
				// a held frame (its change is read every frame, so that the next tick knows it)
				if (start != end || object->m_animFrame != start || !SumoToolHeld_Tracked(object))
				{
					continue;
				}
				const float change = SumoToolHeld_Change(object);
				if (heldShift == 0.0f || change == 0.0f)
				{
					continue;
				}
				frame = object->m_animFrame + change * heldShift;
				frame = frame < 0.0f ? 0.0f : frame;
			}
			else
			{
				// as CObjectEntry::Update moves it; a one-frame range is left to the ticks
				if (shift == 0.0f || start == end)
				{
					continue;
				}
				const float low = start < end ? start : end;
				const float high = start < end ? end : start;
				frame = object->m_animFrame + (end < start ? -shift : shift);
				frame = frame < low ? low : (frame > high ? high : frame);
			}
			SumoToolAnim_Show(object, frame);
		}
	}

	void SumoToolAnim_Restore()
	{
		for (unsigned int i = g_SumoToolAnim_count; i-- > 0; )
		{
			const SumoToolAnimSlot& slot = g_SumoToolAnim_slots[i];
			CObjectEntry* const object = slot.m_pObject;
			// the key frame's own state again (some kinds keep more than m_state: the Gouraud colours), then the
			// tick's state as the game left it
			object->m_animFrame = slot.m_frame;
			object->GetKeyframeProperties();
			object->m_state = slot.m_state;
			object->m_layer = slot.m_layer;
			object->UpdateRenderProperties();
		}
		g_SumoToolAnim_count = 0;
	}

	void SumoToolFader_Apply(float seconds)
	{
		g_SumoToolFader_saved = 0;
		if (seconds == 0.0f)
		{
			return;
		}
		for (int i = 0; i < 2; ++i)
		{
			if (g_Fader_active[i] == 0 || g_Fader_length[i] <= 0.0f)
			{
				continue;
			}
			g_SumoToolFader_values[i] = g_Fader_current[i].m_value;
			g_SumoToolFader_saved |= 1u << i;
			float t = (g_Fader_elapsed[i] + seconds) / g_Fader_length[i];
			t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
			g_Fader_current[i].m_value = g_Fader_start[i];
			SlColour_Lerp(g_Fader_current[i].m_bytes, g_Fader_target[i].m_bytes, t);
		}
	}

	void SumoToolFader_Restore()
	{
		for (int i = 0; i < 2; ++i)
		{
			if ((g_SumoToolFader_saved & (1u << i)) != 0)
			{
				g_Fader_current[i].m_value = g_SumoToolFader_values[i];
			}
		}
		g_SumoToolFader_saved = 0;
	}
}

void SumoTool_ShowBesideArea(unsigned int hash)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object != 0)
	{
		object->m_besideArea = true;
	}
}

void SumoToolFrame_Track(unsigned int hash, unsigned int parts)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return;
	}
	g_SumoToolFrame_tracked = g_SumoToolFrame_tick;
	SumoToolFrameSlot* free = 0;
	for (unsigned int i = 0; i < kSumoToolFrameSlots; ++i)
	{
		SumoToolFrameSlot& slot = g_SumoToolFrame_slots[i];
		if (slot.m_pObject == object)
		{
			// (a part newly tracked starts from this tick's state, as the slot was read)
			slot.m_trackedTick = g_SumoToolFrame_tick;
			slot.m_parts |= parts;
			return;
		}
		// a slot not tracked for two ticks is free again
		if (free == 0 && (slot.m_pObject == 0 || g_SumoToolFrame_tick - slot.m_trackedTick > 1))
		{
			free = &slot;
		}
	}
	if (free != 0)
	{
		free->m_pObject = object;
		free->m_hash = hash;
		free->m_trackedTick = g_SumoToolFrame_tick;
		free->m_parts = parts;
		free->m_readTick = 0;
		free->m_moved = 0;
		free->m_shownFrame = 0;
	}
}

namespace
{
	struct SumoToolSlide
	{
		unsigned int m_hash;  // the object's, looked up before each use; 0: no slide
		unsigned int m_tick;  // SeTickRate::g_simTick as the menu last gave the slide's time
		float m_elapsed;
		float m_length;
		float m_from[2];
		float m_to[2];
	};
	SumoToolSlide g_SumoToolSlide = {};

	// The share of the way left at a time in the slide. The original took a share t / length of the way left at each
	// 60 Hz tick; this is that product over the ticks as a function of the time, the same at any rate: the exponential
	// of 60 a second times the integral of ln(1 - t / length), taken from the middle of a tick, where it matches the
	// original's ticks.
	float SumoToolSlide_Left(float elapsed, float length)
	{
		if (elapsed <= 0.0f)
		{
			return 1.0f;
		}
		const float rate = static_cast<float>(SeTickRate::kBaseRate);
		const float half = 0.5f / rate;
		const float start = 1.0f - half / length;
		const float end = 1.0f - (elapsed + half) / length;
		if (elapsed >= length || start <= 0.0f)
		{
			return 0.0f;
		}
		const float atEnd = end > 0.0f ? end * logf(end) - end : 0.0f;
		return expf(-rate * length * (atEnd - (start * logf(start) - start)));
	}

	void SumoToolSlide_Place(float elapsed)
	{
		const SumoToolSlide& slide = g_SumoToolSlide;
		CObjectEntry* const object = g_object_manager.GetSmObject(slide.m_hash);
		if (object == 0)
		{
			g_SumoToolSlide.m_hash = 0;
			return;
		}
		const float left = SumoToolSlide_Left(elapsed, slide.m_length);
		object->m_state.m_x = slide.m_to[0] + (slide.m_from[0] - slide.m_to[0]) * left;
		object->m_state.m_y = slide.m_to[1] + (slide.m_from[1] - slide.m_to[1]) * left;
		object->UpdateRenderProperties();
	}

	// the draw group's: the slide at the display frame's time
	void SumoToolSlide_FrameUpdate()
	{
		// (not given its time in the newest tick: the menu is not updating, the object stays where it is)
		if (g_SumoToolSlide.m_hash == 0 || SeTickRate::g_hudPerFrame == 0 || g_SumoToolSlide.m_tick != SeTickRate::g_simTick)
		{
			return;
		}
		SumoToolSlide_Place(g_SumoToolSlide.m_elapsed + SeTickRate::ClampFrameOffset(SeTickRate::FrameOffsetSinceOnMain(g_SumoToolSlide.m_tick)));
	}
}

void SumoToolFrame_StartSlide(unsigned int hash, float targetX, float targetY, float length)
{
	const CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		g_SumoToolSlide.m_hash = 0;
		return;
	}
	g_SumoToolSlide.m_hash = hash;
	g_SumoToolSlide.m_tick = SeTickRate::g_simTick;
	g_SumoToolSlide.m_elapsed = 0.0f;
	g_SumoToolSlide.m_length = length;
	g_SumoToolSlide.m_from[0] = object->m_state.m_x;
	g_SumoToolSlide.m_from[1] = object->m_state.m_y;
	g_SumoToolSlide.m_to[0] = targetX;
	g_SumoToolSlide.m_to[1] = targetY;
	SeApp_AddFrameUpdate(&SumoToolSlide_FrameUpdate, 2);
}

void SumoToolFrame_Slide(float elapsed)
{
	if (g_SumoToolSlide.m_hash == 0)
	{
		return;
	}
	g_SumoToolSlide.m_tick = SeTickRate::g_simTick;
	g_SumoToolSlide.m_elapsed = elapsed;
	SumoToolSlide_Place(elapsed);
}

void SumoToolFrame_EndSlide()
{
	if (g_SumoToolSlide.m_hash != 0)
	{
		SumoToolSlide_Place(g_SumoToolSlide.m_length);
		g_SumoToolSlide.m_hash = 0;
	}
}

namespace
{
	struct SumoToolBetween
	{
		unsigned int m_hash;  // the object's, looked up before each use; 0: a free slot
		unsigned int m_from;
		unsigned int m_to;
		unsigned int m_tick;  // SeTickRate::g_simTick at the last update
		unsigned int m_span;  // the ticks from the update before (1 at every tick; 0: nothing to blend from)
		float m_last;
		float m_now;
		float m_shownFrame;  // the key frame a display frame left the object at
		unsigned int m_shown;  // a display frame moved it since the last update
	};
	const unsigned int kSumoToolBetweens = 16;
	SumoToolBetween g_SumoToolBetween_slots[kSumoToolBetweens];
	const float kSumoToolBetween_Jump = 0.25f;

	// the draw group's: each object between its last two updates' places. One not updated any more is put where its
	// last update had it, unless something else has moved it since, and let go.
	void SumoToolBetween_FrameUpdate()
	{
		if (SeTickRate::g_hudPerFrame == 0)
		{
			return;
		}
		for (unsigned int i = 0; i < kSumoToolBetweens; ++i)
		{
			SumoToolBetween& slot = g_SumoToolBetween_slots[i];
			if (slot.m_hash == 0)
			{
				continue;
			}
			CObjectEntry* const object = g_object_manager.GetSmObject(slot.m_hash);
			const unsigned int since = SeTickRate::g_simTick - slot.m_tick;
			if (object == 0 || since >= SeTickRate::TicksPerBaseTick())
			{
				if (object != 0 && slot.m_shown != 0 && object->m_animStart == object->m_animEnd && object->m_animFrame == slot.m_shownFrame)
				{
					object->SetObjectKeyframeByHash(slot.m_from, slot.m_to, slot.m_now, true);
				}
				slot.m_hash = 0;
				continue;
			}
			// (moved by something else since its last update or frame)
			if (slot.m_shown != 0 && (object->m_animStart != object->m_animEnd || object->m_animFrame != slot.m_shownFrame))
			{
				slot.m_hash = 0;
				continue;
			}
			if (slot.m_span == 0 || slot.m_last == slot.m_now)
			{
				continue;
			}
			float alpha = (static_cast<float>(since) + SeTickRate::g_frameAlpha) / static_cast<float>(slot.m_span);
			alpha = alpha > 1.0f ? 1.0f : alpha;
			object->SetObjectKeyframeByHash(slot.m_from, slot.m_to, slot.m_last + (slot.m_now - slot.m_last) * alpha, true);
			slot.m_shownFrame = object->m_animFrame;
			slot.m_shown = 1;
		}
	}
}

void SumoToolFrame_HoldBetween(unsigned int hash, unsigned int from, unsigned int to, float t)
{
	g_object_manager.SetObjectKeyframeByHash(hash, from, to, t, true);
	SumoToolBetween* slot = 0;
	for (unsigned int i = 0; i < kSumoToolBetweens; ++i)
	{
		SumoToolBetween& other = g_SumoToolBetween_slots[i];
		if (other.m_hash == hash)
		{
			slot = &other;
			break;
		}
		if (slot == 0 && other.m_hash == 0)
		{
			slot = &other;
		}
	}
	if (slot == 0)
	{
		return;
	}
	const unsigned int tick = SeTickRate::g_simTick;
	const bool follows = slot->m_hash == hash && slot->m_from == from && slot->m_to == to;
	if (!follows || slot->m_tick != tick)
	{
		const unsigned int span = tick - slot->m_tick;
		slot->m_last = slot->m_now;
		slot->m_span = follows && span <= SeTickRate::TicksPerBaseTick() ? span : 0;
	}
	if (!(fabsf(t - slot->m_last) <= kSumoToolBetween_Jump))
	{
		slot->m_span = 0;
	}
	slot->m_hash = hash;
	slot->m_from = from;
	slot->m_to = to;
	slot->m_tick = tick;
	slot->m_now = t;
	slot->m_shown = 0;
	SeApp_AddFrameUpdate(&SumoToolBetween_FrameUpdate, 3);
}

void SumoToolFrame_TrackHeld(unsigned int hash)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	const unsigned int tick = g_SumoToolFrame_tick;
	// the groups not handed over in the last two ticks, or gone, are dropped
	unsigned int kept = 0;
	for (unsigned int i = 0; i < g_SumoToolHeld_groupCount; ++i)
	{
		const SumoToolHeldGroup& group = g_SumoToolHeld_groups[i];
		if (tick - group.m_tick <= 1 && group.m_pObject != object &&
			g_object_manager.GetSmObject(group.m_hash) == group.m_pObject)
		{
			g_SumoToolHeld_groups[kept++] = group;
		}
	}
	g_SumoToolHeld_groupCount = kept;
	if (object != 0 && kept < kSumoToolHeldGroups)
	{
		SumoToolHeldGroup& group = g_SumoToolHeld_groups[g_SumoToolHeld_groupCount++];
		group.m_pObject = object;
		group.m_hash = hash;
		group.m_tick = tick;
	}
}

int EmSumoToolNode::HaveGlobalsBeenLoaded() const
{
	return m_globalsLoaded;
}

void EmSumoToolNode::FadeScreen(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, float time,
	eFaderOptions fader)
{
	g_Fader_length[fader] = time;
	g_Fader_start[fader] = g_Fader_current[fader].m_value;
	g_Fader_elapsed[fader] = 0.0f;
	g_Fader_target[fader].m_bytes[3] = alpha;
	g_Fader_target[fader].m_bytes[0] = red;
	g_Fader_target[fader].m_bytes[1] = green;
	g_Fader_target[fader].m_bytes[2] = blue;
	g_Fader_active[fader] = 1;
}

void EmSumoToolNode::ResetFade()
{
	g_Fader_current[0].m_value = 0;
	g_Fader_active[0] = 0;
	g_Fader_current[1].m_value = 0;
	g_Fader_active[1] = 0;
}

int EmSumoToolNode::IsFadeActive()
{
	if (g_Fader_active[0] == 0 && g_Fader_active[1] == 0)
	{
		return 0;
	}
	return 1;
}

// SetCurrentFadeState snaps a fader to a colour: no fade running, current = start = target.
void EmSumoToolNode::SetCurrentFadeState(unsigned int colour, unsigned int fader)
{
	g_Fader_length[fader] = 0.0f;
	g_Fader_elapsed[fader] = 0.0f;
	g_Fader_start[fader] = colour;
	g_Fader_target[fader].m_value = colour;
	g_Fader_current[fader].m_value = colour;
	g_Fader_active[fader] = 1;
}

template <typename T> void SiffLoader_RegisterChunkHandler(unsigned int id);    // SiffLoader.cpp
EmSumoToolNode::EmSumoToolNode()
{
	m_unknown98 = 0.0f;
	m_renders = 1;
	m_globalsLoaded = 0;
	SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	const SlTexture* const window = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
	const float width = static_cast<float>(window != 0 ? window->m_width : 1280);
	const float height = static_cast<float>(window != 0 ? window->m_height : 720);
	SmoToolRenderList& list = scenes->m_defaultLists;
	list.m_isOverlay = true;
	list.m_viewWidth = width;
	list.m_viewHeight = height;
	list.m_designHeight = height;
	list.m_designWidth = width;
	list.m_border = 0.0f;
	if (!g_EmSumoToolNode_chunksRegistered)
	{
		SiffLoader_RegisterChunkHandler<KeyFrameLoader>('MRFK');
		SiffLoader_RegisterChunkHandler<SceneLoader>('ENCS');
		SiffLoader_RegisterChunkHandler<ObjectLoader>('SJBO');
		SiffLoader_RegisterChunkHandler<FontLoader>('TNOF');
		SiffLoader_RegisterChunkHandler<TextLoader>('TXET');
		SiffLoader_RegisterChunkHandler<QuickLookupLoader>('ULKQ');
		g_EmSumoToolNode_chunksRegistered = true;
	}
	SiffLoader_RegisterChunkHandler<ST_CustomTextureLoader>('XETP');
}

EmSumoToolNode::~EmSumoToolNode()
{
	while (m_files.GetSize() > 0)
	{
		UnloadFile(m_files[0]);
	}
}

// the last reference to a file gone, it leaves the array (the last file takes its place)
void EmSumoToolNode::UnloadFile(SumoToolFile* file)
{
	if (file == 0)
	{
		return;
	}
	if (file->m_refCount > 0)
	{
		--file->m_refCount;
	}
	if (file->m_refCount != 0)
	{
		return;
	}
	const unsigned int count = m_files.GetSize();
	SumoToolFile** const data = m_files.m_ppItems;
	if (count != 0 && data == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		if (data[i] == file)
		{
			if (count == 0 || data != 0)
			{
				data[i] = data[count - 1];
				m_files[m_files.GetSize() - 1] = 0;
				--m_files.m_count;
			}
			return;
		}
	}
}

static unsigned int EmSumoToolNode_StepAnimations(EmSumoToolNode* sumoNode, float frames, float time);

// Not in the original: the draw group's step (g_SumoToolAnim_perFrame), at each display frame while the node
// updates
static void EmSumoToolNode_FrameUpdate()
{
	EmSumoToolNode* const node = g_SumoToolFrame_node;
	if (node == 0 || SeTickRate::g_hudPerFrame == 0 || g_SumoToolFrame_nodeUpdate + 1 != SeTickRate::g_slowUpdates)
	{
		return;
	}
	const float frames = g_SumoToolFrame_frames.Frame();
	const float time = g_SumoToolFrame_seconds.Frame();
	// (the held frames' shift goes by the 60 Hz update's frames: SumoToolHeld_Shift)
	const float tickFrames = g_SumoToolAnim_frames;
	const unsigned int playing = EmSumoToolNode_StepAnimations(node, frames, time);
	g_SumoToolAnim_frames = tickFrames;
	// (self test: the animations moved to the frame's time, as the "HUD at frame time" line counts them)
	if (frames > 0.0f)
	{
		SeTickRate::g_statHudAnimated += playing;
	}
	g_SumoToolAnim_perFrame = 1;
}

// Every active object updates with the frames this update stands for: the clock's forced steps, else
// its time at 60 frames a second. The faders go by the time.
void EmSumoToolNode::OnUpdate()
{
	// not in the original: needs no more than a slower tick (60 Hz): it only hands the tick's frames and seconds to the clocks
	// the display frames step the animations by (EmSumoToolNode_FrameUpdate)
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs == 0)
	{
		return;
	}
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	const float time = clock->m_time;
	float frames = static_cast<float>(static_cast<int>(clock->m_frameSteps));
	if (frames < 0.0f)
	{
		frames = time > 0.0f ? time * 60.0f : 0.0f;
	}
	// not in the original: the markers drawn at the frame's time read before the tick moves on (SumoToolFrame_ReadAll)
	SumoToolFrame_ReadAll();
	if (SeTickRate::g_hudPerFrame != 0)
	{
		// (the draw group: the steps at the display frames, EmSumoToolNode_FrameUpdate, after the HUD's)
		if (g_SumoToolFrame_node != this || g_SumoToolFrame_nodeUpdate + 1 != SeTickRate::g_slowUpdates)
		{
			g_SumoToolFrame_node = this;
			g_SumoToolFrame_frames.Reset();
			g_SumoToolFrame_seconds.Reset();
		}
		g_SumoToolFrame_frames.Tick(frames);
		g_SumoToolFrame_seconds.Tick(time);
		g_SumoToolFrame_nodeUpdate = SeTickRate::g_slowUpdates;
		g_SumoToolAnim_frames = frames;
		SeApp_AddFrameUpdate(&EmSumoToolNode_FrameUpdate, 1);
	}
	else
	{
		EmSumoToolNode_StepAnimations(this, frames, time);
		g_SumoToolAnim_perFrame = 0;
	}
	++g_SumoToolFrame_tick;
}

// The animations' and faders' step (the original's update): by frames (60 Hz frames) and time (seconds). Returns
// the animations that were playing.
static unsigned int EmSumoToolNode_StepAnimations(EmSumoToolNode* sumoNode, float frames, float time)
{
	unsigned int playingCount = 0;
	const SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	// not in the original: the animations that end at this update are listed (SumoToolAnim_Apply)
	g_SumoToolAnimEnded_count = 0;
	g_SumoToolAnimEnded_tick = g_SumoToolFrame_tick;
	for (CObjectEntry::ActiveListNode* node = scenes->m_activeList.m_pHead; node != 0; )
	{
		CObjectEntry::ActiveListNode* const next = node->m_pNext;
		CObjectEntry* const object = node->m_pObject;
		const bool playing = static_cast<unsigned char>(object->m_animating) != 0 && object->m_animStart != object->m_animEnd;
		const float before = object->m_animFrame;
		playingCount += playing ? 1u : 0u;
		object->Update(frames);
		if (playing && static_cast<unsigned char>(object->m_animating) == 0 && object->m_animFrame == object->m_animEnd && before != object->m_animEnd)
		{
			if (g_SumoToolAnimEnded_count < kSumoToolAnimEnded)
			{
				const SumoToolAnimEnded ended = { object, object->m_animStart, object->m_animEnd, before };
				g_SumoToolAnimEnded[g_SumoToolAnimEnded_count++] = ended;
			}
		}
		node = next;
	}
	sumoNode->UpdateFader(time);
	g_SumoToolAnim_frames = frames;
	return playingCount;
}

void EmSumoToolNode::UpdateFader(float time)
{
	for (int i = 0; i < 2; ++i)
	{
		if (g_Fader_active[i] == 0)
		{
			continue;
		}
		float elapsed;
		if (g_Fader_elapsed[i] > g_Fader_length[i])
		{
			elapsed = g_Fader_length[i];
			g_Fader_active[i] = 0;
		}
		else
		{
			elapsed = g_Fader_elapsed[i] + time;
		}
		g_Fader_elapsed[i] = elapsed;
		const float t = g_Fader_elapsed[i] / g_Fader_length[i] < 0.0f ? 0.0f : (g_Fader_elapsed[i] / g_Fader_length[i] > 1.0f ? 1.0f : g_Fader_elapsed[i] / g_Fader_length[i]);
		g_Fader_current[i].m_value = g_Fader_start[i];
		SlColour_Lerp(g_Fader_current[i].m_bytes, g_Fader_target[i].m_bytes, t);
	}
}

// A rectangle of two triangles from the debug position and colour material
void RenderRect(float left, float top, float right, float bottom, unsigned int colour)
{
	SlPrimPacket_PosCol packet;
	if (!SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColBuffer(g_SeMaterialManager_DebugPosColMaterial.Get(), SlPrimitiveType_TriangleList, 6, 4, packet, 1, 0, 0))
	{
		return;
	}
	packet.m_pVertices[0].m_position[0] = left;
	packet.m_pVertices[0].m_position[1] = top;
	packet.m_pVertices[0].m_position[2] = 0.0f;
	packet.m_pVertices[0].m_colour = colour;
	packet.m_pVertices[1].m_position[0] = right;
	packet.m_pVertices[1].m_position[1] = top;
	packet.m_pVertices[1].m_position[2] = 0.0f;
	packet.m_pVertices[1].m_colour = colour;
	packet.m_pVertices[2].m_position[0] = right;
	packet.m_pVertices[2].m_position[1] = bottom;
	packet.m_pVertices[2].m_position[2] = 0.0f;
	packet.m_pVertices[2].m_colour = colour;
	packet.m_pVertices[3].m_position[0] = left;
	packet.m_pVertices[3].m_position[1] = bottom;
	packet.m_pVertices[3].m_position[2] = 0.0f;
	packet.m_pVertices[3].m_colour = colour;
	packet.m_pIndices[0] = packet.m_baseVertex;
	packet.m_pIndices[1] = packet.m_baseVertex + 1;
	packet.m_pIndices[2] = packet.m_baseVertex + 2;
	packet.m_pIndices[3] = packet.m_baseVertex;
	packet.m_pIndices[4] = packet.m_baseVertex + 2;
	packet.m_pIndices[5] = packet.m_baseVertex + 3;
}

int EmSumoToolNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// a draw inside another (the HUD node's own, or a nested BeginDraw) leaves the outer one's shift in place
static unsigned int g_SumoToolFrame_drawDepth = 0;
static SumoToolFrame_DrawHook g_SumoToolFrame_drawHook = 0;

void SumoToolFrame_SetDrawHook(SumoToolFrame_DrawHook hook)
{
	g_SumoToolFrame_drawHook = hook;
}

void SumoToolAnim_Forget(const CObjectEntry* object)
{
	for (unsigned int i = 0; i < g_SumoToolAnimEnded_count; ++i)
	{
		if (g_SumoToolAnimEnded[i].m_pObject == object)
		{
			g_SumoToolAnimEnded[i].m_pObject = 0;
		}
	}
}

void SumoToolFrame_BeginDraw()
{
	if (g_SumoToolFrame_drawDepth++ != 0)
	{
		return;
	}
	SumoToolAnim_Apply(SumoToolAnim_Shift(), SumoToolHeld_Shift());
	SumoToolFrame_Apply();
	if (g_SumoToolFrame_drawHook != 0)
	{
		g_SumoToolFrame_drawHook(true);
	}
}

void SumoToolFrame_EndDraw()
{
	if (g_SumoToolFrame_drawDepth == 0 || --g_SumoToolFrame_drawDepth != 0)
	{
		return;
	}
	if (g_SumoToolFrame_drawHook != 0)
	{
		g_SumoToolFrame_drawHook(false);
	}
	SumoToolFrame_Restore();
	SumoToolAnim_Restore();
}

void EmSumoToolNode::RenderFader(eFaderOptions fader)
{
	if (g_Fader_current[fader].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[fader].m_value);
	}
}

void EmSumoToolNode::OnRender()
{
	if (m_renders == 0 || (SeWindowManager::ms_pActiveWindow->m_flags & 0x800) == 0)
	{
		return;
	}
	g_SceneManager.m_currentListId = 0;
	const float shift = SumoToolAnim_Shift();
	SumoToolFader_Apply(shift / static_cast<float>(SeTickRate::kBaseRate));
	if (g_Fader_current[1].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[1].m_value);
	}
	SumoToolFrame_BeginDraw();
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RenderBGScenes();
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RenderScenes();
	SumoToolFrame_EndDraw();
	if (g_Fader_current[0].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[0].m_value);
	}
	SumoToolFader_Restore();
}

void EmSumoToolNode::OnRenderDeferred()
{
}
