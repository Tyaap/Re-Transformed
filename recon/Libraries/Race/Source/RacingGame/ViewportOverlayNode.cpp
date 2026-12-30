#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ViewportOverlayNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "Libraries/Race/Source/TargetingAir.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlMaths/Common/SlSimd.h"
#include "ViewportOverlayNodeRenderTaskData.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeParticle/Common/SeParticleManagerLists.h"
#include "SeRender/Common/SeWindow.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeApp.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeCamera.h"
#include "WeaponLauncherManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SePtrBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeGraphNodeRenderMask.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "WeaponObject_MachineGun.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SeCore/Common/SeTickRate.h"
#include "RacerMarkerService.h"
#include "WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <math.h>

class SeMenu;

namespace
{
	const unsigned int kNumRenderables = 128;
	const int kNumViewports = 6;

	const unsigned int kNumPostedViewports = 4;

	const unsigned int kNumViews = 6;
	float kLockTolerance = 0.025f;  // 0x00B615A4 (writable)

	struct TargetingMessage
	{
		float m_x;
		float m_y;
		float m_x2;
		float m_y2;
		float m_value;
	};

	struct TargetGroupMessage
	{
		float m_x;
		float m_y;
		int m_highlighted;
		int m_count;
		float m_points[5][2];
		int m_values[5];
	};
}

SeManagerViewportOverlay* SeManagerViewportOverlay::ms_pSE_RTTI_SINGLETON;  // 0x00E9A434

void SeManagerViewportOverlay::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

// the definition node's constructor: SeDefinitionNode's
SeDefinitionViewportOverlayNode::SeDefinitionViewportOverlayNode()
{
}

SE_RTTI* SeDefinitionViewportOverlayNode::GetSE_RTTI() const
{
	return &SeDefinitionViewportOverlayNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionViewportOverlayNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionViewportOverlayNode::m_SE_RTTI;
}

int SeDefinitionViewportOverlayNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionViewportOverlayNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionViewportOverlayNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeDefinitionViewportOverlayNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	m_SE_RTTI.m_managerListVisible = 0;
}

void SeInstanceViewportOverlayNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}

// a renderable joins (once) in the first free slot, drawn in the given viewport
bool SeInstanceViewportOverlayNode::AddInstance(ViewportOverlayNodeRenderable* renderable, unsigned int viewport)
{
	for (unsigned int i = 0; i < kNumRenderables; ++i)
	{
		if (renderable == m_pRenderables[i])
		{
			return false;
		}
	}
	for (unsigned int i = 0; i < kNumRenderables; ++i)
	{
		if (m_pRenderables[i] == 0)
		{
			m_pRenderables[i] = renderable;
			renderable->m_viewport = static_cast<int>(viewport);
			return true;
		}
	}
	return false;
}

bool SeInstanceViewportOverlayNode::RemoveInstance(ViewportOverlayNodeRenderable* renderable)
{
	for (unsigned int i = 0; i < kNumRenderables; ++i)
	{
		if (renderable == m_pRenderables[i])
		{
			m_pRenderables[i] = 0;
			return true;
		}
	}
	return false;
}

SeManagerBase* SeDefinitionViewportOverlayNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// a target group starts empty (no points, all at the origin)
ViewportOverlayTargetGroup::ViewportOverlayTargetGroup()
{
	m_active = 0;
	m_highlighted = 0;
	m_count = 0;
	m_position = g_SlVector4_Zero;
	for (int i = 0; i < kMaxPoints; ++i)
	{
		m_points[i] = g_SlVector4_Zero;
		m_unknown74[i] = 0.0f;
		m_pointValues[i] = 0;
	}
}

// a viewport's render data starts with nothing shown and no window
ViewportOverlayNodeRenderTaskData::ViewportOverlayNodeRenderTaskData()
	: m_unknown60(g_SlMatrix4_Identity), m_reticle(g_SlVector4_Zero), m_reticleActive(0), m_pReticleTarget(0)
{
	m_pWindow = 0;
}

SeDefinitionViewportOverlayNode::~SeDefinitionViewportOverlayNode()
{
}

// the renderables of the viewport being drawn (found by its window) draw themselves
void SeInstanceViewportOverlayNode::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4&, unsigned int)
{
	SeWindowNode* const window = context.m_pWindow;
	if (window == 0)
	{
		return;
	}
	int viewport = 0;
	while (m_renderData[viewport].m_pWindow != window)
	{
		++viewport;
		if (viewport >= kNumViewports)
		{
			return;
		}
	}
	for (unsigned int i = 0; i < kNumRenderables; ++i)
	{
		ViewportOverlayNodeRenderable* const renderable = m_pRenderables[i];
		if (renderable != 0 && renderable->m_viewport == viewport)
		{
			renderable->RenderTask(context, window, &m_renderData[viewport]);
		}
	}
}

