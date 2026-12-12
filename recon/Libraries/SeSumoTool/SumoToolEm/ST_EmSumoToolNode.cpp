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
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include <math.h>
#include <stdlib.h>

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
// frame after the tick), that state and the one a tick before it.
namespace
{
	struct SumoToolFrameSlot
	{
		CObjectEntry* m_pObject;
		unsigned int m_trackedTick;
		unsigned int m_readTick;
		unsigned int m_parts;
		// x, y, rotation, scale x, scale y
		float m_now[5];
		float m_last[5];
		float m_saved[5];
		unsigned int m_moved;
	};
	const unsigned int kSumoToolFrameValues = 5;
	const unsigned int kSumoToolFrameSlots = 128;  // the name tags, arrows and markers, and the mini map's 26 icons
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

	int SumoToolFrame_Off()
	{
		static const int off = getenv("SART_NOHUDFRAME") != 0 && getenv("SART_NOHUDFRAME")[0] == '1' ? 1 : 0;
		return off;
	}

	// Before the HUD is drawn: each marker tracked in the newest tick (its state read on the first frame after the
	// tick) moved (turned, scaled) by its change over the last tick times the frame's offset from the tick, and its
	// transforms remade. A part that jumped is held; a turn is taken the short way round.
	void SumoToolFrame_Apply()
	{
		const float offset = SeTickRate::g_frameOffset;
		const float shift = (offset < -0.034f ? -0.034f : (offset > 0.034f ? 0.034f : offset)) * 60.0f;
		for (unsigned int i = 0; i < kSumoToolFrameSlots; ++i)
		{
			SumoToolFrameSlot& slot = g_SumoToolFrame_slots[i];
			slot.m_moved = 0;
			if (slot.m_pObject == 0 || slot.m_trackedTick != g_SumoToolFrame_tracked)
			{
				continue;
			}
			CurrentKeyFrameState& state = slot.m_pObject->m_state;
			if (slot.m_readTick != slot.m_trackedTick)
			{
				const unsigned int follows = slot.m_readTick + 1 == slot.m_trackedTick;
				float now[kSumoToolFrameValues];
				SumoToolFrame_Read(state, now);
				for (unsigned int v = 0; v < kSumoToolFrameValues; ++v)
				{
					slot.m_last[v] = follows != 0 ? slot.m_now[v] : now[v];
					slot.m_now[v] = now[v];
				}
				slot.m_readTick = slot.m_trackedTick;
			}
			if (shift == 0.0f)
			{
				continue;
			}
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
			if ((slot.m_parts & SumoToolFrame_Position) != 0 && (d[0] != 0.0f || d[1] != 0.0f)
				&& fabsf(d[0]) <= kSumoToolFrame_Jump && fabsf(d[1]) <= kSumoToolFrame_Jump)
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
	const unsigned int kSumoToolAnimSlots = 512;
	SumoToolAnimSlot g_SumoToolAnim_slots[kSumoToolAnimSlots];
	unsigned int g_SumoToolAnim_count = 0;
	float g_SumoToolAnim_frames = 0.0f;  // the frames the last update moved the animations on (none: the clock stood)
	unsigned int g_SumoToolFader_saved = 0;
	unsigned int g_SumoToolFader_values[2];

	// the frame's offset from the tick, in 60 Hz frames (0: not uncapped, switched off, or the clock stood)
	float SumoToolAnim_Shift()
	{
		if (SeTickRate::g_uncapped == 0 || SumoToolFrame_Off() != 0 || g_SumoToolAnim_frames <= 0.0f)
		{
			return 0.0f;
		}
		const float offset = SeTickRate::g_frameOffset;
		return (offset < -0.034f ? -0.034f : (offset > 0.034f ? 0.034f : offset)) * 60.0f;
	}

	void SumoToolAnim_Apply(float shift)
	{
		g_SumoToolAnim_count = 0;
		if (shift == 0.0f)
		{
			return;
		}
		const SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		for (CObjectEntry::ActiveListNode* node = scenes->m_activeList.m_pHead; node != 0; node = node->m_pNext)
		{
			CObjectEntry* const object = node->m_pObject;
			const float start = object->m_animStart;
			const float end = object->m_animEnd;
			// as CObjectEntry::Update moves it; a one-frame range is left to the ticks
			if (static_cast<unsigned char>(object->m_animating) == 0 || static_cast<unsigned char>(object->m_pScene->m_paused) != 0
				|| static_cast<unsigned char>(object->m_locked) != 0 || object->m_paused || start == end)
			{
				continue;
			}
			if (g_SumoToolAnim_count == kSumoToolAnimSlots)
			{
				break;
			}
			const float low = start < end ? start : end;
			const float high = start < end ? end : start;
			float frame = object->m_animFrame + (end < start ? -shift : shift);
			frame = frame < low ? low : (frame > high ? high : frame);
			if (frame == object->m_animFrame)
			{
				continue;
			}
			SumoToolAnimSlot& slot = g_SumoToolAnim_slots[g_SumoToolAnim_count++];
			slot.m_pObject = object;
			slot.m_state = object->m_state;
			slot.m_frame = object->m_animFrame;
			slot.m_layer = object->m_layer;
			object->m_animFrame = frame;
			object->GetKeyframeProperties();
			++SeTickRate::g_statHudAnimated;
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

void SumoToolFrame_Track(unsigned int hash, unsigned int parts)
{
	if (SeTickRate::g_uncapped == 0 || SumoToolFrame_Off() != 0)
	{
		return;
	}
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
		free->m_trackedTick = g_SumoToolFrame_tick;
		free->m_parts = parts;
		free->m_readTick = 0;
		free->m_moved = 0;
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

// Every active object updates with the frames this update stands for: the clock's forced steps, else
// its time at 60 frames a second. The faders go by the time.
void EmSumoToolNode::OnUpdate()
{
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	const float time = clock->m_time;
	float frames = static_cast<float>(static_cast<int>(clock->m_frameSteps));
	if (frames < 0.0f)
	{
		frames = time > 0.0f ? time * 60.0f : 0.0f;
	}
	const SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	for (CObjectEntry::ActiveListNode* node = scenes->m_activeList.m_pHead; node != 0; )
	{
		CObjectEntry::ActiveListNode* const next = node->m_pNext;
		node->m_pObject->Update(frames);
		node = next;
	}
	UpdateFader(time);
	g_SumoToolAnim_frames = frames;
	++g_SumoToolFrame_tick;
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
	SumoToolFader_Apply(shift * (1.0f / 60.0f));
	if (g_Fader_current[1].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[1].m_value);
	}
	SumoToolAnim_Apply(shift);
	SumoToolFrame_Apply();
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RenderBGScenes();
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RenderScenes();
	SumoToolFrame_Restore();
	SumoToolAnim_Restore();
	if (g_Fader_current[0].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[0].m_value);
	}
	SumoToolFader_Restore();
}

void EmSumoToolNode::OnRenderDeferred()
{
}
