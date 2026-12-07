#include "Libraries/Race/Source/RacingGame/JumboMapInstance.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SlInput/Common/SlGamepad.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include <windows.h>
#include "Libraries/Race/Source/JumboMapHUD.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SeRender/Common/SeWindow.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include <new>
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SlRender/Common/SlTexture.h"

#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SlRender/Common/SlRenderer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtrBase.h"

#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeTextureManager.h"
#include "RacePosition.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/RaceNodeManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

SePtr<JumboMapHUD> JumboMapHUD_Get();                                  // 0x00668490

class SeMenu;
class SlSceneManager;

// the map's origin and its transform (the focus the scene task takes), both the identity until set
// (the original's JumboMapInstanceNode::m_Origin / m_MapXForm). The rows are stored
// with _mm_store_ps (SlMatrix4's float rows give no __m128 to assign without a cast).
SlSimdMath::SlMatrix4 JumboMapInstanceNode::m_Origin(g_SlMatrix4_Identity);      // 0x00BC6FC0
SlSimdMath::SlMatrix4 JumboMapInstanceNode::m_MapXForm(g_SlMatrix4_Identity);    // 0x00BC7000
SePtr<JumboMapHUD> JumboMapInstanceNode::g_pTheHUD;                               // 0x00BC6FB4
SlSceneRef<JumboMapSceneTask> JumboMapInstanceNode::g_pTheRenderTask;                       // 0x00BC6FBC
SePtr<SeWindowNode> g_JumboMap_Window;                          // 0x00BC7040

int g_JumboMap_bShuttingDown;                                                // 0x00BC6F60

int g_JumboMap_RenderTaskAdded;                                              // 0x00BC6F64

int g_JumboMap_Redraw = 1;                                                // 0x00B62F2C

// Starting the jumbo map: CheckToStart picks the racer (with a game type that allows it):
// in map mode 1 or without a fixed map player (less than 0) the human whose pad is active, else for one local human that human,
// and outside map mode 1 the first racer as an overview. Start shows the HUD (made once; its racer, its zoom = 150) and the map
// on the second screen and queues the render task once.

int g_MapMode;                                                               // 0x00BC6F6C
int JumboMapInstanceNode::m_bNoDRCPlayerMode;                                                     // 0x00BC6F70

// the unit quad's corners (x, 0, z, 1), copied before the focus transform
static const __m128 g_JumboMapSceneTaskMini_corners[4] = {
	{ -1.0f, 0.0f, -1.0f, 1.0f },{ -1.0f, 0.0f, 1.0f, 1.0f },{ 1.0f, 0.0f, -1.0f, 1.0f },{ 1.0f, 0.0f, 1.0f, 1.0f } };
float g_JumboMapSceneTaskMini_viewportY = 170.0f;                              // 0x00B63074  (170)

// The jumbo map each frame: a game type in jumbo map mode 2 asks for map mode 1 (before the scene
// task exists); with the second screen up the map starts once it has textures, then follows its
// racer (the race leader in overview mode). The map looks down along the node's own frame (its x
// and y axes made orthonormal); the view is 150 across (400 in overview), turned with the racer
// unless in overview, and kept inside the node's box (its scaled x/z extents less the view's
// reach). The origin jumps there on a redraw, else eases there; the HUD gets the racer, the view
// size and the origin; the map transform is the projection (mirrored with the track) times the
// origin in the node's space. A change of map texture starts a fade (half a second).

namespace
{
	const float kViewSize = 150.0f;
	const float kOverviewViewSize = 400.0f;
	const float kMapRectX = 30.0f;
	const float kMapRectSize = 280.0f;
	const double kFadeRate = 0.5;

	// (x, 0, z): the box corners across the node's x and z
	const SlSimdConst::Vec4 kBoxLow = { { -1.0f, 0.0f, -1.0f, 0.0f } };
	const SlSimdConst::Vec4 kBoxHigh = { { 1.0f, 0.0f, 1.0f, 0.0f } };
}

// a corner through the focus matrix: (w*row3 + z*row2) + (y*row1 + x*row0)
static inline SlSimdMath::SlVec JumboMapMini_TransformCorner(const SlSimdMath::SlMatrix4& m, const SlSimdMath::SlVec& c)
{
	return (SlSimdMath::SlVec(m.row[3]) * SlSimdMath::Swizzle<0xFF>(c) + SlSimdMath::SlVec(m.row[2]) * SlSimdMath::Swizzle<0xAA>(c)) +
		(SlSimdMath::SlVec(m.row[1]) * SlSimdMath::Swizzle<0x55>(c) + SlSimdMath::SlVec(m.row[0]) * SlSimdMath::Swizzle<0x00>(c));
}

// whether the jumbo map HUD exists / is teleporting (each a reference of its own, dropped at once)
static inline int JumboMapHUD_Exists()
{
	return JumboMapHUD_Get().Get() != 0;
}

static inline bool JumboMapHUD_Teleporting()
{
	return JumboMapHUD_Get()->m_teleport != 0;
}

static inline bool JumboMapHUD_NotTeleporting()
{
	return JumboMapHUD_Get()->m_teleport == 0;
}

// The HUD's map camera (the map's origin, for placing the racer markers)
void JumboMapHUD::SetViewMatrix(const SlSimdMath::SlMatrix4& matrix)
{
	m_mapCamera.row[0] = matrix.row[0];
	m_mapCamera.row[1] = matrix.row[1];
	m_mapCamera.row[2] = matrix.row[2];
	m_mapCamera.row[3] = matrix.row[3];
}

void JumboMapHUD::SetMapRect(float x, float y, float width, float height)
{
	m_wholeMap = 0;
	m_mapHeight = height;
	m_mapWidth = width;
	m_mapX = x;
	m_mapY = y;
}

