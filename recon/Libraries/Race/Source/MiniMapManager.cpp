// The mini map manager: while it is set up its map object is updated each frame. Each viewer (a mask
// per viewer) chooses which racers it shows on its map. The map runs while its scene is active.
#include "MiniMapManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "SumoToolCallback.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeRender/Common/SePrimManager.h"
#include "World.h"
#include "SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "InstanceNode.h"
#include "Libraries/Race/Source/RacingGame/MiniMapCamera.h"
#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeMaterial.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "GameConfig.h"
#include "HUDSetup.h"
#include "Racer.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SlRender/Common/SlTexture.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "MiniMapSetupRecord.h"
#include "SlCore/Common/SlColourStatic.h"
#include "GameDatabase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"

namespace MiniMap
{
	void MiniMapManager::Update(float dt)
	{
		if (m_running != 0)
		{
			m_camera.Update(dt);
		}
	}

	void MiniMapManager::SetRacerDisplay(unsigned int viewer, unsigned int racer, unsigned int show)
	{
		const unsigned int bit = 1u << racer;
		if (show != 0)
		{
			m_racerDisplay[viewer] |= bit;
			return;
		}
		m_racerDisplay[viewer] &= ~bit;
	}

	int MiniMapManager::GetRacerDisplay(unsigned int viewer, unsigned int racer)
	{
		return (m_racerDisplay[viewer] & (1u << racer)) != 0;
	}

	void MiniMapManager::Stop()
	{
		if (m_running != 0 && m_instanceNode.Get() != 0)
		{
			m_instanceNode->RemoveRenderTask();
		}
	}

	int MiniMapManager::IsRunning() const
	{
		return m_instanceNode.Get() != 0 && m_instanceNode->m_ready != 0;
	}

	// The map's callback record takes the given id and is registered with the scene
	// manager's SumoTool callbacks.
	void MiniMapManager::SetSumoToolCallback(unsigned int id)
	{
		m_callback.m_key = id;
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->AddToolCallback(&m_callback);
	}

	// The map's callback leaves the scene manager's callbacks and is marked inactive.
	void SumoToolCallback::RemoveCallback()
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->RemoveToolCallback(this);
		m_active = 0;
	}

	SePtr<SeDefinitionMaterialNode> MiniMapManager::GetMaterial() const
	{
		return m_material;
	}

	// The map's quad, in the material the manager holds: the tool's four vertices with their positions
	// out of 1000 and their colour in bytes.
	bool SumoToolCallback::RenderObject(unsigned int, const CCallbackObject* object, const PosData* vertices)
	{
		if (m_active == 0)
		{
			return true;
		}
		const SePtr<SeDefinitionMaterialNode> material = SePtr<SeDefinitionMaterialNode>(RaceHandler::m_pWorld->m_pMiniMapManager->GetMaterial().Get());
		if (material.Get() == 0)
		{
			return true;
		}
		SlPrimPacket_PosColTex packet;
		if (SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColTexBuffer(material.Get(), SlPrimitiveType_TriangleList, 6, 4, packet, 1, 0, 0) == 0)
		{
			return true;
		}
		const SiffScreenFit::Fit fit = SiffScreenFit::ForDrawnWindow(object);  // not in the original
		for (int i = 0; i < 4; ++i)
		{
			const PosData& from = vertices[i];
			SlPrimVertex_PosColTex& to = packet.m_pVertices[i];
			to.m_position[0] = SiffScreenFit::ToScreen(from.m_x, fit.m_x) * 1000.0f;
			to.m_position[1] = SiffScreenFit::ToScreen(from.m_y, fit.m_y) * 1000.0f;
			to.m_position[2] = 0.0f;
			to.m_colour = SlColourRGBA(static_cast<unsigned char>(from.m_red), static_cast<unsigned char>(from.m_green),
				static_cast<unsigned char>(from.m_blue), static_cast<unsigned char>(from.m_alpha)).m_packed;
			to.m_texCoord[0] = from.m_u;
			to.m_texCoord[1] = from.m_v;
		}
		packet.m_pIndices[0] = packet.m_baseVertex;
		packet.m_pIndices[1] = packet.m_baseVertex + 1;
		packet.m_pIndices[2] = packet.m_baseVertex + 2;
		packet.m_pIndices[3] = packet.m_baseVertex;
		packet.m_pIndices[4] = packet.m_baseVertex + 2;
		packet.m_pIndices[5] = packet.m_baseVertex + 3;
		return true;
	}

	// Nothing but its members to let go.
	MiniMapManager::~MiniMapManager()
	{
	}

	// Not running, no nodes, the markers cleared; every racer shown to every viewer.
	MiniMapManager::MiniMapManager()
		: m_running(0)
	{
		m_isFinale = 0;
		for (int i = 0; i < 5; ++i)
		{
			m_racerDisplay[i] = 0xFFFFFFFF;
		}
		// (no constructor of their own: reset here, after the racer slots)
		for (int i = 0; i < 8; ++i)
		{
			m_markers[i].Reset();
		}
	}
}

