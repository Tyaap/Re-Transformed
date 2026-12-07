// The engine node that updates and draws the Sumo Tool (2D) scenes and the two full screen
// faders (0 over everything, 1 under the 2D scenes). Per fader there are static values: the
// colour shown now, the colour the fade started from and the colour it goes to (r, g, b, a
// bytes), the fade's length and elapsed time and "active".
//
// The g_Fader_* names are descriptive.
#include "EmSumoToolNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"

#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "SeRender/Common/SePrimManager.h"

#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "ATG/SumoLibraries/Sdk/SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlCore/Common/SlColour.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeMaterial.h"

// a colour as r, g, b, a bytes
union FaderColour
{
	unsigned int m_value;
	unsigned char m_bytes[4];
};

FaderColour g_Fader_current[2];            // 0x00EC1F58
FaderColour g_Fader_target[2];             // 0x00EC1F60
unsigned int g_Fader_start[2];               // 0x00EC1F68
int g_Fader_active[2];                       // 0x00E9A974
float g_Fader_length[2];                     // 0x00E9A97C
float g_Fader_elapsed[2];                    // 0x00E9A984

int EmSumoToolNode::HaveGlobalsBeenLoaded() const
{
	return m_globalsLoaded;
}

void EmSumoToolNode::FadeScreen(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, float time,
	::eFaderOptions fader)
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

class KeyFrameLoader;
class SceneLoader;
class ObjectLoader;
class FontLoader;
class TextLoader;
class QuickLookupLoader;
class ST_CustomTextureLoader;
template <typename T> void SiffLoader_RegisterChunkHandler(unsigned int id);    // SiffLoader.cpp
void RenderRect(float left, float top, float right, float bottom, unsigned int colour);  // 0x0049DB20
bool g_EmSumoToolNode_chunksRegistered;                              // 0x00EEC470

EmSumoToolNode::EmSumoToolNode()
{
	m_unknown98 = 0.0f;
	m_renders = 1;
	m_globalsLoaded = 0;
	SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	const SlTexture* const window = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
	const float width = static_cast<float>(window != 0 ? window->m_width : 0x500);
	const float height = static_cast<float>(window != 0 ? window->m_height : 0x2D0);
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
	const SceneManager* const scenes = static_cast<const SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	for (CObjectEntry::ActiveListNode* node = scenes->m_activeList.m_pHead; node != 0; )
	{
		CObjectEntry::ActiveListNode* const next = node->m_pNext;
		node->m_pObject->Update(frames);
		node = next;
	}
	UpdateFader(time);
}

void EmSumoToolNode::UpdateFader(float time)
{
	float zero = 0.0f;
	float one = 1.0f;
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
		const float ratio = g_Fader_elapsed[i] / g_Fader_length[i];
		const float t = zero > ratio ? zero : (ratio > one ? one : ratio);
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

void EmSumoToolNode::RenderFader(::eFaderOptions fader)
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
	if (g_Fader_current[1].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[1].m_value);
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderBGScenes();
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->RenderScenes();
	if (g_Fader_current[0].m_bytes[3] != 0)
	{
		RenderRect(0.0f, 0.0f, 1000.0f, 1000.0f, g_Fader_current[0].m_value);
	}
}

void EmSumoToolNode::OnRenderDeferred()
{
}