JumboMapDefinitionNode::JumboMapDefinitionNode()
{
}

SE_RTTI* JumboMapDefinitionNode::GetSE_RTTI() const
{
	return &JumboMapDefinitionNode::m_SE_RTTI;
}

SE_RTTI* JumboMapDefinitionNode::GetSE_RTTIPtr() const
{
	return &JumboMapDefinitionNode::m_SE_RTTI;
}

int JumboMapDefinitionNode::OnReset()
{
	return 1;
}

SeManagerBase* JumboMapDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int JumboMapDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int JumboMapDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void JumboMapDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void JumboMapDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "JumboMap";
}

// nothing of its own: the graph node's (empty) handler, as a tail jump
void JumboMapInstanceNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
}

// The map's origin follows its target: the position by four times the frame time, the rotation by twice
// the frame time along the shorter arc (a straight blend when the two are nearly the same).

void JumboMapInstanceNode::UpdateOrigin(const SlSimdMath::SlMatrix4& target)
{
	using namespace SlSimdMath;

	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	const float positionRate = frameTime * 4.0f;
	const float rotationRate = frameTime + frameTime;

	SlSimdMath::SlVector4 origin;
	{
		const float m00 = m_Origin.row[0].X(), m01 = m_Origin.row[0].Y(), m02 = m_Origin.row[0].Z();
		const float m10 = m_Origin.row[1].X(), m11 = m_Origin.row[1].Y(), m12 = m_Origin.row[1].Z();
		const float m20 = m_Origin.row[2].X(), m21 = m_Origin.row[2].Y(), m22 = m_Origin.row[2].Z();
		const float trace = m22 + m00 + m11;
		if (0.0f < trace)
		{
			const float root = sqrtf(trace + 1.0f);
			const float k = 0.5f / root;
			origin.X() = k * (m12 - m21);
			origin.Y() = (m20 - m02) * k;
			origin.Z() = (m01 - m10) * k;
			origin.W() = 0.5f * root;
		}
		else if (m11 < m00 && m22 < m00)
		{
			const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
			const float k = 0.5f / root;
			origin.X() = root * 0.5f;
			origin.Y() = k * (m10 + m01);
			origin.Z() = (m02 + m20) * k;
			origin.W() = (m12 - m21) * k;
		}
		else if (m11 > m22)
		{
			const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
			const float k = 0.5f / root;
			origin.X() = k * (m10 + m01);
			origin.Y() = root * 0.5f;
			origin.Z() = (m21 + m12) * k;
			origin.W() = (m20 - m02) * k;
		}
		else
		{
			const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
			const float k = 0.5f / root;
			origin.X() = k * (m02 + m20);
			origin.Y() = (m21 + m12) * k;
			origin.Z() = root * 0.5f;
			origin.W() = (m01 - m10) * k;
		}
	}
	SlVector4 current;
	current = SlVec(origin.X(), origin.Y(), origin.Z(), origin.W());
	SlSimdMath::SlVector4 goal;
	{
		const float m00 = target.row[0].X(), m01 = target.row[0].Y(), m02 = target.row[0].Z();
		const float m10 = target.row[1].X(), m11 = target.row[1].Y(), m12 = target.row[1].Z();
		const float m20 = target.row[2].X(), m21 = target.row[2].Y(), m22 = target.row[2].Z();
		const float trace = m22 + m00 + m11;
		if (0.0f < trace)
		{
			const float root = sqrtf(trace + 1.0f);
			const float k = 0.5f / root;
			goal.X() = k * (m12 - m21);
			goal.Y() = (m20 - m02) * k;
			goal.Z() = (m01 - m10) * k;
			goal.W() = 0.5f * root;
		}
		else if (m11 < m00 && m22 < m00)
		{
			const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
			const float k = 0.5f / root;
			goal.X() = root * 0.5f;
			goal.Y() = k * (m10 + m01);
			goal.Z() = (m02 + m20) * k;
			goal.W() = (m12 - m21) * k;
		}
		else if (m11 > m22)
		{
			const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
			const float k = 0.5f / root;
			goal.X() = k * (m10 + m01);
			goal.Y() = root * 0.5f;
			goal.Z() = (m21 + m12) * k;
			goal.W() = (m20 - m02) * k;
		}
		else
		{
			const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
			const float k = 0.5f / root;
			goal.X() = k * (m02 + m20);
			goal.Y() = (m21 + m12) * k;
			goal.Z() = root * 0.5f;
			goal.W() = (m01 - m10) * k;
		}
	}
	const SlVec wanted = SlVec(goal.X(), goal.Y(), goal.Z(), goal.W());
	SlVec from = current;
	float cosine = Dot4(wanted, from).X();
	if (cosine < 0.0f)
	{
		cosine = -cosine;
		from = SlVec::Zero() - from;
	}
	float currentWeight;
	float wantedWeight;
	if (static_cast<double>(cosine) < static_cast<double>(kSlerpLimit))
	{
		const float angle = acosf(cosine);
		const float scale = 1.0f / sinf(angle);
		currentWeight = sinf((1.0f - rotationRate) * angle) * scale;
		wantedWeight = sinf(angle * rotationRate) * scale;
	}
	else
	{
		currentWeight = 1.0f - rotationRate;
		wantedWeight = rotationRate;
	}
	const SlVec blended = SlVec::Splat(currentWeight) * from + SlVec::Splat(wantedWeight) * wanted;
	const SlVec targetPosition = target.row[3];
	const SlVec originPosition = m_Origin.row[3];
	const SlVec position = (targetPosition - originPosition) * SlVec(positionRate, positionRate, positionRate, 1.0f) + originPosition;
	SlVector4 rotation;
	rotation = Normalise4(blended);
	SlVec row0;
	SlVec row1;
	SlVec row2;
	QuaternionRows(rotation, row0, row1, row2);
	m_Origin.row[0] = row0;
	m_Origin.row[1] = row1;
	m_Origin.row[2] = row2;
	m_Origin.row[3] = SetW(position, SlVec(cOne));
}

