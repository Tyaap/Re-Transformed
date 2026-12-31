#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/HUDObject_NameTag.h"
#include "Libraries/Race/Source/NavTagParams.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "RacerMarkerSetup.h"
#include "Libraries/Race/Source/ServiceBase.h"

class NavRacingLineTracker;
class SeInstanceCameraNode;
namespace SlSimdMath { class SlVector4; }

// Not in the original: the racers' markers placed at a display frame, dt seconds on from the last (RacerMarkerService.cpp)
void RacerMarkers_FrameUpdate(float dt);
// Not in the original: the racer's position (or a point's that moves with it) as the display frame draws it while the
// draw group runs (SeTickRate::g_inFrameUpdate), else its newest physics step's (GetPhysPosition)
class Racer;
SlSimdMath::SlVector4 RacerMarkers_DrawnPosition(Racer* racer);
SlSimdMath::SlVector4 RacerMarkers_DrawnPosition(Racer* racer, const SlSimdMath::SlVector4& point);

namespace RacerMarkers
{
class RacerMarkerService : public ServiceBase
{
public:
	virtual ~RacerMarkerService(); // 0x00889460
	virtual void InitialiseService(); // 0x00888F30
	virtual void SetServiceObject(void* value) { m_pRacer = static_cast<Racer*>(value); } // 0x00609E60
	virtual void UpdateService(float dt); // 0x0088AFC0

	static float GetSafeRatio();  // 0x00887510
	void UpdateSumoToolDetph(HUD::ScreenMarkerBase** markers, int count);  // 0x00887520
	void UpdateDepthBasedTargetOpacities(HUD::NameTagParams** tags, int count);  // 0x008875C0
	void ResetSmoothMarkers();  // 0x00887870
	static void UpdateSmoothPosition(float dt, HUD::ScreenMarkerBase& marker);  // 0x00887AC0
	static void SmoothAndClampPositions(float dt, HUD::ScreenMarkerBase& marker);  // 0x00888E10
	void Reset();  // 0x00888E50
	static void UpdateOpacities(float dt, HUD::ScreenMarkerBase** markers, int count, float fadeOut, float fadeIn);  // 0x00888F90
	RacerMarkerService();  // 0x008893D0
	int CheckOcclusion(const Racer&, const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to);  // 0x00889510
	static int CalculateScreenPositions(float, HUD::ScreenMarkerBase& marker, SeInstanceCameraNode* camera, const SlSimdMath::SlVector4& pos, Racer* racer);  // 0x00889890
	void UpdateNameTag(int index, float dt, const SlSimdMath::SlMatrix4* matrix, Racer* target, NavRacingLineTracker*,
		const SePtr<SeInstanceCameraNode>& camera, unsigned int flag, float& minDepth, float& maxDepth, unsigned int lockOns);  // 0x00889960
	void UpdateNameTags(float dt, const SePtr<SeInstanceCameraNode>& camera, unsigned int flag);  // 0x0088A3E0
	void UpdateNavMarkers(float dt, const SePtr<SeInstanceCameraNode>& camera, unsigned int flag);  // 0x0088AA70
	void Update(float dt);  // 0x0088AE30

	const RacerMarkers::RacerMarkerSetup* m_pSetup; // +0x14
	Racer* m_pRacer; // +0x18
	int m_initialised; // +0x1C
	HUD::NameTagParams m_nameTags[10]; // +0x20
	HUD::NavTagParams m_navTags[4]; // +0x520
	SlCollisionRay m_occlusionRay; // +0x640
	int m_resetHud; // +0x890
	int m_gameMode; // +0x898
	unsigned int m_showLaps; // +0x89C
	int m_useLaps; // +0x8A0
	unsigned int m_suppressed; // +0x8A4
	int m_canTarget[10]; // +0x8A8
	float m_weaponFlashTimer; // +0x8D0
	// not in the original: the tick (SeTickRate::g_simTick) that last updated the service (its markers are placed at the
	// display frames of that tick: RacerMarkers_FrameUpdate)
	unsigned int m_tick;
};
}
