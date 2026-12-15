#pragma once
#include "WeaponAutoAimSetup.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "WeaponTargetLocator.h"
#include "Libraries/Race/Source/ServiceBase.h"
#include "Libraries/Race/Source/TargetingAir.h"

class Inventory;
class SeWindowNode;
class ViewportOverlayNodeRenderTaskData;
namespace SlSimdMath { class SlVector4; }

// Second base: ViewportOverlayNodeRenderable.
class TargetingSystem : public ServiceBase, public ViewportOverlayNodeRenderable
{
public:
	virtual ~TargetingSystem(); // 0x008B8690
	virtual void InitialiseService(); // 0x008B7A70
	virtual void SetServiceObject(void*); // 0x008B7AB0
	virtual void UpdateService(float); // 0x008B8250
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	int IsBlockedBetween(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, float* distance);  // 0x008B7BB0
	bool ProjectBoxToWindow(SeWindowNode* window, const SlAABB_CE& box, SlSimdMath::SlVector4* minOut, SlSimdMath::SlVector4* maxOut);  // 0x008B7CC0
	int GetTargetBox(SeWindowNode* window, Racer* racer, SlSimdMath::SlVector4* minOut, SlSimdMath::SlVector4* maxOut, float* distance);  // 0x008B8050
	void UpdateRenderData(ViewportOverlayNodeRenderTaskData* data);  // 0x008B8400 (the override)

	TargetingSystem();  // 0x008B7AC0

	WeaponAutoAimSetup m_autoAimSetup; // +0x1C
	Racer* m_pRacer; // +0x74
	Racer* m_pTargetRacer; // +0x78
	Inventory* m_pInventory; // +0x7C
	int m_boxVisible; // +0x80
	SlCollisionRay m_ray; // +0x90
	int m_targetingAllowed; // +0x2E0
	int m_initialised; // +0x2E4
	WeaponTargetLocator m_targetLocator; // +0x2F0
	int m_locked; // +0x5C0

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run after each physics step by
	// StepService (Racer_StepServices: the target is picked from the cars where each step leaves them); the 60 Hz
	// update then has nothing left to do.
	void AdvanceService(float dt);
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