void JumboMapSceneTask::SetFocusXForm(const SlSimdMath::SlMatrix4& focus)
{
	m_lock.Lock();
	m_focus = focus;
	m_focusChanged = 0;
	m_lock.Unlock();
}

JumboMapDefinitionNode::~JumboMapDefinitionNode()
{
}

void JumboMapInstanceNode::OnWorldEnd()
{
	if (g_pTheHUD != 0)
	{
		g_pTheHUD->TimeToDie();
	}
}

void JumboMapInstanceNode::OnRender()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 && !g_pTheRenderTask.IsNull())
	{
		g_pTheRenderTask->SetFocusXForm(m_MapXForm);
	}
}

// flags 0x2000 and 0x100 cleared; outside the editor the world knows its jumbo map; then
// the base class's OnCreate, which returns 1
int JumboMapInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	g_JumboMap_bShuttingDown = 0;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 && RaceHandler::m_pWorld != 0)
	{
		RaceHandler::m_pWorld->m_pJumboMap = this;
	}
	return SeInstanceNode::OnCreate();
}

// the scene task leaves the jumbo map window's user task list (once: g_JumboMap_RenderTaskAdded says it
// is in) and the window reference is dropped
void JumboMapInstanceNode::RenderTask_Remove(SlRenderContext& context, void*)
{
	if (g_JumboMap_RenderTaskAdded == 0 || g_pTheRenderTask.IsNull() || g_JumboMap_Window == 0)
	{
		return;
	}
	// the converted reference is a temporary: released before the window is (0x006682E0)
	g_JumboMap_Window->RemoveUserRenderTask(context, SlSceneRef<SlSceneTask>(g_pTheRenderTask));
	g_JumboMap_Window = static_cast<SeWindowNode*>(0);
	g_JumboMap_RenderTaskAdded = 0;
}

// The second screen's scene and window, as the jumbo map uses them.
SePtr<SeWindowNode > SecondaryScreenManager::GetWindow()
{
	return m_window;
}

// the node leaves the graph it is in and goes under the scene
void SecondaryScreenManager::AddToScene(SePtr<SeInstanceNode > node)
{
	node->RemoveFromGraph(1);
	const SePtr<SeGraphNode > child(node.Get());
	m_pScene->AddChildTail(child);
}

SePtr<JumboMapHUD> JumboMapHUD_Get()
{
	return SePtr<JumboMapHUD>(JumboMapInstanceNode::g_pTheHUD);
}

// the scene task's map textures: the current one and the outgoing one
void JumboMapSceneTask::SetMapTexture(SlResPtr<SlTexture> texture)
{
	m_mapTexture = texture;
}

void JumboMapSceneTask::SetPreviousMapTexture(SlResPtr<SlTexture> texture)
{
	m_previousMapTexture = texture;
}

SlResPtr<SlTexture> JumboMapSceneTask::GetMapTexture() const
{
	return m_mapTexture;
}

// The node's members: four strings (0x20 apart), eight node references (8 apart), four map textures,
// the scene task reference, the followed racer and "started". Making a node resets the map mode and
// the overview flag.
JumboMapInstanceNode::JumboMapInstanceNode()
{
	m_pRacer = 0;
	m_started = 0;
	g_MapMode = 0;
	JumboMapInstanceNode::m_bNoDRCPlayerMode = 0;
}

JumboMapInstanceNode::~JumboMapInstanceNode()
{
}

SE_RTTI* JumboMapInstanceNode::GetSE_RTTI() const
{
	return &JumboMapInstanceNode::m_SE_RTTI;
}

SE_RTTI* JumboMapInstanceNode::GetSE_RTTIPtr() const
{
	return &JumboMapInstanceNode::m_SE_RTTI;
}

SeManagerBase* JumboMapInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int JumboMapInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int JumboMapInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void JumboMapInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SlResPtr<SlTexture> JumboMapInstanceNode::GetMapTexture()
{
	SlResPtr<SlTexture> textures[4];
	textures[0] = m_mapTextureRes1;
	textures[1] = m_mapTextureRes2;
	textures[2] = m_mapTextureRes3;
	textures[3] = m_mapTextureRes4;
	int level = 0;
	if (RaceHandler::m_pWorld != 0 && m_pRacer != 0)
	{
		level = m_pRacer->m_pRacerStats->m_currentLap;
		level = level < 0 ? 0 : level;
		if (level > 3)
		{
			level = 3;
		}
		while (level != 0 && textures[level].Get() == 0)
		{
			--level;
		}
	}
	return textures[level];
}

JumboMapSceneTask::JumboMapSceneTask()
{
	m_aspect = 1.0f;
	m_unknown17C = 0;
	m_fade = 0.0f;
	m_teleportFade = 0.0f;
	m_focusChanged = 0;
	m_name = "JumboMap::SceneTask";
}

// Class ids of the render / scene tasks: allocated on first use from the global counter
// into a function-local static (a guard bit and the id). Is compares an id with
// the class's own and then with its base's (inlined).

int JumboMapSceneTask::Id() const
{
	return JumboMapSceneTask::ClassId();
}

int JumboMapSceneTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(JumboMapSceneTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

// the material's two texture slots emptied, then the map textures and the material dropped
void JumboMapSceneTask::Destroy(SlRenderContext& context)
{
	{
		const SlResPtr<SlTexture> none;
		m_material->SetTexture(context, 0, &none);
	}
	{
		const SlResPtr<SlTexture> none;
		m_material->SetTexture(context, 1, &none);
	}
	m_mapTexture.Reset();
	m_previousMapTexture.Reset();
	m_material.Reset();
}

// the target is let go first; its members and the lock follow
JumboMapSceneTask::~JumboMapSceneTask()
{
	m_target.Reset();
}

int JumboMapSceneTaskMini::Id() const
{
	return JumboMapSceneTaskMini::ClassId();
}

int JumboMapSceneTaskMini::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(JumboMapSceneTaskMini::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

// the scene task's factory (a counted reference out) and its render-thread deletion

SlSceneRef<JumboMapSceneTask> JumboMapSceneTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(0x1A0, 0x10);
	return SlSceneRef<JumboMapSceneTask>(new (memory) JumboMapSceneTask());
}

SePtr<SeInstanceNode > JumboMapDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<JumboMapInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<JumboMapInstanceNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode >(instance.Get());
}

void JumboMapInstanceNode::OnTrigger()
{
	SeNodeBase* const node = static_cast<SeNodeBase*>(this);
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
	const SlResPtr<SlTexture> texture = GetMapTexture();
	if (texture.Get() != 0)
	{
		g_pTheRenderTask->m_fade = 0.0f;
		g_pTheRenderTask->SetMapTexture(texture);
	}
	g_JumboMap_Redraw = 1;
}

void JumboMapInstanceNode::RenderTask_Add(SlRenderContext& context, void*)
{
	if (g_JumboMap_RenderTaskAdded != 0 || g_pTheRenderTask.IsNull() || g_JumboMap_Window == 0 || g_pTheHUD == 0)
	{
		return;
	}
	float width = static_cast<float>(g_JumboMap_Window->GetTargetTexture(context)->m_width);
	float height = static_cast<float>(g_JumboMap_Window->GetTargetTexture(context)->m_height);
	g_pTheHUD->m_width = width;
	g_pTheHUD->m_height = height;
	if (g_MapMode == 1)
	{
		g_pTheHUD->m_width = width;
		g_pTheHUD->m_height = width;
		height = 280.0f;
		width = 280.0f;
	}
	g_pTheRenderTask->m_aspect = height / width;
	g_JumboMap_Window->AddUserRenderTask(context, SlSceneRef<SlSceneTask>(g_pTheRenderTask));
	g_JumboMap_RenderTaskAdded = 1;
}

void JumboMapInstanceNode::RenderTask_Delete(SlRenderContext& context, void*)
{
	if (!g_pTheRenderTask.IsNull())
	{
		g_pTheRenderTask->Destroy(context);
		g_pTheRenderTask = SlSceneRef<JumboMapSceneTask>();
	}
}

// OnCreatedObjectFromFile: the four map textures named in the file are looked up among the texture
// definitions; each one found replaces that map's node and texture, and if any did the instance is
// created again.
int JumboMapInstanceNode::OnCreatedObjectFromFile()
{
	int changed = 0;
	SePtr<SeDefinitionTextureNode> found = SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(FnvHashString(m_name1.AsChar()));
	m_started = 0;
	if (found.Get() != 0)
	{
		m_mapTexture1 = found;
		m_mapTextureRes1 = found->GetTexture();
		changed = 1;
	}
	found = SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(FnvHashString(m_name2.AsChar()));
	if (found.Get() != 0)
	{
		m_mapTexture2 = found;
		m_mapTextureRes2 = found->GetTexture();
		changed = 1;
	}
	found = SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(FnvHashString(m_name3.AsChar()));
	if (found.Get() != 0)
	{
		m_mapTexture3 = found;
		m_mapTextureRes3 = found->GetTexture();
		changed = 1;
	}
	found = SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(FnvHashString(m_name4.AsChar()));
	if (found.Get() != 0)
	{
		m_mapTexture4 = found;
		m_mapTextureRes4 = found->GetTexture();
		changed = 1;
	}
	if (changed != 0)
	{
		OnCreate();
	}
	return 1;
}

void JumboMapInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("MapTexture1", SeDataType(2582, 0, 0x7FFFFFFF), &m_mapTexture1, 1, -1, -1, 0)->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	attributes->AddChild("MapTexture2", SeDataType(2582, 0, 0x7FFFFFFF), &m_mapTexture2, 1, -1, -1, 0)->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	attributes->AddChild("MapTexture3", SeDataType(2582, 0, 0x7FFFFFFF), &m_mapTexture3, 1, -1, -1, 0)->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	attributes->AddChild("MapTexture4", SeDataType(2582, 0, 0x7FFFFFFF), &m_mapTexture4, 1, -1, -1, 0)->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
}
int JumboMapInstanceNode::OnReset()
{
	const int result = SeInstanceTransformNode::OnReset();
	if ((m_nodeFlags & SeNodeBaseFlag_Enabled) != 0)
	{
		const SlResPtr<SlTexture> texture = GetMapTexture();
		if (texture.Get() != 0 && !g_pTheRenderTask.IsNull())
		{
			g_pTheRenderTask->m_fade = 0.0f;
			g_pTheRenderTask->SetMapTexture(texture);
		}
	}
	g_JumboMap_Redraw = 1;
	return result;
}

// A quad over the whole target, half a texel off, with the given corner texture coordinates (four pairs:
// top left, bottom left, top right, bottom right) or the whole texture.

