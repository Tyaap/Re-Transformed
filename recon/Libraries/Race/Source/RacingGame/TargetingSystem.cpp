// The targeting service follows the racer's locator on the ground weapons and draws a box around
// the racer it has picked. It keeps its owner twice: as the service object and in the locator.
#include "CameraManager.h"
#include "CollisionTypes.h"
#include "Libraries/Race/Source/Inventory.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeRender/Common/SeCamera.h"
#include "ViewportOverlayNode.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "TargetingSystem.h"
#include "WeaponLauncherManager.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponTargetLocator.h"
#include "Libraries/Race/Source/World.h"
#include "SeCore/Common/SePtr.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "ViewportOverlayNodeRenderTaskData.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

namespace
{
	// the smallest box drawn around a target, in pixels of width
	float s_minBoxWidth = 45.0f;  // 0x00BB0B34
}

// InitialiseService finds the racer's inventory in its service list and resets the target locator.
void TargetingSystem::InitialiseService()
{
	if (m_pRacer == 0)
	{
		return;
	}
	m_pInventory = static_cast<Inventory*>(m_pRacer->m_services.GetService(ServiceHash_INVENTORY));
	m_initialised = 1;
	m_targetLocator.Reset();
}

void TargetingSystem::SetServiceObject(void* owner)
{
	m_pRacer = static_cast<Racer*>(owner);
	m_targetLocator.m_pRacer = static_cast<Racer*>(owner);
}