SE_RTTI* SeInstanceViewportOverlayNode::GetSE_RTTI() const
{
	return &SeInstanceViewportOverlayNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceViewportOverlayNode::GetSE_RTTIPtr() const
{
	return &SeInstanceViewportOverlayNode::m_SE_RTTI;
}

int SeInstanceViewportOverlayNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceViewportOverlayNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceViewportOverlayNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeInstanceViewportOverlayNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeInstanceViewportOverlayNode::~SeInstanceViewportOverlayNode()
{
	// the scene task reference is dropped by its member destructor
}

// no renderables yet; the machine gun tracking of each viewport starts at 50
SeInstanceViewportOverlayNode::SeInstanceViewportOverlayNode()
{
	for (unsigned int i = 0; i < kNumViewports; ++i)
	{
		m_machineGunTracking[i] = 50.0f;
	}
	for (unsigned int i = 0; i < kNumRenderables; ++i)
	{
		m_pRenderables[i] = 0;
	}
}

void SeInstanceViewportOverlayNode::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) != 0)
	{
		return;
	}
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1000.0f).Store(entity->m_boundingSphere);
	entity->UpdateCullSphere();
	SeWindowManager::ms_pSceneManager->AddEntity(m_sceneTask);
	m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
}

void SeInstanceViewportOverlayNode::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_sceneTask.Get()));
	m_graphFlags &= ~SeInstanceNode::kGraphFlag_InScene;
}

// on the render thread: the posted render data becomes the data the renderables draw from
void SeInstanceViewportOverlayNode::OnUpdateWriteBufferIndexTask(SlRenderContext&, void* data)
{
	const ViewportOverlayNodeRenderTaskData* const posted = static_cast<const ViewportOverlayNodeRenderTaskData*>(data);
	for (unsigned int i = 0; i < kNumPostedViewports; ++i)
	{
		m_renderData[i] = posted[i];
	}
}

// A viewport's window, as a counted copy.
SePtr<SeWindowNode> CameraManager::GetViewportWindow(unsigned int viewport) const
{
	return m_viewportWindows[viewport];
}

int SeManagerViewportOverlay::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeApp::ms_pSingleton->AddCallback(this, 2);
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_managerLists[1].PushBack(this);
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_managerLists[0].PushBack(this);
	return 1;
}

// The manager's post-update hands over to the world's overlay node (which sends the HUD messages).
void SeManagerViewportOverlay::OnPostUpdate()
{
	if (RaceHandler::m_pWorld != 0)
	{
		const SePtr<SeInstanceViewportOverlayNode> node(RaceHandler::m_pWorld->GetViewportOverlayNodeInstance().Get());
		if (node.Get() != 0)
		{
			node->OnPostUpdate();
		}
	}
}

SePtr<SeInstanceNode> SeDefinitionViewportOverlayNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceViewportOverlayNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceViewportOverlayNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

int SeInstanceViewportOverlayNode::OnCreateObjects()
{
	m_sceneTask = SlSceneRef<SeSceneManagerTask>(SeSceneManagerTask::Create().Get());
	m_sceneTask.Get()->m_pNode = this;
	m_sceneTask.Get()->SetLayerMask(0);
	m_sceneTask.Get()->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_sceneTask.Get()->SetDrawFlags(SlSceneLayer_View0 | SlSceneLayer_Camera);
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	entity->m_sortKey = -1;
	entity->m_sortKey2 = -1;
	m_sceneTask.Get()->m_passFlags = SlScenePass_Translucent;
	return 1;
}

