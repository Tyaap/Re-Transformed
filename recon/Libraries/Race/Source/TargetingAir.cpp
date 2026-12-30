#include "TargetingAir.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Inventory.h"
#include "Libraries/Race/Source/RacingGame/ViewportOverlayNode.h"
#include "Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include "ServiceList.h"
#include "World.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "HUDSetup.h"
#include "SeCore/Common/SeDebugRenderManager.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/ViewportOverlayNodeRenderTaskData.h"
#include "SlCore/Common/SlColourStatic.h"
#include "GameDatabase.h"
#include "GenHashTable_ServiceHashes.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

void TargetingAir::InitialiseService()
{
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		m_pInventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		m_initialised = 1;
	}
}

TargetingAir::TargetingAir()
{
	m_stepped = 0;
	m_pRacer = 0;
	m_pTargetRacer = 0;
	m_initialised = 0;
	m_airWeaponSelected = 1;
	m_reticleAllowed = 1;
	m_reticlePosition = g_SlVector4_Zero;
}

TargetingAir::~TargetingAir()
{
	SePtr<SeInstanceViewportOverlayNode> overlay(RaceHandler::m_pWorld->GetViewportOverlayNodeInstance().Get());
	if (overlay.Get() != 0)
	{
		overlay->RemoveInstance(this);
	}
}

// a world point in the window, in viewport units; false when it is behind the camera (the near plane
// is added to the depth, which divides x and y)
int TargetingAir::ProjectToWindow(SeWindowNode* window, const SlSimdMath::SlVector4& point, float* x, float* y)
{
	if (window == 0)
	{
		return 0;
	}
	SlSimdMath::SlVector4 projected;
	window->m_pCamera->ProjectPoint(point, projected);
	const SeInstanceCameraNode* const camera = window->m_pCamera.Get();
	const SlSimdMath::SlVec v(point);
	const __m128 rowX = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), SlSimdMath::SlVec(camera->m_View_Projection.row[0]).m);     // the point (w = 1) through the rows
	const __m128 rowY = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), SlSimdMath::SlVec(camera->m_View_Projection.row[1]).m);
	const __m128 rowZ = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), SlSimdMath::SlVec(camera->m_View_Projection.row[2]).m);
	const SlSimdMath::SlVec position = _mm_add_ps(_mm_add_ps(rowX, rowY), _mm_add_ps(rowZ, SlSimdMath::SlVec(camera->m_View_Projection.row[3]).m));
	SlSimdMath::SlVec(position.m).Store(projected);
	projected.Z() = camera->m_nearPlane + projected.Z();
	*x = projected.X() / projected.Z();
	*y = -projected.Y() / projected.Z();
	window->ToMouseRange(x, y);
	const SeWindowRect rect = window->m_rect;
	*x = static_cast<float>(*x / 1000.0) * rect.m_width;
	*y = static_cast<float>(*y / 1000.0) * rect.m_height;
	if (projected.Z() < 0.0f)
	{
		return 0;
	}
	return 1;
}

// Not in the original: a physics step (Racer_StepServices)
void TargetingAir::StepService(float dt)
{
	m_stepped = 1;
	if (m_pRacer != 0 && m_pInventory != 0)
	{
		++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_Targeting];
	}
	AdvanceService(dt);
}

void TargetingAir::UpdateService(float dt)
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

// The service adds itself (its ViewportOverlayNodeRenderable base) to the world's viewport overlay
// node every update and records whether the current inventory slot holds weapon 7, the one that
// targets in the air.
// (the original's UpdateService)
void TargetingAir::AdvanceService(float)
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
	const Inventory* const inventory = m_pInventory;
	const int slot = inventory->m_selectedSlot[inventory->m_context];
	m_airWeaponSelected = inventory->GetWeaponInSlot(slot) == kWPN_AIR_MACHINEGUN;
}

