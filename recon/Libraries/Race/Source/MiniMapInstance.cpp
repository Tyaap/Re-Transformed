#include "MiniMapInstance.h"
#include "GameDatabase.h"
#include "HUDSetup.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "World.h"
#include "InstanceNode.h"
#include "MiniMapManager.h"
#include "Libraries/Race/Source/RacingGame/MiniMapTrackGen_Full.h"
#include "SceneTask.h"
#include "SuMTRand.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeTexture.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/WeaponCamera.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Mine.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_RCHomingMissile.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Rocket.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "JumboMapHUD.h"
#include "SeRender/Common/SePrimManager.h"
#include "SeRender/Common/SeMaterial.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "SecondaryScreenManager.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeTextureManager.h"
#include "GameConfig.h"
#include "WeaponEffect_IceCannon.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "StateMachine.h"
#include "BehaviourRespot.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "SeCore/Common/SeTickRate.h"

namespace MiniMap
{
	void LookAtMatrix(SlSimdMath::SlMatrix4& out, const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target,
		const SlSimdMath::SlVector4& up);  // MiniMapCamera.cpp
}

namespace
{
	// not in the original: the mini map camera follows the player at each update (once a 60 Hz tick originally), so
	// the map (and its icons) stepped against the blended cars. Each update sends the camera's eye, target and up (with
	// its tick) to the scene task, which keeps their speeds and draws the track with the look-at moved on by the
	// frame's offset from that update. A move of over 5 m (or a turn of the up of over 0.5) in a 60 Hz tick is a jump
	// (a respot): no speed.
	struct MiniMapFrameView
	{
		float m_values[3][4];
		unsigned int m_tick; // SeTickRate::g_simTick
	};

	// the camera's eye, target and up at the tick, and their speeds since the last (a move of over 5 m, or a turn of the
	// up of over 0.5, is a jump: no speed)
	void MiniMap_TakeFrameView(const MiniMapFrameView& frame, SlSimdMath::SlVector4* values, SlSimdMath::SlVector4* rates, unsigned int& set,
		unsigned int& lastTick)
	{
		// the time since the last view, and the jump limits for it (a 60 Hz tick's, scaled to its length)
		const unsigned int ticks = frame.m_tick - lastTick;
		const float dt = static_cast<float>(ticks) / static_cast<float>(SeTickRate::g_rate);
		const float share = static_cast<float>(ticks) / static_cast<float>(SeTickRate::TicksPerBaseTick());
		const float scale = share * share;
		float moved[3] = { 0.0f, 0.0f, 0.0f };
		for (int i = 0; i < 3; ++i)
		{
			const float* const old = &values[i].X();
			const float dx = frame.m_values[i][0] - old[0];
			const float dy = frame.m_values[i][1] - old[1];
			const float dz = frame.m_values[i][2] - old[2];
			moved[i] = dx * dx + dy * dy + dz * dz;
		}
		const bool still = set == 0 || ticks == 0 || moved[0] > 25.0f * scale || moved[1] > 25.0f * scale || moved[2] > 0.25f * scale;
		for (int i = 0; i < 3; ++i)
		{
			float* const old = &values[i].X();
			float* const rate = &rates[i].X();
			for (int c = 0; c < 3; ++c)
			{
				rate[c] = still ? 0.0f : (frame.m_values[i][c] - old[c]) / dt;
				old[c] = frame.m_values[i][c];
			}
			rate[3] = 0.0f;
			old[3] = frame.m_values[i][3];
		}
		set = 1;
		lastTick = frame.m_tick;
	}

	// the same on the main thread, for the HUD's icons at a display frame (MiniMap_FrameViewMatrix)
	SlSimdMath::SlVector4 g_MiniMap_frameValues[3];
	SlSimdMath::SlVector4 g_MiniMap_frameRates[3];
	unsigned int g_MiniMap_frameSet = 0;
	unsigned int g_MiniMap_frameTick = 0;  // SeTickRate::g_simTick when taken
}