void SeInstanceViewportOverlayNode::SendMachineGunReticle(unsigned int view, float dt)
{
	for (unsigned int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || view != racer->m_view)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			racer->m_driveMode == eDriveMode_Plane && racer->GetTransformState() == 1)
		{
			Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
			WeaponLauncherBase* const launcher = inventory != 0 ? inventory->GetCurrentWeaponLauncher() : 0;
			const bool machineGun = launcher != 0 && launcher->GetWeaponType(0) == kWPN_AIR_MACHINEGUN;
			if (machineGun)
			{
				const SeWindowNode* const window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get();
				if (window != 0 && racer->GetPhysicsBody() != 0)
				{
					Racer* target = 0;
					SlSimdMath::SlVector4 aim;
					WeaponObject_MachineGun::GetWeaponTargetPosition(racer, aim, m_machineGunTracking[view], dt, target);
					aim = SlSimdMath::TransformPoint(SlSimdMath::SlVec(RacerMarkers_DrawnPosition(racer, aim)), window->m_pCamera->m_View_Projection);
					const float x = aim.X() / aim.W();
					const float y = aim.Y() / aim.W();
					if (aim.Z() > 0.0f)
					{
						int locked = 0;
						if (target != 0)
						{
							const SlSimdMath::SlVector4 projected = SlSimdMath::TransformPoint(SlSimdMath::SlVec(RacerMarkers_DrawnPosition(target)), window->m_pCamera->m_View_Projection);
							if (projected.Z() > 0.0f)
							{
								const float targetX = projected.X() / projected.W();
								if (fabsf(targetX - x) < kLockTolerance)
								{
									const float targetY = projected.Y() / projected.W();
									if (fabsf(targetY - y) < kLockTolerance)
									{
										locked = 1;
									}
								}
							}
						}
						const HUD::MsgParam params[4] =
						{
							HUD::MsgParam((x + 1.0f) * 0.5f * 1000.0f),
							HUD::MsgParam((1.0f - (y + 1.0f) * 0.5f) * 1000.0f),
							HUD::MsgParam(racer),
							HUD::MsgParam(locked)
						};
						RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SMALL_AIR_RETICULE_SHOW, view, params, 4);
						continue;
					}
				}
			}
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SMALL_AIR_RETICULE_HIDE, view, 0, 0);
	}
}

SeManagerViewportOverlay::SeManagerViewportOverlay()
{
	m_iPriority = 0x1000001;
}

SE_RTTI* SeManagerViewportOverlay::GetSE_RTTI() const
{
	return &SeManagerViewportOverlay::m_SE_RTTI;
}

SE_RTTI* SeManagerViewportOverlay::GetSE_RTTIPtr() const
{
	return &SeManagerViewportOverlay::m_SE_RTTI;
}

int SeManagerViewportOverlay::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeManagerViewportOverlay::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeManagerViewportOverlay::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeManagerViewportOverlay::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void SeManagerViewportOverlay::OnPostRenderDisplayLists()
{
	SlRenderer::AddRenderTask(this, &SeManagerViewportOverlay::RenderTaskRenderingComplete, 0, 0);
}

void SeManagerViewportOverlay::RenderTaskOnDeleteObjects(SlRenderContext&, void*)
{
	m_vertexDeclaration.Reset();
	m_material.Reset();
}

SeManagerViewportOverlay::~SeManagerViewportOverlay()
{
	// the vertex declaration and the material are released by their member destructors
}

void SeInstanceViewportOverlayNode::OnRemovedFromGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceViewportOverlayNode::OnRemoveFromSceneManagerTask, 0, 0);
}

void SeInstanceViewportOverlayNode::OnAddedToGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceViewportOverlayNode::OnAddToSceneManagerTask, 0, 0);
}

// Not in the original: a place in a view, in thousandths of the screen off the view's corner, to the HUD's units there
// (SiffScreenFit.h)
static void ViewportOverlay_ToHud(const SeWindowNode* window, float* x, float* y)
{
	const SiffScreenFit::Fit fit = SiffScreenFit::ForView(window->m_rect.m_width / 1000.0f, window->m_rect.m_height / 1000.0f);
	*x = SiffScreenFit::FromScreen(*x / 1000.0f, fit.m_x) * 1000.0f;
	*y = SiffScreenFit::FromScreen(*y / 1000.0f, fit.m_y) * 1000.0f;
}

void SeInstanceViewportOverlayNode::SendHudMessages(unsigned int view, float dt)
{
	if (m_updateData[view].m_reticleActive != 0)
	{
		HUD::MsgParam params[3];
		params[0].m_float = m_updateData[view].m_reticle.X();
		params[1].m_float = m_updateData[view].m_reticle.Y();
		ViewportOverlay_ToHud(m_updateData[view].m_pWindow, &params[0].m_float, &params[1].m_float);
		params[2].m_int = m_updateData[view].m_pReticleTarget != 0;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_RETICULE_SHOW, view, params, 0);
	}
	else
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_RETICULE_HIDE, view, 0, 0);
	}
	const ViewportOverlayTargetGroup& group = m_updateData[view].m_targetGroup;
	if (group.m_active != 0)
	{
		TargetGroupMessage message;
		message.m_x = group.m_position.X();
		message.m_y = group.m_position.Y();
		ViewportOverlay_ToHud(m_updateData[view].m_pWindow, &message.m_x, &message.m_y);
		message.m_highlighted = group.m_highlighted != 0;
		message.m_count = group.m_count;
		for (unsigned int i = 0; i < static_cast<unsigned int>(group.m_count) && i < 5; ++i)
		{
			message.m_points[i][0] = group.m_points[i].X();
			message.m_points[i][1] = group.m_points[i].Y();
			ViewportOverlay_ToHud(m_updateData[view].m_pWindow, &message.m_points[i][0], &message.m_points[i][1]);
			message.m_values[i] = group.m_pointValues[i];
		}
		HUD::MsgParam param;
		param.m_pData = &message;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HOMING_BOLT_RETICULE_SHOW, view, &param, 0);
	}
	else
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HOMING_BOLT_RETICULE_HIDE, view, 0, 0);
	}
	if (m_updateData[view].m_targeting.m_active != 0)
	{
		TargetingMessage message;
		message.m_x = m_updateData[view].m_targeting.m_screen.X();
		message.m_y = m_updateData[view].m_targeting.m_screen.Y();
		message.m_x2 = m_updateData[view].m_targeting.m_screen2.X();
		message.m_y2 = m_updateData[view].m_targeting.m_screen2.Y();
		ViewportOverlay_ToHud(m_updateData[view].m_pWindow, &message.m_x, &message.m_y);
		ViewportOverlay_ToHud(m_updateData[view].m_pWindow, &message.m_x2, &message.m_y2);
		message.m_value = m_updateData[view].m_targeting.m_value;
		HUD::MsgParam param;
		param.m_pData = &message;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HOMING_RETICULE_SET_POSITION, view, &param, 0);
	}
	else
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HOMING_RETICULE_HIDE, view, 0, 0);
	}
	SendMachineGunReticle(view, dt);
}

