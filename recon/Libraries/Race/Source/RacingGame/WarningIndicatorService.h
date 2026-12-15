#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/WarningIndicatorParams.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Message;
class SeInstanceCameraNode;
class WarningIndicatorSetup;
namespace SlSimdMath { class SlVector4; }

class WarningIndicatorService : public ServiceBase
{
public:
	virtual ~WarningIndicatorService(); // 0x00897C60
	virtual void OnMsg(Message*) override; // 0x0068CB30
	virtual void InitialiseService(); // 0x00897840
	virtual void SetServiceObject(void*); // 0x00609E60
	virtual void UpdateService(float); // 0x00898260
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): it projects the weapons (moved
	// at each physics step) through the camera (updated at each physics step: CameraManager::OnPostIntegrate), its
	// markers' blends run on dt; the weapons it finds coming are the scoring's (a block scored), so it stays with the
	// ticks rather than the display frames
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void Reset();  // 0x008977A0
	HUD::WarningIndicatorParams* GetFreeMarker(WeaponObject*, Racer*);  // 0x00897860
	void SetBlockingWarning(int, const SlSimdMath::SlVector4&);  // 0x00897910
	void SetShinobiWarning(unsigned int, unsigned int, const SlSimdMath::SlVector4&);  // 0x00897940
	WarningIndicatorService();  // 0x00897BF0
	void UpdateBlockingTutorial();  // 0x00897CA0
	void UpdateScreenPos(float, HUD::WarningIndicatorParams&, SeInstanceCameraNode*, const SlSimdMath::SlVector4&, Racer*, float, float);  // 0x00897DA0

	WarningIndicatorSetup* m_pSetup; // +0x14
	Racer* m_pOwner; // +0x18
	unsigned int m_hasSetup; // +0x1C
	HUD::WarningIndicatorParams m_markers[8]; // +0x20
	WeaponObject* m_incoming[8]; // +0x300
	unsigned int m_numIncoming; // +0x320
	WeaponObject* m_soundWeapon; // +0x324
	WeaponObject* m_blockWeapon; // +0x328
	unsigned long m_incomingSound; // +0x32C
	unsigned int m_incomingLockOn; // +0x330
	unsigned int m_shinobiModes[10]; // +0x334
	SlSimdMath::SlVector4 m_shinobiPositions[10]; // +0x360
	unsigned int m_soundShinobi; // +0x400
};

class SlXMLAttribute;

class WarningIndicatorSetup
{
public:
	WarningIndicatorSetup();  // 0x00897970
	void Serialise(SlXMLAttribute*, unsigned int);  // 0x008979D0

	float m_mFHeightOffset; // +0x0
	float m_mFMarkerScaleMin; // +0x4
	float m_mFMarkerScaleMax; // +0x8
	float m_mFMarkerScalePower; // +0xC
	float m_mFMarkerScaleDistMax; // +0x10
	float m_mFMarkerGlobalScale; // +0x14
	float m_mFMarkerIconScale; // +0x18
	float m_mFDropletScaleSize; // +0x1C
	unsigned int m_mUNumScaleSteps; // +0x20
	float m_mFMaxDistance; // +0x24
	float m_mFGameModeFlashDistance; // +0x28
	float m_mFFlashSpeed; // +0x2C
};