// Not in the original: the mini map's view as the display frame draws the map (the tick's look-at moved on by the
// frame's offset from the tick, as SceneTask::Process does); false before the map has sent a view or once it stops
bool MiniMap_FrameViewMatrix(SlSimdMath::SlMatrix4& view)
{
	if (g_MiniMap_frameSet == 0 || SeTickRate::g_simTick - g_MiniMap_frameTick > 2 * SeTickRate::TicksPerBaseTick())
	{
		return false;
	}
	const float offset = SeTickRate::ClampFrameOffset(SeTickRate::FrameOffsetSinceOnMain(g_MiniMap_frameTick));
	SlSimdMath::SlVector4 moved[3];
	for (int i = 0; i < 3; ++i)
	{
		(SlSimdMath::SlVec(g_MiniMap_frameRates[i]) * SlSimdMath::SlVec::Splat(offset) + SlSimdMath::SlVec(g_MiniMap_frameValues[i])).Store(moved[i]);
	}
	MiniMap::LookAtMatrix(view, moved[0], moved[1], moved[2]);
	return true;
}

class SlSceneManager;

namespace
{
	const unsigned int kTrackGenAlignment = 16;

	const unsigned int kConstants_Buffer = 1;
}

SE_RTTI* MiniMap::InstanceNode::GetSE_RTTI() const
{
	return &MiniMap::InstanceNode::m_SE_RTTI;
}

SE_RTTI* MiniMap::InstanceNode::GetSE_RTTIPtr() const
{
	return &MiniMap::InstanceNode::m_SE_RTTI;
}

int MiniMap::InstanceNode::GetManagerListVisible()
{
	return MiniMap::InstanceNode::m_SE_RTTI.m_managerListVisible;
}

unsigned int MiniMap::InstanceNode::GetMetaFileSerialise() const
{
	return MiniMap::InstanceNode::m_SE_RTTI.m_metaFileSerialise;
}

