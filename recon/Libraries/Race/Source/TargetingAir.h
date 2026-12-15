#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "ServiceBase.h"

class SeWindowNode;
class SlRenderContext;
class ViewportOverlayNodeRenderTaskData;

class ViewportOverlayNodeRenderable
{
public:
	virtual void RenderTask(SlRenderContext&, SeWindowNode*, ViewportOverlayNodeRenderTaskData*) {} // 0x004EFBF0
	virtual void UpdateRenderData(ViewportOverlayNodeRenderTaskData*) {} // 0x0068CB30
	virtual ~ViewportOverlayNodeRenderable() {} // 0x008B6550

	ViewportOverlayNodeRenderable() : m_viewport(-1) {}

	int m_viewport; // +0x4
};

class Inventory;
class Racer;
namespace SlSimdMath { class SlVector4; }

class TargetingAir : public ServiceBase, public ViewportOverlayNodeRenderable
{
public:
	virtual ~TargetingAir(); // 0x008B6D30
	virtual void InitialiseService(); // 0x008B6590
	virtual void SetServiceObject(void*); // 0x005028B0
	virtual void UpdateService(float); // 0x008B6840
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its physics steps (StepService)
	// advance it, its update only shows it and plays its sounds
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	int ProjectToWindow(SeWindowNode* window, const SlSimdMath::SlVector4& point, float* x, float* y);  // 0x008B6620
	void UpdateRenderData(ViewportOverlayNodeRenderTaskData* data);  // 0x008B6930 (the override)

	TargetingAir();  // 0x008B65C0

	Racer* m_pRacer; // +0x1C
	Racer* m_pTargetRacer; // +0x20
	Inventory* m_pInventory; // +0x24
	unsigned int m_reticleAllowed; // +0x28
	unsigned int m_airWeaponSelected; // +0x2C
	unsigned int m_initialised; // +0x30
	SlSimdMath::SlVector4 m_reticlePosition; // +0x40

	// Not in the original (the physics group, SeTickRate): the original's UpdateService, run after each physics step by
	// StepService (Racer_StepServices: the selected air weapon); the 60 Hz update then has nothing left to do.
	void AdvanceService(float dt);
	virtual void StepService(float dt) override;
	unsigned int m_stepped;  // the physics steps advanced it since the last 60 Hz update
};
