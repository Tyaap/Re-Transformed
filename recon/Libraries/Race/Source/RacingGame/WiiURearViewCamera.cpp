#include "SeCore/Common/SeRTTI.h"
#include "WiiURearViewCamera.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/JumboMapHUD.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"

#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SlRender/Common/SlTexture.h"

#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlCore/Common/SlColourf.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeRender/Common/SePrimManager.h"
#include "SeRender/Common/SeMaterial.h"
#include "SlRender/Common/SlRenderState.h"
#include "ATG/SumoLibraries/Sdk/SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/Racer.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/ControlScheme.h"
#include "CameraManager.h"
#include "Track.h"
#include "Libraries/Race/Source/World.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

// Going away: the rear view window leaves the water task and the window manager, loses its camera
// and is released; the node pointers and the shared pair are cleared.

void* g_WiiURearViewCamera_Shared;           // 0x00BC8C88
unsigned char g_WiiURearViewCamera_SharedOn; // 0x00BC8C8C

SePtr<SeWindowNode> WiiURearViewCamera::ms_pDRCWindow;                          // 0x00BC8CD4  the rear view window node

// The rear view window: disabling it (when it is on) first turns the jumbo map's rear view panel
// off, then, once the panel is off or the second screen shows its own scene, hides the window
// (flag 0x1000000, node flag 0x80000 cleared).
void WiiURearViewCamera::EnsureWindowIsDisabled()
{
	const int ownScene = static_cast<int>(SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary);
	if (m_windowOn == 0)
	{
		return;
	}
	if (m_jumboMapHUD != 0 && m_jumboMapHUD->RearViewWindowIsOn())
	{
		m_jumboMapHUD->RearViewWindowOff();
	}
	if (m_windowOn == 0)
	{
		return;
	}
	if (ownScene == 0 && m_jumboMapHUD != 0 && !m_jumboMapHUD->RearViewWindowIsOff())
	{
		return;
	}
	m_windowOn = 0;
	ms_pDRCWindow->m_bHidden = 1;
	ms_pDRCWindow->m_nodeFlags &= ~SeNodeBaseFlag_UpdateActive;
}

SePtr<SeDefinitionMaterialNode > WiiURearViewCamera::GetMaterial() const
{
	return m_material;
}

// The camera's picture as the tool's quad, in white, with the render state the quad needs (only
// the bits of the mask are the callback's).
bool RearViewCamSTCB::RenderObject(unsigned int, const CCallbackObject*, const PosData* vertices)
{
	const SePtr<SeDefinitionMaterialNode > material(m_pCamera->GetMaterial().Get());
	if (material.Get() == 0)
	{
		return true;
	}
	SlRenderState state;
	state.m_bits.m_blendEnable = 0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_alphaTestEnable = 0;
	state.m_bits2.m_alphaTestEnable = 0;
	state.m_masks[0] = 0x4000000F;
	SlPrimPacket_PosColTex packet;
	material->SetBasicState(state);
	if (SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColTexBuffer(material.Get(), SlPrimitiveType_TriangleList, 6, 4, packet, 1, 0, 0) == 0)
	{
		return true;
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		const PosData& from = vertices[i];
		SlPrimVertex_PosColTex& to = packet.m_pVertices[i];
		to.m_position[0] = from.m_x * 1000.0f;
		to.m_position[1] = from.m_y * 1000.0f;
		to.m_position[2] = 0.0f;
		to.m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
		to.m_texCoord[0] = from.m_u;
		to.m_texCoord[1] = from.m_v;
	}
	const unsigned int base = packet.m_baseVertex;
	packet.m_pIndices[0] = base;
	packet.m_pIndices[1] = base + 1;
	packet.m_pIndices[2] = base + 2;
	packet.m_pIndices[3] = base;
	packet.m_pIndices[4] = base + 2;
	packet.m_pIndices[5] = base + 3;
	return true;
}

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at (when set), GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

WiiURearViewCamera::WiiURearViewCamera()
{
	m_jumboMapHUD = 0;
	m_pRenderCallback = 0;
}