void MiniMap::InstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	MiniMap::InstanceNode::m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* MiniMap::InstanceNode::GetManager() const
{
	SeManagerBase** const handle = MiniMap::InstanceNode::m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// the generator goes, then the render data on the render thread
int MiniMap::InstanceNode::OnScheduledForDeletion()
{
	MiniMap::MiniMapTrackGen_Full* const generator = m_pTrackGen;
	if (generator != 0)
	{
		delete generator;
	}
	m_pTrackGen = 0;
	SlRenderer::AddRenderTask(this, &InstanceNode::RenderTask_Delete, 0, 0);
	return SeInstanceNode::OnScheduledForDeletion();
}

void MiniMap::InstanceNode::RemoveRenderTask()
{
	SlRenderer::AddRenderTask(this, &InstanceNode::RenderTask_Remove, 0, 0);
}

// the render data is made on the render thread; outside the finale the track meshes are
// generated here; the node is not updated
int MiniMap::InstanceNode::OnCreate()
{
	SlRenderer::AddRenderTask(this, &InstanceNode::RenderTask_Create, 0, 0);
	const int isFinale = RaceHandler::m_pWorld->m_pMiniMapManager->m_isFinale;
	m_isFinale = isFinale;
	if (isFinale == 0)
	{
		MiniMap::MiniMapTrackGen_Full* const generator = new (kTrackGenAlignment) MiniMap::MiniMapTrackGen_Full();
		m_pTrackGen = generator;
		if (generator != 0)
		{
			generator->CreateMeshes();
		}
	}
	m_pSetup = &GameDatabase::m_HUDSetup->m_miniMap;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// Class ids of the scene tasks. Is compares an id with
// the class's own and then with its base's.
int MiniMap::SceneTask::Id() const
{
	return MiniMap::SceneTask::ClassId();
}

int MiniMap::SceneTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(MiniMap::SceneTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

MiniMap::InstanceNode::InstanceNode()
{
	m_ready = 0;
	m_pTrackGen = 0;
	m_pSetup = 0;
	m_pPlayer = 0;
	m_isFinale = 0;
}

// The render side. The node's scene task (a scene library reference) is made on the render thread (RenderTask_Create): it
// gets the track mesh generator and the HUD setup's mini map block, creates its render objects and joins the mini map
// window's user task list (RenderTask_Add, once, while it is not in; a node with flag 0x100000 shows it at once). The
// window and the map texture node belong to the mini map manager of the world. OnUpdate keeps the task's view and
// projection equal to the manager's while the game runs.
// The scene task draws with one material whose constant buffer (locked, with its write flag) takes: the map offset, the
// colour, the colour add and more colour terms (the HUD block's values, the track alpha). The track primitives (a count
// of them) follow the racing line sections of the generator's navigation data (0x60 bytes each; bit 0 marks a highlighted
// section); the background quad is kept.
void MiniMap::InstanceNode::OnUpdate()
{
	if (m_pTrackGen != 0)
	{
		MiniMap::MiniMapTrackGen_Full* const generator = m_pTrackGen;
		generator->m_pPlayer = m_pPlayer;
		m_pTrackGen->Update();
	}
	if (m_ready != 0 && m_task.Get() != 0 && RaceHandler::IsGameStopped() == 0)
	{
		m_task->m_view = RaceHandler::m_pWorld->m_pMiniMapManager->m_camera.m_view;
		m_task->m_projection = RaceHandler::m_pWorld->m_pMiniMapManager->m_camera.m_projection;
		const SlCameraInfo& info = RaceHandler::m_pWorld->m_pMiniMapManager->m_camera.m_info;
		MiniMapFrameView frame;
		memcpy(frame.m_values[0], &info.m_position, sizeof(frame.m_values[0]));
		memcpy(frame.m_values[1], &info.m_lookAt, sizeof(frame.m_values[1]));
		memcpy(frame.m_values[2], &info.m_up, sizeof(frame.m_values[2]));
		frame.m_tick = SeTickRate::g_simTick;
		SlRenderer::AddRenderTask(this, &InstanceNode::RenderTask_FrameView, &frame, sizeof(frame));
		if (g_MiniMap_frameTick != frame.m_tick || g_MiniMap_frameSet == 0)
		{
			MiniMap_TakeFrameView(frame, g_MiniMap_frameValues, g_MiniMap_frameRates, g_MiniMap_frameSet, g_MiniMap_frameTick);
		}
	}
}

// not in the original: the camera's eye, target and up at this tick, and their speeds since the last (render thread)
void MiniMap::InstanceNode::RenderTask_FrameView(SlRenderContext&, void* data)
{
	MiniMap::SceneTask* const task = m_task.Get();
	if (task == 0)
	{
		return;
	}
	MiniMap_TakeFrameView(*static_cast<const MiniMapFrameView*>(data), task->m_frameValues, task->m_frameRates, task->m_frameSet, task->m_frameTick);
}

void MiniMap::InstanceNode::OnActivateRender()
{
	MiniMap::SceneTask* const task = m_task.Get();
	if (task != 0)
	{
		task->m_enabled = m_ready;
	}
}

void MiniMap::SceneTask::SetMapConstants(float* constants)
{
	static const SlSimdConst::Vec4 kWhite = { { 1.0f, 1.0f, 1.0f, 1.0f } };
	static const SlSimdConst::Vec4 kGreen = { { 0.0f, 1.0f, 0.0f, 1.0f } };
	const MiniMapSetupRecord* const setup = m_pSetup;
	constants[0] = setup->m_trackRadiusMin;
	constants[1] = setup->m_trackRadiusMax;
	const SlSimdMath::SlVector4 white = SlSimdMath::SlVec(kWhite.f);
	constants[4] = white.X();
	constants[5] = white.Y();
	constants[6] = white.Z();
	constants[7] = white.W();
	const SlSimdMath::SlVector4 add = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, setup->m_backgroundOpacity);
	constants[8] = add.X();
	constants[9] = add.Y();
	constants[10] = add.Z();
	constants[11] = add.W();
	const SlSimdMath::SlVector4 green = SlSimdMath::SlVec(kGreen.f);
	constants[12] = green.X();
	constants[13] = green.Y();
	constants[14] = green.Z();
	constants[15] = green.W();
	constants[16] = setup->m_trackEdgeOutlineL;
	constants[17] = setup->m_trackEdgeOutlineR;
	constants[18] = setup->m_trackEdgeOpacityL;
	constants[19] = setup->m_trackEdgeOpacityR;
}

void MiniMap::SceneTask::DrawTrack(SlRenderContext& context)
{
	SlModelLibrary::SetViewMatrix(context, m_drawView);
	SlModelLibrary::SetProjectionMatrix(context, m_projection);
	float* const constants = m_material->LockConstants(context, kConstants_Buffer);
	SetMapConstants(constants);
	const float alpha = m_pSetup->m_inactiveRacingLineAlpha;
	constants[4] = 0.0f;
	constants[5] = 0.0f;
	constants[6] = 0.0f;
	constants[7] = alpha;
	m_material->UnlockConstants(kConstants_Buffer);
	if (Siff::NavData::Navigation::s_pNavigation != 0 && m_numPrimitives != 0)
	{
		for (unsigned int i = 0; i < m_numPrimitives; ++i)
		{
			const MiniMap::RacingLineMesh* const mesh = &m_pTrackGen->m_pMeshes[i];
			if (mesh != 0 && (mesh->m_fadeFlags & RacingLineMesh::kFade_Shown) == 0)
			{
				m_pPrimitives[i]->Draw(context);
			}
		}
	}
}

void MiniMap::SceneTask::DrawHighlightedTrack(SlRenderContext& context)
{
	SlModelLibrary::SetViewMatrix(context, m_drawView);
	SlModelLibrary::SetProjectionMatrix(context, m_projection);
	if (Siff::NavData::Navigation::s_pNavigation != 0)
	{
		for (unsigned int i = 0; i < m_numPrimitives; ++i)
		{
			const MiniMap::RacingLineMesh* const mesh = &m_pTrackGen->m_pMeshes[i];
			if (mesh != 0 && (mesh->m_fadeFlags & RacingLineMesh::kFade_Shown) != 0)
			{
				float* const constants = m_material->LockConstants(context, kConstants_Buffer);
				constants[0] = m_pSetup->m_trackRadiusMin;
				constants[1] = m_pSetup->m_trackRadiusMax;
				constants[4] = mesh->m_current.X();
				constants[5] = mesh->m_current.Y();
				constants[6] = mesh->m_current.Z();
				constants[7] = mesh->m_current.W();
				m_material->UnlockConstants(kConstants_Buffer);
				m_pPrimitives[i]->Draw(context);
			}
		}
	}
}

void MiniMap::SceneTask::DrawBackground(SlRenderContext& context)
{
	SlModelLibrary::SetViewMatrix(context, g_SlMatrix4_Identity);
	SlModelLibrary::SetProjectionMatrix(context, g_SlMatrix4_Identity);
	float* const constants = m_material->LockConstants(context, kConstants_Buffer);
	const MiniMapSetupRecord* const setup = m_pSetup;
	constants[0] = setup->m_backgroundRadiusMin;
	constants[1] = setup->m_backgroundRadiusMax;
	SlSimdMath::SlVector4 colour;
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, setup->m_backgroundOpacity).Store(colour);
	constants[4] = colour.X();
	constants[5] = colour.Y();
	constants[6] = colour.Z();
	constants[7] = colour.W();
	m_material->UnlockConstants(kConstants_Buffer);
	m_material->Set(context, 0, 0);
	m_background->Draw(context);
	m_material->Unset(context);
}

void MiniMap::SceneTask::DrawOverlay(SlRenderContext& context)
{
	if (m_pSetup->m_showBorder == 0)
	{
		return;
	}
	float* const constants = m_material->LockConstants(context, kConstants_Buffer);
	constants[16] = 0.4f;
	constants[17] = 0.6f;
	constants[18] = 0.4f;
	const SlSimdMath::SlVector4 colour = SlSimdMath::SlVec(0.0f, 0.89f, 1.0f, 1.0f);
	constants[19] = 0.6f;
	constants[4] = colour.X();
	constants[5] = colour.Y();
	constants[6] = colour.Z();
	constants[7] = colour.W();
	m_material->UnlockConstants(kConstants_Buffer);
	const MiniMapSetupRecord* const setup = m_pSetup;
	DrawMarkers(context, setup->m_borderRadius, setup->m_borderWidth, setup->m_borderNumSegments);
}

SePtr<SeWindowNode> MiniMap::MiniMapManager::GetWindow() const
{
	return m_window;
}

SlResPtr<SlTexture> MiniMap::MiniMapManager::GetMapTexture() const
{
	return m_textureNode->GetTexture();
}

// the task reference goes with its member destructor
MiniMap::InstanceNode::~InstanceNode()
{
}

void MiniMap::InstanceNode::RenderTask_Add(SlRenderContext& context, void*)
{
	const SePtr<SeWindowNode> window(RaceHandler::m_pWorld->m_pMiniMapManager->GetWindow().Get());
	if (m_ready == 0 && m_task.Get() != 0 && window.Get() != 0)
	{
		window.Get()->AddUserRenderTask(context, SlSceneRef<SlSceneTask>(m_task));
		m_ready = 1;
		if ((m_nodeFlags & SeNodeBaseFlag_RenderActive) != 0)
		{
			m_task->m_enabled = 1;
		}
	}
}

void MiniMap::InstanceNode::RenderTask_Remove(SlRenderContext& context, void*)
{
	const SePtr<SeWindowNode> window(RaceHandler::m_pWorld->m_pMiniMapManager->GetWindow().Get());
	if (m_ready != 0 && m_task.Get() != 0 && window.Get() != 0)
	{
		window.Get()->RemoveUserRenderTask(context, SlSceneRef<SlSceneTask>(m_task));
		m_ready = 0;
	}
}

void MiniMap::InstanceNode::RenderTask_Delete(SlRenderContext&, void*)
{
	if (m_task.Get() != 0)
	{
		m_task = SlSceneRef<MiniMap::SceneTask>();
	}
}

MiniMap::SceneTask::SceneTask()
	: m_pPrimitives(0),
	m_numPrimitives(0)
{
	m_view = g_SlMatrix4_Identity;
	m_projection = g_SlMatrix4_Identity;
	m_pTrackGen = 0;
	m_pSetup = 0;
	m_drawNoise = 0;
	for (int i = 0; i < 3; ++i)
	{
		m_frameValues[i] = g_SlVector4_Zero;
		m_frameRates[i] = g_SlVector4_Zero;
	}
	m_frameSet = 0;
	m_frameTick = 0;
	m_drawView = g_SlMatrix4_Identity;
	m_name = "MiniMap::SceneTask";
}

SlSceneRef<MiniMap::SceneTask> MiniMapSceneTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(MiniMap::SceneTask), 16);
	return SlSceneRef<MiniMap::SceneTask>(new (memory) MiniMap::SceneTask());
}