void JumboMapSceneTask::DrawFullScreenQuad(SlRenderContext& context, const SlResPtr<SlTexture>& target, const uv* uvs)
{
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_material = m_material;
	params.m_declaration = m_declaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	uv corner0;
	uv corner1;
	uv corner2;
	uv corner3;
	if (uvs != 0)
	{
		corner0 = uvs[0];
		corner1 = uvs[1];
		corner2 = uvs[2];
		corner3 = uvs[3];
	}
	else
	{
		// the whole texture
		corner0.u = 0.0f;
		corner0.v = 0.0f;
		corner1.u = 0.0f;
		corner1.v = 1.0f;
		corner2.u = 1.0f;
		corner2.v = 0.0f;
		corner3.u = 1.0f;
		corner3.v = 1.0f;
	}
	float* vertices = 0;
	unsigned short* indices = 0;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	vertices[0] = -1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[1] = 1.0f / static_cast<float>(target->m_height) + 1.0f;
	vertices[2] = 0.0f;
	vertices[3] = corner0.u;
	vertices[4] = corner0.v;
	vertices[5] = -1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[6] = 1.0f / static_cast<float>(target->m_height) - 1.0f;
	vertices[7] = 0.0f;
	vertices[8] = corner1.u;
	vertices[9] = corner1.v;
	vertices[10] = 1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[11] = 1.0f / static_cast<float>(target->m_height) + 1.0f;
	vertices[12] = 0.0f;
	vertices[13] = corner2.u;
	vertices[14] = corner2.v;
	vertices[15] = 1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[16] = 1.0f / static_cast<float>(target->m_height) - 1.0f;
	vertices[17] = 0.0f;
	vertices[18] = corner3.u;
	vertices[19] = corner3.v;
	indices[0] = 2;
	indices[1] = 1;
	indices[2] = 0;
	indices[3] = 3;
	indices[4] = 1;
	indices[5] = 2;
	platform->End(context);
}

SlSceneRef<JumboMapSceneTaskMini> JumboMapSceneTaskMini_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(0x1A0, 0x10);
	return SlSceneRef<JumboMapSceneTaskMini>(new (memory) JumboMapSceneTaskMini);
}

// Deletion: the map (when started) and the HUD (told it is time to die) leave the graph (with 1),
// the HUD reference goes, the render task is removed and deleted on the render thread,
// and the first four node references go with the map textures before the base class's turn.
int JumboMapInstanceNode::OnScheduledForDeletion()
{
	g_JumboMap_bShuttingDown = 1;
	if (m_started != 0)
	{
		SePtr<JumboMapInstanceNode >(this)->RemoveFromGraph(1);
		m_started = 0;
	}
	if (g_pTheHUD != 0)
	{
		g_pTheHUD->TimeToDie();
		SePtr<JumboMapHUD >(g_pTheHUD)->RemoveFromGraph(1);
		g_pTheHUD = static_cast<JumboMapHUD*>(0);
	}
	if (!g_pTheRenderTask.IsNull())
	{
		SlRenderer::AddRenderTask(this, &JumboMapInstanceNode::RenderTask_Remove, 0, 0);
		SlRenderer::AddRenderTask(this, &JumboMapInstanceNode::RenderTask_Delete, 0, 0);
	}
	m_mapTexture1 = static_cast<SeDefinitionTextureNode*>(0);
	m_mapTextureRes1.Reset();
	m_mapTexture2 = static_cast<SeDefinitionTextureNode*>(0);
	m_mapTextureRes2.Reset();
	m_mapTexture3 = static_cast<SeDefinitionTextureNode*>(0);
	m_mapTextureRes3.Reset();
	m_mapTexture4 = static_cast<SeDefinitionTextureNode*>(0);
	m_mapTextureRes4.Reset();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// the jumbo map: for the first four frames after a focus change the HUD's teleport is stopped
// (unless it is teleporting) and the second fade kept at 0 or above, afterwards started (when it
// is) and kept at 1 or below; then the secondary screen's target, a viewport covering it, both
// map textures (clamped point sampling on the first), fade constants, and the focus-transformed
// unit quad as UVs, as for the mini map
void JumboMapSceneTask::Process(SlRenderContext& context, SlSceneManager*)
{
	if (m_focusChanged++ > 3)
	{
		if (JumboMapHUD_Exists() && JumboMapHUD_Teleporting())
		{
			JumboMapHUD_Get()->StartTeleport();
		}
		if (m_teleportFade > 1.0f)
		{
			m_teleportFade = 1.0f;
		}
	}
	else
	{
		if (JumboMapHUD_Exists() && JumboMapHUD_NotTeleporting())
		{
			JumboMapHUD_Get()->StopTeleport();
		}
		if (m_teleportFade < 0.0f)
		{
			m_teleportFade = 0.0f;
		}
	}

	m_target = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->GetWindow()->GetTargetTexture(context);
	m_renderTarget.m_colour[0].m_texture = m_target;

	const unsigned int width = m_target->m_width;
	const unsigned int height = m_target->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);

	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	m_material->SetTexture(context, 0, &m_mapTexture);
	m_material->SetTexture(context, 1, &m_previousMapTexture);

	const SlResPtr<SlSampler> sampler = m_material->GetSampler(context, 0);
	SlSamplerState state;
	state.SetAddressU(0);
	state.SetAddressV(0);
	state.SetMinFilter(0);
	state.SetMagFilter(0);
	sampler->SetSamplerState(context, state);

	SlConstantBuffer* const buffer = m_material->m_pConstantBuffers[0];
	float* data;
	if (buffer != 0)
	{
		buffer->m_locked = 1;
		data = buffer->m_platform.Lock(context);
	}
	else
	{
		data = 0;
	}
	data[0] = m_fade;
	data[4] = m_teleportFade;
	if (m_material->m_pConstantBuffers[0] != 0)
	{
		m_material->m_pConstantBuffers[0]->m_locked = 0;
	}

	const SlSimdMath::SlVector4 corners[4] = { SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[0]), SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[1]),
												  SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[2]), SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[3]) };
	SlSimdMath::SlVector4 points[4];
	m_lock.Lock();
	points[0] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[0]));
	points[1] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[1]));
	points[2] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[2]));
	points[3] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[3]));
	m_lock.Unlock();

	// each corner's x and z moved from [-1, 1] to [0, 1]
	const float one = 1.0f;
	JumboMapSceneTask::uv uvs[4];
	uvs[0].u = (SlSimdMath::SlVec(points[0]).X() + one) * 0.5f;
	uvs[0].v = (SlSimdMath::SlVec(points[0]).Z() + one) * 0.5f;
	uvs[1].u = (SlSimdMath::SlVec(points[1]).X() + one) * 0.5f;
	uvs[1].v = (SlSimdMath::SlVec(points[1]).Z() + one) * 0.5f;
	uvs[2].u = (SlSimdMath::SlVec(points[2]).X() + one) * 0.5f;
	uvs[2].v = (SlSimdMath::SlVec(points[2]).Z() + one) * 0.5f;
	uvs[3].u = (SlSimdMath::SlVec(points[3]).X() + one) * 0.5f;
	uvs[3].v = (SlSimdMath::SlVec(points[3]).Z() + one) * 0.5f;
	DrawFullScreenQuad(context, m_target, uvs);

	SlRenderer::PopViewport(context);
	SlRenderStateManager::PopState(context, 1);
	SlDisplay::EndScene(context, 0);
}