void TargetingAir::UpdateRenderData(ViewportOverlayNodeRenderTaskData* data)
{
	if (m_airWeaponSelected == 0 || m_pRacer == 0)
	{
		m_reticleAllowed = 0;
		data->m_reticleActive = 0;
		return;
	}
	SeWindowNode* const window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(m_pRacer).Get();
	if (window == 0)
	{
		return;
	}
	if (m_pInventory != 0)
	{
		WeaponLauncherBase* const launcher = m_pInventory->GetCurrentWeaponLauncher();
		if (launcher != 0)
		{
			using namespace SlSimdMath;
			const SlVector4 position = RacerMarkers_DrawnPosition(m_pRacer, launcher->GetPosition(weapon_locator_position_Front));
			const SlVector4 direction = launcher->GetDirection(-1);
			const float distance = 0.0f;
			const SlVec aim = SlVec::Splat(distance) * SlVec(direction) + SlVec(position);
			const SlMatrix4 viewProjection(window->m_pCamera->m_View_Projection);
			SlVector4 projected;
			const __m128 rowX = _mm_mul_ps(_mm_shuffle_ps(aim.m, aim.m, 0x00), SlVec(viewProjection.row[0]).m);     // the point (w = 1) through the rows
			const __m128 rowY = _mm_mul_ps(_mm_shuffle_ps(aim.m, aim.m, 0x55), SlVec(viewProjection.row[1]).m);
			const __m128 rowZ = _mm_mul_ps(_mm_shuffle_ps(aim.m, aim.m, 0xAA), SlVec(viewProjection.row[2]).m);
			const SlVec through = _mm_add_ps(_mm_add_ps(rowX, rowY), _mm_add_ps(rowZ, SlVec(viewProjection.row[3]).m));
			SlVec(through.m).Store(projected);
			if (projected.Z() >= 0.0f)
			{
				const __m128 w = _mm_shuffle_ps(through.m, through.m, 0xFF);
				SlVec(_mm_div_ps(through.m, _mm_shuffle_ps(w, w, 0))).Store(projected);
				float x = projected.X();
				float y = -projected.Y();
				window->ToMouseRange(&x, &y);
				const SeWindowRect rect = window->m_rect;
				x = (x / 1000.0f) * rect.m_width;
				y = (y / 1000.0f) * rect.m_height;
				data->m_reticle.X() = x;
				data->m_reticle.Y() = y;
				data->m_reticle.Z() = 0.0f;
				data->m_reticle.W() = 1.0f;
				data->m_reticleActive = 1;
				m_reticlePosition = data->m_reticle;
			}
			else
			{
				data->m_reticleActive = 0;
			}
		}
	}
	const float boxWidth = GameDatabase::m_HUDSetup->m_reticuleSize;
	const float boxHeight = boxWidth * SeWindowManager_GetDefaultAspect();  // (the original: 16:9 always)
	const float left = data->m_reticle.X() - boxWidth * 0.5f;
	const float right = data->m_reticle.X() + boxWidth * 0.5f;
	const float top = data->m_reticle.Y() - boxHeight * 0.5f;
	const float bottom = boxHeight * 0.5f + data->m_reticle.Y();
	m_pTargetRacer = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0 && racer != m_pRacer)
			{
				float x;
				float y;
				if (ProjectToWindow(window, RacerMarkers_DrawnPosition(racer), &x, &y) && left < x && x < right && top < y && y < bottom)
				{
					m_pTargetRacer = racer;
				}
			}
		}
	}
	data->m_pReticleTarget = m_pTargetRacer;
	if (m_pTargetRacer != 0 && GameDatabase::m_HUDSetup->m_reticuleDebugRender != 0)
	{
		const Se_TRect<float> box(left, top, boxWidth, boxHeight);
		SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->RectLine2D(box, SlColourStatic<SlColourRGBA>::YELLOW);
	}
}

// 0x005028B0 folded on PC with RacerNavMarker::SetServiceObject
void TargetingAir::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}