void MiniMap::InstanceNode::RenderTask_Create(SlRenderContext& context, void* data)
{
	m_task = MiniMapSceneTask_Create();
	if (m_task.Get() != 0)
	{
		m_task->m_pTrackGen = m_pTrackGen;
		m_task->m_pSetup = m_pSetup;
		m_task->Create(context);
		m_task->m_enabled = 0;
		RenderTask_Add(context, data);
	}
	if (m_isFinale == 0)
	{
		MiniMap::MiniMapTrackGen_Full* const generator = m_pTrackGen;
		if (generator != 0)
		{
			if (generator->m_lineCount != 0)
			{
				SlDebugPrintfNoLevel("MiniMap::MiniMapTrackGen_Full::m_totalDynamicBytes = %.3fkB\n",
					static_cast<float>(generator->m_allocatedBytes) * 0.0009765625f);
				m_pTrackGen->ReleaseMeshes();
			}
			else
			{
				SlDebugPrintfNoLevel("WARNING: Minimap has no racing lines to draw (note. in arena modes there is no nav data)\n");
			}
		}
	}
}

// A ring on the map: each of its segments is a quad between the inner and outer circle, the last one
// closing on the first. The fourth value of a vertex tells inner (0) from outer (1).
void MiniMap::SceneTask::DrawMarkers(SlRenderContext& context, float radius, float thickness, unsigned int segments)
{
	struct Vertex
	{
		float x;
		float y;
		float z;
		float outer;
	};

	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = segments * 2;
	params.m_indexCount = segments * 6;
	params.m_material = m_material;
	params.m_declaration = m_declaration;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_pass = 2;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	Vertex* vertices;
	unsigned short* indices;
	primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	const float halfThickness = thickness * 0.5f;
	const float inner = radius - halfThickness;
	const float outer = radius + halfThickness;
	for (unsigned int i = 0; i < segments; ++i)
	{
		const float angle = static_cast<float>(static_cast<float>(i) * static_cast<double>(kTwoPi) / static_cast<float>(segments));
		const float c = cosf(angle);
		const float s = sinf(angle);
		Vertex* const pair = &vertices[i * 2];
		pair[0].x = inner * c;
		pair[0].y = s * inner;
		pair[0].z = 0.0f;
		pair[0].outer = 0.0f;
		pair[1].x = outer * c;
		pair[1].y = s * outer;
		pair[1].z = 0.0f;
		pair[1].outer = 1.0f;
		const unsigned short first = static_cast<unsigned short>(i * 2);
		unsigned short* const quad = &indices[i * 6];
		quad[0] = first;
		quad[1] = first + 1;
		quad[2] = first + 3;
		quad[3] = first;
		quad[4] = first + 3;
		quad[5] = first + 2;
	}
	unsigned short* const last = &indices[(segments - 1) * 6];
	last[0] = static_cast<unsigned short>(segments * 2 - 2);
	last[1] = static_cast<unsigned short>(segments * 2 - 1);
	last[2] = 1;
	last[3] = static_cast<unsigned short>(segments * 2 - 2);
	last[4] = 1;
	last[5] = 0;
	primitive.m_platform.End(context);
}