// the mini map's target and viewport sizes (set by Create from the setup's viewport size)
MiniMapWindowParams MiniMap::MiniMapManager::m_windowParams;  // 0x00BDF050

namespace MiniMap
{
	// Back to the state before Create: the markers cleared, the instance node out of the graph, the
	// scene off the window and the window no longer active, the camera's resources gone and every node
	// let go. The tool callback goes whether or not the map was running.
	void MiniMapManager::Destroy()
	{
		if (m_running != 0)
		{
			for (int i = 0; i < 8; ++i)
			{
				m_markers[i].Reset();
			}
			if (m_instanceNode.Get() != 0)
			{
				m_instanceNode->RemoveFromGraph(1);
			}
			if (m_window.Get() != 0)
			{
				m_window->m_scenes.remove(m_scene);
				SeWindowManager::RemoveActiveWindow(m_window);
			}
			m_camera.Destroy();
			m_window.Release();
			m_scene.Release();
			m_instanceNode.Release();
			m_running = 0;
			m_textureNode.Release();
			m_overlayNode.Release();
			m_material.Release();
		}
		m_callback.RemoveCallback();
	}

	// The map for the first local racer (the last car looked at when there is none), once: every racer
	// shown, the finale flag from the track, then the square map texture at the setup's viewport size,
	// a full screen "MiniMapWindow" window drawing the "MiniMapScene" scene, the instance node in the
	// scene, the window active, the material on the texture and the camera following the racer.
	void MiniMapManager::Create()
	{
		for (int i = 0; i < 5; ++i)
		{
			m_racerDisplay[i] = 0xFFFFFFFF;
		}
		Racer* racer = 0;
		if (RaceHandler::m_pWorld != 0)
		{
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
				{
					racer = RaceHandler::m_ppCar[i];
					if (racer != 0 && racer->m_view == 0)
					{
						break;
					}
				}
				else
				{
					racer = 0;
				}
			}
		}
		m_isFinale = 0;
		if (GameManager::m_GameConfig.m_pTrack != 0)
		{
			static const unsigned int allStarFinaleHash = Hash("asnfinale");
			if (GameManager::m_GameConfig.m_pTrack->m_nameHash == allStarFinaleHash)
			{
				m_isFinale = 1;
			}
		}
		if (m_running != 0 || racer == 0)
		{
			return;
		}

		const unsigned int size = GameDatabase::m_HUDSetup->m_miniMap.m_viewportSize;
		m_windowParams.m_textureSize = size;
		m_windowParams.m_x = 0.0f;
		m_windowParams.m_y = 0.0f;
		m_windowParams.m_width = size;
		m_windowParams.m_height = size;
		SlTextureCreationParams texture;
		texture.m_width = m_windowParams.m_textureSize;
		texture.m_height = m_windowParams.m_textureSize;
		texture.m_format = 1;
		texture.m_compressed = 0;
		texture.m_depth = 1;
		texture.m_arraySize = 1;
		texture.m_cubeMap = 0;
		texture.m_renderTarget = 1;
		m_textureNode = SeTextureManager::ms_pSE_RTTI_SINGLETON->CreateRuntimeTexture(texture);

		SeWindowNodeCreationParams window;
		window.m_rect.m_left = 0.0f;
		window.m_rect.m_top = 0.0f;
		window.m_rect.m_width = 1000.0f;
		window.m_rect.m_height = 1000.0f;
		window.m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLUE;
		window.m_pName = "MiniMapWindow";
		window.m_addRootScene = 0;
		window.m_renderSumoTool = 1;
		window.m_enableRenderDebug = 0;
		window.m_useRectAspect = 1;
		window.m_clearDepth = 1;
		window.m_clearStencil = 1;
		window.m_deferred = 0;
		window.m_useToneMapping = 0;
		window.m_renderMask = SlSceneLayer_View0 << 8;
		window.m_extraRenderMask = SlSceneLayer_Light0 << 8;
		window.m_userTasks = 1;
		m_window = SeWindowNode::Create(window);
		m_window->SetWindowFlag(SeWindowNode::WindowFlag_NoPresent, true);

		m_scene = SeCreateNode<SeInstanceSceneNode>();
		m_scene->SetUidName("MiniMapScene", 1);
		m_scene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		m_instanceNode = SeCreateNode<MiniMap::InstanceNode>();
		m_instanceNode->m_pPlayer = racer;
		m_scene->AddChildTail(SePtr<SeGraphNode>(m_instanceNode));
		m_window->AddScene(m_scene);
		SeWindowManager::AddActiveWindowHead(m_window);
		m_material = SeMaterialManager::ms_pSE_RTTI_SINGLETON
			->CreateRuntimeMaterial(&m_textureNode, sizeof(m_textureNode));
		m_running = 1;
		m_camera.Create(racer);
	}
}