void SeManagerViewportOverlay::OnPostOnRenderTraversal()
{
	m_instanceLock.Lock();
	const unsigned int count = m_pInstances->size();
	m_instanceLock.Unlock();
	if (count == 0)
	{
		return;
	}
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator tree = m_pInstances->begin(); tree != m_pInstances->end(); ++tree)
	{
		SeNodeBase* const node = tree->second;
		if (node->DerivesFrom(SeInstanceViewportOverlayNode::m_SE_RTTI) != 0 && (node->m_nodeFlags & (SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion)) == 0)
		{
			SeInstanceViewportOverlayNode* const overlay = static_cast<SeInstanceViewportOverlayNode*>(node);
			SlRenderer::AddRenderTask(overlay, &SeInstanceViewportOverlayNode::OnUpdateWriteBufferIndexTask, overlay->m_updateData,
				kNumPostedViewports * sizeof(ViewportOverlayNodeRenderTaskData));
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void SeManagerViewportOverlay::OnDeleteObjects()
{
	SlRenderer::AddRenderTask(this, &SeManagerViewportOverlay::RenderTaskOnDeleteObjects, 0, 0);
	SeManagerBase::OnDeleteObjects();
}

// Each frame the renderables fill their view's render data; the views with a window then tell the
// HUD what to show: the air reticle, the target group, the targeting box and the machine gun's reticle.
// (not in the original: in the draw group they do at each display frame instead: World_FrameUpdate)
void SeInstanceViewportOverlayNode::OnPostUpdate()
{
	if (SeTickRate::g_hudPerFrame == 0)
	{
		PlaceReticules(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
	}
}

void SeInstanceViewportOverlayNode::PlaceReticules(float dt)
{
	if (g_GameConfig.m_replayMode == EReplayMode_Playing || g_GameConfig.IsAllAI() != 0)
	{
		return;
	}
	for (unsigned int i = 0; i < kNumRenderables; ++i)
	{
		ViewportOverlayNodeRenderable* const renderable = m_pRenderables[i];
		if (renderable != 0 && renderable->m_viewport != -1)
		{
			const int view = renderable->m_viewport;
			renderable->UpdateRenderData(&m_updateData[view]);
			m_updateData[view].m_pWindow = RaceHandler::m_pWorld->m_pCameraManager->GetViewportWindow(view).Get();
		}
	}
	for (unsigned int view = 0; view < kNumViews; ++view)
	{
		if (m_updateData[view].m_pWindow != 0)
		{
			SendHudMessages(view, dt);
		}
	}
}

int SeInstanceViewportOverlayNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeManagerViewportOverlay::OnClose()
{
}

void SeManagerViewportOverlay::RenderTaskCreateRenderResources(SlRenderContext& context, void*)
{
	m_vertexDeclaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_vertexDeclaration->SetNumElements(context, 3);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 16, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	m_vertexDeclaration->Create(context);
	if (m_material.Get() == 0)
	{
		m_material = SlMaterial2_Allocate();
		m_material->Instance(context, SlStringIdHash<21>::Calc("simpletex2x.material", kFnvOffsetBasis));
	}
}

int SeManagerViewportOverlay::OnCreateObjects()
{
	SlRenderer::AddRenderTask(this, &SeManagerViewportOverlay::RenderTaskCreateRenderResources, 0, 0);
	return 1;
}