TargetingSystem::TargetingSystem()
{
	m_stepped = 0;
	m_pRacer = 0;
	m_pTargetRacer = 0;
	m_targetingAllowed = 1;
	m_boxVisible = 1;
	m_initialised = 0;
	m_locked = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

// 1 when something stops a ray from one point to another more than 5 short of its end. The
// distance between the points comes back either way.
int TargetingSystem::IsBlockedBetween(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, float* distance)
{
	using namespace SlSimdMath;
	int blocked = 0;
	const SlVector4 start = from;
	const SlVec direction = SlVec(to) - SlVec(start);
	SlVector4 rayDirection;
	SlVec(direction.m).Store(rayDirection);
	if (m_ray.RayCast(start, rayDirection, CollisionTypes_World, 0, 0, 0.0f, 0xFFFFFFFFu) != 0)
	{
		const SlVec hitDistance = SplatX(Sqrt(LengthSq3(SlVec(m_ray.m_pResults->m_point) - SlVec(from))));
		if (AllLess(hitDistance, SplatX(Sqrt(LengthSq3(direction)) - SlVec::Splat(-5.0f))))
		{
			blocked = 1;
		}
	}
	*distance = Sqrt(LengthSq3(direction)).X();
	return blocked;
}

// The screen rectangle around a box's eight corners; false when a corner is behind the camera.
bool TargetingSystem::ProjectBoxToWindow(SeWindowNode* window, const SlAABB_CE& box, SlSimdMath::SlVector4* minOut, SlSimdMath::SlVector4* maxOut)
{
	using namespace SlSimdMath;
	SlVector4 flipX;
	SlVector4 flipY;
	SlVector4 flipZ;
	SlVec(Xor(SlVec(g_SlVector4_XAxis), SignMask()).m).Store(flipX);
	flipX.Y() = 1.0f;
	flipX.Z() = 1.0f;
	SlVec(Xor(SlVec(g_SlVector4_YAxis), SignMask()).m).Store(flipY);
	flipY.X() = 1.0f;
	flipY.Z() = 1.0f;
	SlVec(Xor(SlVec(g_SlVector4_ZAxis), SignMask()).m).Store(flipZ);
	flipZ.X() = 1.0f;
	flipZ.Y() = 1.0f;

	const SlVec centre(box.m_centre);
	const SlVec extent(box.m_extent);
	const SlVec extentX = extent * SlVec(flipX);
	const SlVec extentXZ = extentX * SlVec(flipZ);
	const SlVec extentZ = extent * SlVec(flipZ);
	const SlVec extentY = extent * SlVec(flipY);
	SlVector4 corners[8];
	SlVec((centre + extent).m).Store(corners[0]);
	SlVec((centre + extentX).m).Store(corners[1]);
	SlVec((centre + extentXZ).m).Store(corners[2]);
	SlVec((centre + extentZ).m).Store(corners[3]);
	SlVec((centre + extentY).m).Store(corners[4]);
	SlVec((centre + extentX * SlVec(flipY)).m).Store(corners[5]);
	SlVec((centre + extentXZ * SlVec(flipY)).m).Store(corners[6]);
	SlVec((centre + extentZ * SlVec(flipY)).m).Store(corners[7]);

	float minX = 3.4028235e+37f;
	float minY = 3.4028235e+37f;
	float maxX = -3.4028235e+37f;
	float maxY = -3.4028235e+37f;
	SlMatrix4 view;
	SlMatrix4 projection;
	SlMatrix4 viewProjection;
	window->m_pCamera->BuildCameraMatrices(view, projection, viewProjection);

	bool visible = true;
	for (int i = 0; i < 8; ++i)
	{
		SlVector4 clip;
		// the corner (w = 1) through the rows of the matrix
		const SlVec corner(corners[i]);
		((SplatX(corner) * SlVec(viewProjection.row[0]) + SplatY(corner) * SlVec(viewProjection.row[1]))
			+ (SplatZ(corner) * SlVec(viewProjection.row[2]) + SlVec(viewProjection.row[3]))).Store(clip);
		if (clip.Z() < 0.0f)
		{
			visible = false;
		}
		const float depth = clip.Z() + window->m_pCamera->m_nearPlane;
		float x = clip.X() / depth;
		float y = -clip.Y() / depth;
		window->ToMouseRange(&x, &y);
		const SeWindowRect rect = window->m_rect;
		x = (x / 1000.0f) * rect.m_width;
		y = (y / 1000.0f) * rect.m_height;
		if (x < minX)
		{
			minX = x;
		}
		if (y < minY)
		{
			minY = y;
		}
		if (maxX < x)
		{
			maxX = x;
		}
		if (maxY < y)
		{
			maxY = y;
		}
	}
	if (minOut != 0)
	{
		minOut->X() = minX;
		minOut->Y() = minY;
		minOut->Z() = 0.0f;
		minOut->W() = 0.0f;
	}
	if (maxOut != 0)
	{
		maxOut->X() = maxX;
		maxOut->Y() = maxY;
		maxOut->Z() = 0.0f;
		maxOut->W() = 0.0f;
	}
	return visible;
}

// The screen rectangle around a racer's physics shape; false when the racer cannot be seen.
int TargetingSystem::GetTargetBox(SeWindowNode* window, Racer* racer, SlSimdMath::SlVector4* minOut, SlSimdMath::SlVector4* maxOut, float* distance)
{
	using namespace SlSimdMath;
	SlAABB_CE box;
	SlVec(SlVec(cWAxis).m).Store(box.m_centre);
	SlVec(SlVec(cZero).m).Store(box.m_extent);
	if (racer != 0)
	{
		SlVector4 from;
		SlVector4 to;
		SlVec(SlVec(window->m_pCamera->m_world.row[3]).m).Store(from);
		SlVec(SlVec(racer->GetPhysPosition()).m).Store(to);
		if (IsBlockedBetween(from, to, distance) == 1)
		{
			m_boxVisible = 0;
			return false;
		}
		const SlAABB_CE& bounds = racer->GetPhysicsBody()->m_pShape->m_aabb;
		SlVec(SlVec(bounds.m_centre).m).Store(box.m_centre);
		SlVec(SlVec(bounds.m_extent).m).Store(box.m_extent);
	}
	return ProjectBoxToWindow(window, box, minOut, maxOut);
}

TargetingSystem::~TargetingSystem()
{
	SePtr<SeInstanceViewportOverlayNode> overlay(RaceHandler::m_pWorld->GetViewportOverlayNodeInstance().Get());
	if (overlay.Get() != 0)
	{
		overlay->RemoveInstance(this);
	}
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

// Not in the original: a physics step (Racer_StepServices)
void TargetingSystem::StepService(float dt)
{
	if (!SeTickRate::StepServiceOn(SeTickRate::kStepService_Targeting))
	{
		return;
	}
	m_stepped = 1;
	if (m_pRacer != 0 && m_pInventory != 0)
	{
		++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_Targeting];
	}
	AdvanceService(dt);
}

void TargetingSystem::UpdateService(float dt)
{
	if (m_stepped != 0)
	{
		m_stepped = 0;
		return;
	}
	if (m_pRacer != 0 && m_pInventory != 0)
	{
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_Targeting];
	}
	AdvanceService(dt);
}