// the mini map: the secondary screen's target, a 280x280 viewport at (30, y), both map textures
// (clamped point sampling on the first), fade constants, and the focus-transformed unit quad as UVs
void JumboMapSceneTaskMini::Process(SlRenderContext& context, SlSceneManager*)
{
	m_target = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->GetWindow()->GetTargetTexture(context);
	m_renderTarget.m_colour[0].m_texture = m_target;

	const unsigned int y = static_cast<unsigned int>(g_JumboMapSceneTaskMini_viewportY);
	m_viewport.m_x = 0x1E;
	m_viewport.m_width = 0x118;
	m_viewport.m_height = 0x118;
	m_viewport.m_y = static_cast<unsigned short>(y);
	m_viewport.m_scissorX = 0x1E;
	m_viewport.m_scissorY = static_cast<unsigned short>(y);
	m_viewport.m_scissorWidth = 0x118;
	m_viewport.m_scissorHeight = 0x118;

	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	m_material->SetTexture(context, 0, &m_mapTexture);
	m_material->SetTexture(context, 1, &m_previousMapTexture);

	const SlResPtr<SlSampler> sampler = m_material->GetSampler(context, 0);
	SlSamplerState state;
	state.SetAddressU(0);
	state.SetAddressV(0);
	state.SetMinFilter(0);
	state.SetMagFilter(0);
	sampler->SetSamplerState(context, state);

	SlConstantBuffer* const buffer = m_material->m_pConstantBuffers[0];
	float* data;
	if (buffer != 0)
	{
		buffer->m_locked = 1;
		data = buffer->m_platform.Lock(context);
	}
	else
	{
		data = 0;
	}
	data[0] = m_fade;
	data[4] = m_teleportFade;
	if (m_material->m_pConstantBuffers[0] != 0)
	{
		m_material->m_pConstantBuffers[0]->m_locked = 0;
	}

	const SlSimdMath::SlVector4 corners[4] = { SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[0]), SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[1]),
												  SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[2]), SlSimdMath::SlVec(g_JumboMapSceneTaskMini_corners[3]) };
	SlSimdMath::SlVector4 points[4];
	m_lock.Lock();
	points[0] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[0]));
	points[1] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[1]));
	points[2] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[2]));
	points[3] = JumboMapMini_TransformCorner(m_focus, SlSimdMath::SlVec(corners[3]));
	m_lock.Unlock();

	// each corner's x and z moved from [-1, 1] to [0, 1]
	const float one = 1.0f;
	JumboMapSceneTask::uv uvs[4];
	uvs[0].u = (SlSimdMath::SlVec(points[0]).X() + one) * 0.5f;
	uvs[0].v = (SlSimdMath::SlVec(points[0]).Z() + one) * 0.5f;
	uvs[1].u = (SlSimdMath::SlVec(points[1]).X() + one) * 0.5f;
	uvs[1].v = (SlSimdMath::SlVec(points[1]).Z() + one) * 0.5f;
	uvs[2].u = (SlSimdMath::SlVec(points[2]).X() + one) * 0.5f;
	uvs[2].v = (SlSimdMath::SlVec(points[2]).Z() + one) * 0.5f;
	uvs[3].u = (SlSimdMath::SlVec(points[3]).X() + one) * 0.5f;
	uvs[3].v = (SlSimdMath::SlVec(points[3]).Z() + one) * 0.5f;
	DrawFullScreenQuad(context, m_target, uvs);

	SlRenderer::PopViewport(context);
	SlRenderStateManager::PopState(context, 1);
	SlDisplay::EndScene(context, 0);
}