SE_RTTI* WiiURearViewCamera::GetSE_RTTI() const
{
	return &WiiURearViewCamera::m_SE_RTTI;
}

SE_RTTI* WiiURearViewCamera::GetSE_RTTIPtr() const
{
	return &WiiURearViewCamera::m_SE_RTTI;
}

int WiiURearViewCamera::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WiiURearViewCamera::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WiiURearViewCamera::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* WiiURearViewCamera::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// SetJumboMapHUD keeps the map (given by the map when it is shown, none when it goes). Disable:
// the rear view window is hidden (node flag 1 off) and taken off the active windows.
void WiiURearViewCamera::SetJumboMapHUD(SePtr<JumboMapHUD > hud)
{
	m_jumboMapHUD = hud;
}

// The destructor: the render callback it owns is deleted; the node pointers release themselves.
WiiURearViewCamera::~WiiURearViewCamera()
{
	if (m_pRenderCallback != 0)
	{
		delete m_pRenderCallback;
		m_pRenderCallback = 0;
	}
}

void WiiURearViewCamera::Disable()
{
	SeWindowNode* const window = ms_pDRCWindow.Get();
	if (window == 0)
	{
		return;
	}
	window->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	SeWindowManager::RemoveActiveWindow(ms_pDRCWindow);
}

void WiiURearViewCamera::OnUpdate()
{
	using namespace SlSimdMath;
	const float kLookBehindThreshold = 0.1f;
	const float kBackDistance = -2.0f;

	const bool ownScene = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary == 0;
	Racer* const racer = RaceHandler::GetRacerOfControlType(EControlType_Pad1);
	if (ownScene && racer != 0 && g_GameConfig.m_secondaryScreenUser < 0 && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		const float lookBehind = racer->GetControlScheme()->GetInputAmount(::eControlFunction_MotionForward, racer->GetGamepad(), ::eControlButtonType_Down, 0);
		if (!(lookBehind > kLookBehindThreshold) && SeClockManager::ms_pSE_RTTI_SINGLETON->IsFrameStepping() == 0)
		{
			const SlMatrix4 entityWorld = racer->GetEntity(::eVehicleType_Current)->m_world;
			const SlVec up(entityWorld.row[1]);
			const SlVec forward(entityWorld.row[2]);
			SlVector4 eye = SlVec(racer->GetPhysPosition()) + (forward * kBackDistance + up);
			eye.W() = 1.0f;
			const SlVector4 direction = forward * -1.0f;
			SlMatrix4 cameraMatrix;
			SlMatrix4_FromDirection(&cameraMatrix, direction, entityWorld.row[1], eye);
			SeInstanceCameraNode* const camera = m_camera.Get();
			SlSimdMath::CopyMatrix(camera->m_local, cameraMatrix);
			camera->m_bLocalChanged = 1;
			camera->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(m_camera.Get()->m_initialMatrix, m_camera.Get()->m_local);
			}

			const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get());
			SeWindowNode* const window = ms_pDRCWindow.Get();
			if (viewport.Get() != 0 && window != 0)
			{
				window->m_renderMask = viewport->m_renderMask;
			}
			if (RaceHandler::m_pTrack != 0)
			{
				RaceHandler::m_pTrack->UpdateTrackPortals(ms_pDRCWindow->m_renderMask, racer->m_lineTracker.GetTrackDist(), 6);
			}
			if (m_windowOn == 0)
			{
				m_windowOn = 1;
				ms_pDRCWindow->m_flags &= 0xFEFFFFFF;
				ms_pDRCWindow->m_nodeFlags |= SeNodeBaseFlag_UpdateActive;
				if (m_jumboMapHUD != 0)
				{
					m_jumboMapHUD->RearViewWindowOn();
				}
			}
			return;
		}
	}
	EnsureWindowIsDisabled();
}

void WiiURearViewCamera::OnDelete()
{
}

void WiiURearViewCamera::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00685830 folded into WeaponCamera::OnCreatedObjectFromFile on PC (identical code)
int WiiURearViewCamera::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}

