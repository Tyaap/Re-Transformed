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

FaderColour EmSumoToolNode::m_CurrentFadeColour[2];  // 0x00EC1F58
FaderColour EmSumoToolNode::m_EndFadeColor[2];  // 0x00EC1F60
unsigned int EmSumoToolNode::m_StartFadeColour[2];  // 0x00EC1F68
int EmSumoToolNode::m_bFadeActive[2];  // 0x00E9A974
float EmSumoToolNode::m_fFadeDuration[2];  // 0x00E9A97C
float EmSumoToolNode::m_fCurrentFadeTime[2];  // 0x00E9A984
bool g_EmSumoToolNode_chunksRegistered;  // 0x00EEC470

// Not in the original: the draw group: the animations and faders (the menus', the HUD's) step
// at each display frame by the time it shows (EmSumoToolNode_FrameUpdate: the frames and the seconds the node's updates
// hand over at the ticks).
namespace
{
	EmSumoToolNode* g_SumoToolFrame_node = 0;
	SeTickRate::FrameClock g_SumoToolFrame_frames;
	SeTickRate::FrameClock g_SumoToolFrame_seconds;
}

void SumoTool_ShowBesideArea(unsigned int hash)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object != 0)
	{
		object->m_besideArea = true;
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
		if (g_SumoToolSlide.m_hash == 0 || g_SumoToolSlide.m_tick != SeTickRate::g_simTick)
		{
			return;
		}
		SumoToolSlide_Place(g_SumoToolSlide.m_elapsed - (1.0f - SeTickRate::g_frameAlpha) * SeTickRate::Dt());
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

int EmSumoToolNode::HaveGlobalsBeenLoaded() const
{
	return m_globalsLoaded;
}

void EmSumoToolNode::FadeScreen(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, float time,
	eFaderOptions fader)
{
	m_fFadeDuration[fader] = time;
	m_StartFadeColour[fader] = m_CurrentFadeColour[fader].m_value;
	m_fCurrentFadeTime[fader] = 0.0f;
	m_EndFadeColor[fader].m_bytes[3] = alpha;
	m_EndFadeColor[fader].m_bytes[0] = red;
	m_EndFadeColor[fader].m_bytes[1] = green;
	m_EndFadeColor[fader].m_bytes[2] = blue;
	m_bFadeActive[fader] = 1;
}

void EmSumoToolNode::ResetFade()
{
	m_CurrentFadeColour[0].m_value = 0;
	m_bFadeActive[0] = 0;
	m_CurrentFadeColour[1].m_value = 0;
	m_bFadeActive[1] = 0;
}

int EmSumoToolNode::IsFadeActive()
{
	if (m_bFadeActive[0] == 0 && m_bFadeActive[1] == 0)
	{
		return 0;
	}
	return 1;
}

// SetCurrentFadeState snaps a fader to a colour: no fade running, current = start = target.
void EmSumoToolNode::SetCurrentFadeState(unsigned int colour, unsigned int fader)
{
	m_fFadeDuration[fader] = 0.0f;
	m_fCurrentFadeTime[fader] = 0.0f;
	m_StartFadeColour[fader] = colour;
	m_EndFadeColor[fader].m_value = colour;
	m_CurrentFadeColour[fader].m_value = colour;
	m_bFadeActive[fader] = 1;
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

// Not in the original: the draw group's step, at each display frame while the node updates
static void EmSumoToolNode_FrameUpdate()
{
	EmSumoToolNode* const node = g_SumoToolFrame_node;
	if (node == 0 || !g_SumoToolFrame_frames.InFrame())
	{
		return;
	}
	const float frames = g_SumoToolFrame_frames.Frame();
	const float time = g_SumoToolFrame_seconds.Frame();
	const unsigned int playing = EmSumoToolNode_StepAnimations(node, frames, time);
	// (self test)
	SeTickRate::g_statHudAnimated += frames > 0.0f ? playing : 0;
}

// Every active object updates with the frames this update stands for: the clock's forced steps, else
// its time at 60 frames a second. The faders go by the time.
void EmSumoToolNode::OnUpdate()
{
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	// (not in the original: the tick's frames and seconds go to the clocks the display frames step the animations by)
	const float time = clock->m_time;
	// (the clock's forced steps are ticks here)
	const int steps = static_cast<int>(clock->m_frameSteps);
	const float frames = steps >= 0 ? static_cast<float>(steps) * SeTickRate::Dt() * 60.0f : (time > 0.0f ? time * 60.0f : 0.0f);
	if (g_SumoToolFrame_node != this || !g_SumoToolFrame_frames.Runs())
	{
		g_SumoToolFrame_node = this;
		g_SumoToolFrame_frames.Reset();
		g_SumoToolFrame_seconds.Reset();
	}
	g_SumoToolFrame_frames.Tick(frames);
	g_SumoToolFrame_seconds.Tick(time);
	SeApp_AddFrameUpdate(&EmSumoToolNode_FrameUpdate, 1);
}

// The animations' and faders' step (the original's update): by frames (60 Hz frames) and time (seconds). Returns
// the animations that were playing.
static unsigned int EmSumoToolNode_StepAnimations(EmSumoToolNode* sumoNode, float frames, float time)
{
	unsigned int playingCount = 0;
	const SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	for (CObjectEntry::ActiveListNode* node = scenes->m_activeList.m_pHead; node != 0; )
	{
		CObjectEntry::ActiveListNode* const next = node->m_pNext;
		CObjectEntry* const object = node->m_pObject;
		playingCount += static_cast<unsigned char>(object->m_animating) != 0 && object->m_animStart != object->m_animEnd ? 1u : 0u;
		object->Update(frames);
		node = next;
	}
	sumoNode->UpdateFader(time);
	return playingCount;
}

void EmSumoToolNode::UpdateFader(float time)
{
	for (int i = 0; i < 2; ++i)
	{
		if (m_bFadeActive[i] == 0)
		{
			continue;
		}
		float elapsed;
		if (m_fCurrentFadeTime[i] > m_fFadeDuration[i])
		{
			elapsed = m_fFadeDuration[i];
			m_bFadeActive[i] = 0;
		}
		else
		{
			elapsed = m_fCurrentFadeTime[i] + time;
		}
		m_fCurrentFadeTime[i] = elapsed;
		const float t = m_fCurrentFadeTime[i] / m_fFadeDuration[i] < 0.0f ? 0.0f : (m_fCurrentFadeTime[i] / m_fFadeDuration[i] > 1.0f ? 1.0f
			: m_fCurrentFadeTime[i] / m_fFadeDuration[i]);
		m_CurrentFadeColour[i].m_value = m_StartFadeColour[i];
		SlColour_Lerp(m_CurrentFadeColour[i].m_bytes, m_EndFadeColor[i].m_bytes, t);
	}
}

// A rectangle of two triangles from the debug position and colour material
void RenderRect(float left, float top, float right, float bottom, unsigned int colour)
{
	SlPrimPacket_PosCol packet;
	if (!SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColBuffer(SeMaterialManager::m_pDebug_PosColMaterialDef.Get(), SlPrimitiveType_TriangleList, 6, 4, packet, 1, 0, 0))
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

// (ST_FramePositions.h)
static unsigned int g_SumoToolFrame_drawDepth = 0;
static SumoToolFrame_DrawHook g_SumoToolFrame_drawHook = 0;

void SumoToolFrame_SetDrawHook(SumoToolFrame_DrawHook hook)
{
	g_SumoToolFrame_drawHook = hook;
}

void SumoToolFrame_BeginDraw()
{
	if (g_SumoToolFrame_drawDepth++ != 0)
	{
		return;
	}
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
}

void EmSumoToolNode::RenderFader(eFaderOptions fader)
{
	if (m_CurrentFadeColour[fader].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, m_CurrentFadeColour[fader].m_value);
	}
}

void EmSumoToolNode::OnRender()
{
	if (m_renders == 0 || SeWindowManager::ms_pActiveWindow->m_bRenderSumoTool == 0)
	{
		return;
	}
	g_scene_manager.m_currentListId = 0;
	if (m_CurrentFadeColour[1].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, m_CurrentFadeColour[1].m_value);
	}
	SumoToolFrame_BeginDraw();
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RenderBGScenes();
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RenderScenes();
	SumoToolFrame_EndDraw();
	if (m_CurrentFadeColour[0].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, m_CurrentFadeColour[0].m_value);
	}
}

void EmSumoToolNode::OnRenderDeferred()
{
}