void JumboMapSceneTask::Create(SlRenderContext& context)
{
	m_renderState.m_masks[0] |= 0x2C000000;
	m_renderState.m_bits.m_depthEnable = 0;
	m_renderState.m_bits2.m_depthEnable = 0;
	m_renderState.m_bits.m_depthWriteEnable = 0;
	m_renderState.m_bits2.m_depthWriteEnable = 0;
	m_renderState.m_bits.m_cullEnable = 0;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_clear.m_colour[2] = 0.0f;
	m_clear.m_colour[1] = 1.0f;
	m_clear.m_colour[0] = 0.0f;
	m_clear.m_colour[3] = 0.0f;
	m_clear.m_flags = kClear_ColourMask;
	const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<18>::Calc("jumbomap.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	m_material = SlMaterial2_Allocate();
	m_material->Instance(context, source);
	m_declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_declaration->SetNumElements(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	m_declaration->Create(context);
	m_fade = 0.0f;
	m_teleportFade = 0.0f;
}

void JumboMapInstanceNode::RenderTask_Create(SlRenderContext& context, void* data)
{
	if (!g_pTheRenderTask.IsNull())
	{
		return;
	}
	if (g_MapMode == 0)
	{
		g_pTheRenderTask = JumboMapSceneTask_Create();
	}
	else if (g_MapMode == 1)
	{
		g_pTheRenderTask = JumboMapSceneTaskMini_Create();
	}
	else
	{
		return;
	}
	if (!g_pTheRenderTask.IsNull())
	{
		g_pTheRenderTask->Create(context);
		g_pTheRenderTask->m_enabled = 0;
		RenderTask_Add(context, data);
	}
}

void JumboMapInstanceNode::Start(int racerIndex)
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return;
	}
	g_JumboMap_bShuttingDown = 0;
	Racer* const racer = (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[racerIndex];
	m_pRacer = racer;
	if (racer == 0)
	{
		return;
	}
	racer->m_onJumboMap = 1;
	SePtr<JumboMapHUD >& hud = g_pTheHUD;
	if (hud.Get() == 0)
	{
		hud = SeCreateNode<JumboMapHUD>();
		hud->m_pRacer = m_pRacer;
		hud->m_viewSize = 150.0f;
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddToScene(SePtr<SeInstanceNode >(static_cast<SeInstanceNode*>(hud.Get())));
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddToScene(SePtr<SeInstanceNode >(static_cast<SeInstanceNode*>(this)));
	m_started = 1;
	if (g_JumboMap_Window == 0)
	{
		g_JumboMap_Window = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->GetWindow();
	}
	if (g_pTheRenderTask.IsNull())
	{
		SlRenderer::AddRenderTask(this, &JumboMapInstanceNode::RenderTask_Create, 0, 0);
	}
	g_JumboMap_Redraw = 1;
}

void JumboMapInstanceNode::CheckToStart()
{
	if (RaceHandler::m_pWorld == 0 || RaceHandler::m_iNumActiveRacers <= 0 || RaceHandler::m_pGameType == 0)
	{
		return;
	}
	if (RaceHandler::m_pGameType->GetJumboMapMode() == 0)
	{
		return;
	}
	int active = -1;
	int human = -1;
	const bool noFixedPlayer = g_GameConfig.m_secondaryScreenUser < 0;
	if (noFixedPlayer || g_MapMode == 1)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
			{
				return;
			}
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer == 0)
			{
				return;
			}
			if (racer->IsHumanControlled())
			{
				SlGamepad* const pad = racer->GetGamepad();
				if (pad == 0)
				{
					return;
				}
				human = i;
				if (pad->IsViewport() != 0)
				{
					active = i;
				}
			}
		}
	}
	m_bNoDRCPlayerMode = 0;
	if (active != -1)
	{
		Start(active);
		return;
	}
	if (!noFixedPlayer)
	{
		return;
	}
	if (RaceHandler::GetNumLocalHumanRacers() == 1)
	{
		Start(human);
	}
	if (g_MapMode != 1)
	{
		m_bNoDRCPlayerMode = 1;
		Start(0);
	}
}