// OnCreate (node flag 0x2000 cleared): the first rear view camera joins the scene root and makes
// the shared "RearViewWindow" window (grey, 0x10 render mask, its own 320x160 render texture,
// mirrored with the tracks) for the water task and the window manager, with its own camera
// (fov 20, aspect 1, near 0.5, far 50000, flag 0x20000), the material on the texture, and its
// render callback; the window starts disabled. Later ones only do the base node's OnCreate.
int WiiURearViewCamera::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	if (g_WiiURearViewCamera_SharedOn != 0)
	{
		return SeInstanceNode::OnCreate();
	}
	g_WiiURearViewCamera_SharedOn = 1;
	const SePtr<SeGraphNode> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode());
	root->AddChildTail(SePtr<SeGraphNode>(this));

	SeWindowNodeCreationParams window;
	window.m_backgroundColour = SlColourfRGBA(0.3f, 0.3f, 0.3f, 1.0f);
	window.m_pName = "RearViewWindow";
	window.m_platform0C = 1;
	window.m_enableRenderDebug = 0;
	window.m_renderMask = 0x10;
	window.m_extraRenderMask = 0x10000;
	window.m_unknown5C = 0;
	window.m_addRootScene = 1;
	window.m_useToneMapping = 1;
	window.m_hasShadowQuality = 1;
	window.m_shadowSize = 0x40;
	window.m_shadowQuality = 0;
	window.m_shadowsEnabled = 0;
	window.m_noMotionBlur = 1;
	window.m_noSsao = 1;
	ms_pDRCWindow = SeWindowNode::Create(window);
	SeWindowNode* const node = ms_pDRCWindow.Get();
	node->m_bFlip3DWindingEnabled = g_GameConfig.m_mirrored != 0;
	SeWindowManager::AddActiveWindow(ms_pDRCWindow);
	WaterSceneTask::AddWindow(ms_pDRCWindow);
	m_windowOn = 1;

	m_camera = SeCreateNode<SeInstanceCameraNode>();
	m_camera->m_fov = 20.0f;
	m_camera->SetAspect(1.0f);
	m_camera->m_nearPlane = 0.5f;
	m_camera->m_farPlane = 50000.0f;
	m_camera->m_cameraFlags.m_perspective = 1;
	SeInstanceCameraNode* const camera = m_camera.Get();
	camera->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	ms_pDRCWindow->m_pCamera = SePtr<SeInstanceCameraNode>(m_camera.Get());

	SlTextureCreationParams texture;
	texture.m_format = 1;
	texture.m_compressed = 1;
	texture.m_width = 320;
	texture.m_height = 160;
	texture.m_depth = 1;
	texture.m_arraySize = 1;
	texture.m_cubeMap = 0;
	texture.m_renderTarget = 1;
	m_texture = SeTextureManager::ms_pSE_RTTI_SINGLETON->CreateRuntimeTexture(texture);
	ms_pDRCWindow->SetRenderTarget(0, m_texture);
	m_material = SeMaterialManager::ms_pSE_RTTI_SINGLETON
		->CreateRuntimeMaterial(&m_texture, sizeof(m_texture));
	g_WiiURearViewCamera_Shared = this;
	RearViewCamSTCB* const callback = new RearViewCamSTCB;
	callback->m_pCamera = this;
	m_pRenderCallback = callback;
	EnsureWindowIsDisabled();
	return SeInstanceNode::OnCreate();
}

int WiiURearViewCamera::OnScheduledForDeletion()
{
	if (ms_pDRCWindow != 0)
	{
		WaterSceneTask::RemoveWindow(ms_pDRCWindow);
		SeWindowManager::RemoveActiveWindow(ms_pDRCWindow);
		ms_pDRCWindow->m_pCamera = SePtr<SeInstanceCameraNode>();
		ms_pDRCWindow = 0;
	}
	if (m_camera != 0)
	{
		m_camera = 0;
	}
	if (g_WiiURearViewCamera_Shared != 0)
	{
		g_WiiURearViewCamera_Shared = 0;
		g_WiiURearViewCamera_SharedOn = 0;
	}
	m_jumboMapHUD = 0;
	return 1;
}