// The destructor: the primitives reset and their array deleted, every resource reset; the members'
// destructors and SlSceneTask's follow.
MiniMap::SceneTask::~SceneTask()
{
	if (m_pPrimitives != 0)
	{
		for (unsigned int i = 0; i < m_numPrimitives; ++i)
		{
			m_pPrimitives[i] = SlResPtr<SlPrimitive>();
		}
		delete[] m_pPrimitives;
		m_pPrimitives = 0;
	}
	m_mapTexture = SlResPtr<SlTexture>();
	m_depthTexture = SlResPtr<SlTexture>();
	m_material = SlResPtr<SlMaterial2>();
	m_declaration = SlResPtr<SlVertexDeclaration>();
	m_unknown118 = SlResPtr<SlVertexDeclaration>();
	m_vertexStream = SlResPtr<SlVertexStream>();
	m_pPrimitives = 0;
	m_background = SlResPtr<SlPrimitive>();
}

// The task's work: with a setup and track meshes made (or none needed), the map is drawn into its
// target - cleared, depth tested and written with blending off: the track (or, without a generator,
// only the map constants), the background, the highlighted lines (or the track radii), a noise quad
// across the whole target when asked (its fourth values random) and the border.
void MiniMap::SceneTask::Process(SlRenderContext& context, SlSceneManager*)
{
	if (m_pSetup == 0 || (m_pTrackGen != 0 && m_pTrackGen->m_lineCount == 0))
	{
		return;
	}
	// not in the original: the view at the frame's time (RenderTask_FrameView)
	m_drawView = m_view;
	if (m_frameSet != 0)
	{
		float offset = SeTickRate::FrameOffsetSince(m_frameTick);
		offset = SeTickRate::ClampFrameOffset(offset);
		if (offset != 0.0f)
		{
			SlSimdMath::SlVector4 moved[3];
			for (int i = 0; i < 3; ++i)
			{
				(SlSimdMath::SlVec(m_frameRates[i]) * SlSimdMath::SlVec::Splat(offset) + SlSimdMath::SlVec(m_frameValues[i])).Store(moved[i]);
			}
			LookAtMatrix(m_drawView, moved[0], moved[1], moved[2]);
			++SeTickRate::g_statMapFrames;
		}
	}
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlModelLibrary::SetWorldMatrix(context, g_SlMatrix4_Identity);
	SlRenderState state;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 1;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_blendEnable = 0;
	state.m_bits2.m_blendEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable;
	SlRenderStateManager::PushState(context, state, 1);
	if (m_pTrackGen != 0)
	{
		DrawTrack(context);
	}
	else
	{
		float* const constants = m_material->LockConstants(context, kConstants_Buffer);
		SetMapConstants(constants);
		m_material->UnlockConstants(kConstants_Buffer);
	}
	DrawBackground(context);
	SlRenderStateManager::PopState(context, 1);
	if (m_pTrackGen != 0)
	{
		DrawHighlightedTrack(context);
	}
	else
	{
		float* const constants = m_material->LockConstants(context, kConstants_Buffer);
		constants[0] = m_pSetup->m_trackRadiusMin;
		constants[1] = m_pSetup->m_trackRadiusMax;
		m_material->UnlockConstants(kConstants_Buffer);
	}
	if (m_drawNoise != 0)
	{
		struct Vertex
		{
			float x;
			float y;
			float z;
			float noise;
		};

		SlTempPrimitiveCreationParams params;
		params.m_vertexCount = 4;
		params.m_indexCount = 6;
		params.m_material = m_material;
		params.m_declaration = m_declaration;
		params.m_type = SlPrimitiveType_TriangleList;
		params.m_pass = 3;
		SlTempPrimitive primitive;
		primitive.Create(context, params);
		Vertex* vertices;
		unsigned short* indices;
		primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
		// the render thread's own numbers: the original draws from RandGame, which the update uses at the same time
		static SlQuickRand32 noise;
		vertices[0].x = -1.0f;
		vertices[0].y = -1.0f;
		vertices[0].z = 0.0f;
		vertices[0].noise = noise.genrand_f32();
		vertices[1].x = 1.0f;
		vertices[1].y = -1.0f;
		vertices[1].z = 0.0f;
		vertices[1].noise = noise.genrand_f32();
		vertices[2].x = 1.0f;
		vertices[2].y = 1.0f;
		vertices[2].z = 0.0f;
		vertices[2].noise = noise.genrand_f32();
		vertices[3].x = -1.0f;
		vertices[3].y = 1.0f;
		vertices[3].z = 0.0f;
		vertices[3].noise = noise.genrand_f32();
		indices[0] = 0;
		indices[1] = 1;
		indices[2] = 2;
		indices[3] = 0;
		indices[4] = 2;
		indices[5] = 3;
		primitive.m_platform.End(context);
	}
	DrawOverlay(context);
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// The task's resources (none while the generator has no racing lines): it draws into the manager's
// map texture with a depth target of its own, alpha blended, after clearing everything to 0; the
// viewport is centred in the square target. The track material is an instance of
// "minimaptrackshader.material" with positions (three floats) and one more float (the inner / outer
// or noise value); the generator's vertices go into one stream that every racing line's primitive
// (its own indices, pass 1) shares. The background is the screen quad, pass 0.
void MiniMap::SceneTask::Create(SlRenderContext& context)
{
	if (m_pTrackGen != 0 && m_pTrackGen->m_lineCount == 0)
	{
		return;
	}
	m_mapTexture = RaceHandler::m_pWorld->m_pMiniMapManager->GetMapTexture();
	const MiniMapWindowParams& window = MiniMap::MiniMapManager::m_windowParams;
	m_depthTexture = SlSceneTaskHelper_Platform::CreateRenderTarget(context, window.m_textureSize, window.m_textureSize,
		SlTextureFormat_D24S8, 1, 0);
	m_renderTarget.m_colour[0].m_texture = m_mapTexture;
	m_renderTarget.m_depth = m_depthTexture;

	// blend, depth and cull states (word 0 bits 0..29) all set: alpha blending (src alpha, inverse
	// src alpha; one, one for alpha), no depth test or write, no culling
	const unsigned int kStates = SlRenderStateMask0_BlendSeparate | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	const unsigned int kAlphaBlend = 0x88541;
	m_renderState.m_masks[0] |= kStates;
	m_renderState.m_values2[0] &= ~kStates;
	m_renderState.m_values[0] = (m_renderState.m_values[0] & ~kStates) | kAlphaBlend;

	m_clear.m_colour[2] = 0.0f;
	m_clear.m_colour[1] = 0.0f;
	m_clear.m_colour[0] = 0.0f;
	m_clear.m_colour[3] = 0.0f;
	m_clear.m_flags = kClear_ColourMask | kClear_Depth;
	const unsigned short x = static_cast<unsigned short>((window.m_textureSize - window.m_width) >> 1);
	const unsigned short y = static_cast<unsigned short>((window.m_textureSize - window.m_height) >> 1);
	const unsigned short width = static_cast<unsigned short>(window.m_width);
	const unsigned short height = static_cast<unsigned short>(window.m_height);
	m_viewport.m_x = x;
	m_viewport.m_y = y;
	m_viewport.m_width = width;
	m_viewport.m_height = height;
	m_viewport.m_scissorX = x;
	m_viewport.m_scissorY = y;
	m_viewport.m_scissorWidth = width;
	m_viewport.m_scissorHeight = height;

	const SlResPtr<SlMaterial2> shader = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<28>::Calc("minimaptrackshader.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	m_material = SlMaterial2_Allocate();
	m_material->Instance(context, shader);
	m_declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_declaration->SetNumElements(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_Float, 1, SlVertexElementUsage_TexCoord);
	m_declaration->Create(context);

	MiniMap::MiniMapTrackGen_Full* const generator = m_pTrackGen;
	if (generator != 0)
	{
		const SlSimdMath::SlVector4* const source = generator->m_pVertices;
		SlVertexStreamCreationParams vertexParams;
		vertexParams.vertexCount = static_cast<unsigned short>(generator->m_vertexCount);
		vertexParams.stride = m_declaration->GetStreamStride(0);
		vertexParams.dynamic = 0;
		m_vertexStream = SlVertexStream_Create();
		m_vertexStream->Create(context, &vertexParams);
		SlVertexStreamLockResult vertexLock;
		vertexLock.stride = m_vertexStream->m_stride;
		m_vertexStream->m_platform.Lock(context, 0, 0, &vertexLock);
		memcpy(vertexLock.data, source, vertexParams.vertexCount * sizeof(SlSimdMath::SlVector4));
		m_vertexStream->m_platform.Unlock(context);

		unsigned int numPrimitives = m_pTrackGen->m_lineCount;
		m_numPrimitives = numPrimitives;
		m_pPrimitives = new SlResPtr<SlPrimitive>[numPrimitives];
		if (m_pPrimitives != 0)
		{
			for (unsigned int i = 0; i < m_numPrimitives; ++i)
			{
				const MiniMap::RacingLineMesh* const mesh = &m_pTrackGen->m_pMeshes[i];
				if (mesh == 0)
				{
					continue;
				}
				const unsigned int indexCount = static_cast<unsigned short>(mesh->m_indexCount);
				const short* const indexSource = mesh->m_pIndices;
				SlIndexStreamCreationParams indexParams;
				indexParams.indexCount = indexCount;
				indexParams.dynamic = 0;
				SlResPtr<SlIndexStream> indices = SlIndexStream_Create();
				indices->Create(context, &indexParams);
				SlIndexStreamLockResult indexLock;
				indexLock.indexSize = indices->m_indexSize;
				indices->m_platform.Lock(context, 0, 0, &indexLock);
				memcpy(indexLock.data, indexSource, indexCount * sizeof(short));
				indices->m_platform.Unlock(context);
				SlPrimitiveCreationParams params;
				params.m_type = SlPrimitiveType_TriangleList;
				params.m_vertexCount = vertexParams.vertexCount;
				params.m_indexCount = indexCount;
				params.m_material = m_material;
				params.m_declaration = m_declaration;
				params.m_indices = indices;
				params.m_streams[0] = m_vertexStream;
				params.m_pass = 1;
				m_pPrimitives[i] = SlPrimitive_Create();
				m_pPrimitives[i]->Create(context, &params);
			}
		}
	}
	m_background = CreateScreenQuad(context);
	m_background->m_pass = 0;
}

// 0x00685830 folded into WeaponCamera::OnCreatedObjectFromFile on PC (identical code)
int MiniMap::InstanceNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}