void JumboMapInstanceNode::OnUpdate()
{
	using namespace SlSimdMath;
	if (g_pTheRenderTask.IsNull() && RaceHandler::m_pGameType != 0 && RaceHandler::m_pGameType->GetJumboMapMode() == 2)
	{
		g_MapMode = 1;
	}
	if (g_JumboMap_bShuttingDown != 0 || SeApp::ms_pSingleton->m_settings.m_toolMode != 0 ||
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pGamepad == 0)
	{
		return;
	}
	if (m_mapTextureRes1.Get() != 0 && m_pRacer == 0)
	{
		CheckToStart();
	}
	if (g_JumboMap_RenderTaskAdded == 0 || g_pTheRenderTask.IsNull() || RaceHandler::IsGameStopped() != 0 || m_pRacer == 0)
	{
		return;
	}
	const int overview = m_bNoDRCPlayerMode;
	if (overview != 0)
	{
		Racer* const leader = RaceHandler::GetCar(RaceHandler::m_pRacePositions[0].m_racer);
		if (leader != 0 && leader != m_pRacer)
		{
			m_pRacer = leader;
		}
	}
	const int turnWithRacer = m_bNoDRCPlayerMode == 0;

	// the node's frame: its x axis, then z and y from x and its y axis
	const SlVec xAxis = Normalise3(SlVec(m_world.row[0]));
	const SlVec yAxis = Normalise3(SlVec(m_world.row[1]));
	const SlVec zAxis = Cross3(xAxis, yAxis);
	const SlVec upAxis = Cross3(zAxis, xAxis);
	const SlMat basis(xAxis, upAxis, zAxis, SlVec(g_SlVector4_Origin));
	const SlMat toLocal = Transpose(basis);

	// the node's box in its frame (the scale on the diagonal made positive)
	SlMatrix4 box;
	Transform(SlVec(m_world.row[0]), toLocal).Store(box.row[0]);
	Transform(SlVec(m_world.row[1]), toLocal).Store(box.row[1]);
	Transform(SlVec(m_world.row[2]), toLocal).Store(box.row[2]);
	box.row[0].X() = fabsf(box.row[0].X());
	box.row[1].Y() = fabsf(box.row[1].Y());
	box.row[2].Z() = fabsf(box.row[2].Z());
	const SlVec boxLow = SplatX(ConstantAt(&kBoxLow)) * SlVec(box.row[0]) + SplatY(ConstantAt(&kBoxLow)) * SlVec(box.row[1]) +
		SplatZ(ConstantAt(&kBoxLow)) * SlVec(box.row[2]);
	const SlVec boxHigh = SplatX(ConstantAt(&kBoxHigh)) * SlVec(box.row[0]) + SplatY(ConstantAt(&kBoxHigh)) * SlVec(box.row[1]) +
		SplatZ(ConstantAt(&kBoxHigh)) * SlVec(box.row[2]);

	float viewSize = kViewSize;
	if (overview != 0)
	{
		viewSize = kOverviewViewSize;
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	g_pTheRenderTask->m_enabled =
		(SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary == 0 && g_JumboMap_RenderTaskAdded != 0 && g_JumboMap_bShuttingDown == 0) ? 1 : 0;

	// the frame the view turns with: the racer's, or the node's own in overview
	SlMatrix4 frame;
	if (turnWithRacer != 0)
	{
		const SeInstanceTransformNode* const entity = m_pRacer->GetEntity(::eVehicleType_Current);
		frame.row[0] = entity->m_world.row[0];
		frame.row[1] = entity->m_world.row[1];
		frame.row[2] = entity->m_world.row[2];
	}
	else
	{
		basis.r[0].Store(frame.row[0]);
		basis.r[1].Store(frame.row[1]);
		basis.r[2].Store(frame.row[2]);
	}
	const SlVec position(m_pRacer->GetPhysPosition());
	const float mirror = (g_GameConfig.m_mirrored != 0) ? -1.0f : 1.0f;
	const float reach = -viewSize;
	const SlMat projection(SlVec(reach * mirror, 0.0f, 0.0f, 0.0f), SlVec(0.0f, viewSize, 0.0f, 0.0f),
		SlVec(0.0f, 0.0f, g_pTheRenderTask->m_aspect * reach, 0.0f), SlVec(cWAxis));

	// the frame and the racer in the node's frame
	const SlVec centre(m_world.row[3]);
	const SlVec target = Transform(position - centre, toLocal);
	SlMatrix4 view;
	Transform(SlVec(frame.row[0]), toLocal).Store(view.row[0]);
	Transform(SlVec(frame.row[1]), toLocal).Store(view.row[1]);
	Transform(SlVec(frame.row[2]), toLocal).Store(view.row[2]);
	SlVec side(view.row[0]);
	SlVec up(view.row[1]);
	SlVec forward(view.row[2]);
	if (turnWithRacer != 0)
	{
		// level: the racer's heading across the map, then up and forward square to it
		view.row[2].Y() = 0.0f;
		const SlVec heading = Normalise3(SlVec(view.row[2]));
		side = Normalise3(Cross3(SlVec(cYAxis), heading));
		forward = Cross3(side, Normalise3(SlVec(cYAxis)));
		up = Cross3(forward, side);
	}

	// the view's reach across the map, kept inside the box
	const float depth = g_pTheRenderTask->m_aspect * viewSize;
	const float nearDepth = reach * g_pTheRenderTask->m_aspect;
	const SlVec nearLeft(-viewSize, 0.0f, nearDepth, 0.0f);
	const SlVec nearRight(viewSize, 0.0f, reach * g_pTheRenderTask->m_aspect, 0.0f);
	const SlVec farLeft(-viewSize, 0.0f, g_pTheRenderTask->m_aspect * viewSize, 0.0f);
	const SlVec farRight(viewSize, 0.0f, depth, 0.0f);
	SlVec extent = Max(SplatX(nearLeft) * side + SplatY(nearLeft) * up + SplatZ(nearLeft) * forward,
		SplatX(nearRight) * side + SplatY(nearRight) * up + SplatZ(nearRight) * forward);
	extent = Max(extent, SplatX(farLeft) * side + SplatY(farLeft) * up + SplatZ(farLeft) * forward);
	extent = Max(extent, SplatX(farRight) * side + SplatY(farRight) * up + SplatZ(farRight) * forward);
	const SlVec clamped = Min(Max(target, boxLow + extent), boxHigh - extent);

	// back to the world: the origin the map follows
	const SlMat origin(Transform(side, basis), Transform(up, basis), Transform(forward, basis),
		centre + Transform(clamped, basis));
	SlMatrix4 wanted;
	origin.Store(wanted);
	if (g_JumboMap_Redraw != 0)
	{
		origin.Store(m_Origin);
		g_JumboMap_Redraw = 0;
	}
	else
	{
		UpdateOrigin(wanted);
	}
	if (g_pTheHUD != 0)
	{
		g_pTheHUD->m_pRacer = m_pRacer;
		g_pTheHUD->m_viewSize = viewSize;
		g_pTheHUD->SetViewMatrix(m_Origin);
		if (g_MapMode == 1)
		{
			g_pTheHUD->SetMapRect(kMapRectX, g_JumboMapSceneTaskMini_viewportY, kMapRectSize, kMapRectSize);
		}
		g_pTheHUD->UpdateHUD(g_MapMode == 0);
	}
	Multiply(projection, Multiply(SlMat(m_Origin), Inverse(SlMat(m_world)))).Store(m_MapXForm);

	// a new map texture fades in over the old one
	const SlResPtr<SlTexture> texture = GetMapTexture();
	if (g_pTheRenderTask->GetMapTexture().Get() != texture.Get())
	{
		g_pTheRenderTask->m_fade = 1.0f;
		g_pTheRenderTask->SetPreviousMapTexture(g_pTheRenderTask->GetMapTexture());
		g_pTheRenderTask->SetMapTexture(texture);
	}
	float fade = g_pTheRenderTask->m_fade;
	if (fade > 0.0f)
	{
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		fade = static_cast<float>(fade - frameTime * kFadeRate);
		g_pTheRenderTask->m_fade = (fade >= 0.0f) ? fade : 0.0f;
	}
}