// Registers the box with the overlay, and with an aimable weapon selected lets the locator pick
// the racer to mark.
// (the original's UpdateService)
void TargetingSystem::AdvanceService(float dt)
{
	if (m_pRacer == 0 || m_pInventory == 0)
	{
		return;
	}
	SePtr<SeInstanceViewportOverlayNode> overlay(RaceHandler::m_pWorld->GetViewportOverlayNodeInstance().Get());
	if (overlay.Get() != 0)
	{
		overlay->AddInstance(this, m_pRacer->m_view);
	}

	const int weapon = m_pInventory->GetWeaponInSlot(m_pInventory->m_selectedSlot[m_pInventory->m_context]);
	if (weapon == kWPN_ROCKET || weapon == kWPN_ARENA_ROCKET || weapon == kWPN_TORPEDO)
	{
		m_locked = 0;
		m_targetingAllowed = 1;
	}
	else
	{
		m_targetingAllowed = 0;
	}

	if (m_targetingAllowed == 0)
	{
		if (m_pTargetRacer != 0)
		{
			m_pTargetRacer->m_statusController.ClearStatus(status_Targeted);
		}
		return;
	}
	if (RaceHandler::m_pWorld != 0)
	{
		const WeaponAutoAimSetup* const setup = RaceHandler::m_pWorld->m_pWeaponManager->GetAimAssistSetupPtr(static_cast<WeaponType>(weapon), m_pRacer);
		if (setup != 0)
		{
			m_targetLocator.m_pSetup = setup;
		}
	}
	if (m_locked == 0)
	{
		m_targetLocator.UpdateTargetLocator(dt);
	}
	m_pTargetRacer = m_targetLocator.m_reticules[0].m_pTarget != 0 ? m_targetLocator.m_reticules[0].m_pTarget->m_pRacer : 0;
	if (m_pTargetRacer != 0)
	{
		m_pTargetRacer->m_statusController.SetStatus(status_Targeted, kStatusForever);
	}
}

// Fills the overlay's box: the target's screen rectangle, grown around its centre to the smallest
// box size (the third components say it was grown).
void TargetingSystem::UpdateRenderData(ViewportOverlayNodeRenderTaskData* data)
{
	using namespace SlSimdMath;
	if (m_pTargetRacer == 0 || m_targetingAllowed == 0 || m_pRacer == 0)
	{
		m_boxVisible = 0;
		data->m_targeting.m_active = 0;
		return;
	}
	SeWindowNode* const window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(m_pRacer).Get();
	if (window == 0)
	{
		return;
	}
	float distance = 0.0f;
	SlVector4 boxMin;
	SlVector4 boxMax;
	if (!GetTargetBox(window, m_pTargetRacer, &boxMin, &boxMax, &distance))
	{
		data->m_targeting.m_active = 0;
		return;
	}

	const float minWidth = s_minBoxWidth;
	const float minHeight = static_cast<float>(minWidth * 1.7777778f);
	SlVec(((SlVec(boxMax) - SlVec(boxMin)) / SlVec::Splat(2.0f) + SlVec(boxMin)).m).Store(data->m_targeting.m_point);

	SlVector4 screen = SlVec(boxMin.X(), boxMax.Y(), 0.0f, 0.0f);
	SlVector4 screen2 = SlVec(boxMax.X(), boxMin.Y(), 0.0f, 0.0f);
	const float width = boxMax.X() - boxMin.X();
	const float centreX = boxMin.X() + width * 0.5f;
	if (width < minWidth)
	{
		screen = SlVec(centreX - minWidth * 0.5f, screen.Y(), 1.0f, 0.0f);
		screen2 = SlVec(centreX + minWidth * 0.5f, screen2.Y(), 1.0f, 0.0f);
	}
	const float height = boxMax.Y() - boxMin.Y();
	const float centreY = boxMin.Y() + height * 0.5f;
	if (minHeight > height)
	{
		screen = SlVec(screen.X(), centreY + minHeight * 0.5f, 1.0f, 0.0f);
		screen2 = SlVec(screen2.X(), centreY - minHeight * 0.5f, 1.0f, 0.0f);
	}

	data->m_targeting.m_active = 1;
	data->m_targeting.m_value = distance;
	data->m_targeting.m_screen = screen;
	data->m_targeting.m_screen2 = screen2;
}
